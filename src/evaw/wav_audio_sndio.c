#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <sndio.h>

#include "wav_audio.h"
#include "wav_log.h"

struct Device
{
    struct sio_hdl *hdl;
    const uint8_t *data;     /* PCM data (inside the mapped file) */
    uint32_t data_size;      /* in bytes */
    uint32_t block_align;    /* bytes per frame */
    bool started;
};

Device *
wav_audio_init(void)
{
    Device *wav_dev;

    wav_dev = (Device *)calloc(1, sizeof(Device));
    if (!wav_dev)
    {
        WAV_LOG_ERR("calloc() failed");
        return NULL;
    }

    /* SIO_DEVANY: default device (or $AUDIODEVICE), blocking mode (0) */
    wav_dev->hdl = sio_open(SIO_DEVANY, SIO_PLAY, 0);
    if (!wav_dev->hdl)
    {
        WAV_LOG_ERR("sio_open() failed");
        free(wav_dev);
        return NULL;
    }

    return wav_dev;
}

void
wav_audio_shutdown(Device *dev)
{
    if (!dev)
        return;

    if (dev->hdl)
    {
        if (dev->started)
            sio_stop(dev->hdl);
        sio_close(dev->hdl);
    }
    free(dev);
}

bool
wav_audio_set(Device *dev, const Wav_File *wav)
{
    struct sio_par par;
    struct sio_par got;

    if (!dev || !wav || (wav->block_align == 0))
        return false;

    switch (wav->bits_per_sample)
    {
        case 8:
        case 16:
        case 24:
        case 32:
            break;
        default:
            WAV_LOG_ERR("unsupported bits per sample: %u", wav->bits_per_sample);
            return false;
    }

    sio_initpar(&par);
    par.bits = wav->bits_per_sample;
    par.bps = wav->bits_per_sample / 8; /* packed samples, like in a WAV */
    par.sig = (wav->bits_per_sample != 8); /* 8 bits WAV is unsigned */
    par.le = 1;                            /* WAV is little endian */
    par.rate = wav->sample_rate;
    par.pchan = wav->num_channels;
    par.appbufsz = wav->sample_rate / 4;   /* 0.25 s buffer, in frames */

    if (!sio_setpar(dev->hdl, &par) || !sio_getpar(dev->hdl, &par))
    {
        WAV_LOG_ERR("sio_setpar() / sio_getpar() failed");
        return false;
    }

    /* sndio may adjust the parameters: we do not convert, so check that
     * what we asked is what we got. */
    got = par;
    if ((got.bits != wav->bits_per_sample) ||
        (got.bps != wav->bits_per_sample / 8) ||
        (got.sig != (wav->bits_per_sample != 8)) ||
        ((got.bps > 1) && !got.le) ||
        (got.rate != wav->sample_rate) ||
        (got.pchan != wav->num_channels))
    {
        WAV_LOG_ERR("the device does not accept this format "
                    "(%u Hz, %u channels, %u bits)",
                    wav->sample_rate, wav->num_channels, wav->bits_per_sample);
        return false;
    }

    dev->data = (const uint8_t *)wav->samples;
    dev->data_size = wav->subchunk_2_size;
    dev->block_align = wav->block_align;

    return true;
}

bool
wav_audio_play(Device *dev)
{
    const uint8_t *ptr;
    uint32_t remaining;
    size_t n;

    if (!dev || !dev->hdl || !dev->data || (dev->block_align == 0))
        return false;

    if (!sio_start(dev->hdl))
    {
        WAV_LOG_ERR("sio_start() failed");
        return false;
    }
    dev->started = true;

    ptr = dev->data;
    /* whole frames only */
    remaining = dev->data_size - (dev->data_size % dev->block_align);

    while (remaining > 0)
    {
        /* blocking: sio_write() returns 0 only on error */
        n = sio_write(dev->hdl, ptr, remaining);
        if (n == 0)
        {
            WAV_LOG_ERR("sio_write() failed");
            return false;
        }

        ptr += n;
        remaining -= (uint32_t)n;
    }

    /* sio_stop() lets the data already written be played, then stops */
    sio_stop(dev->hdl);
    dev->started = false;

    return true;
}
