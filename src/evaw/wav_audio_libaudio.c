#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include <libaudio.h>

#include "wav_audio.h"
#include "wav_log.h"

#define WAV_AUDIO_DEVICE "/dev/audio"
#define WAV_AUDIO_CHUNK  8192 /* bytes, must be a multiple of 2 */

struct Device
{
    int fd;                  /* audio device */
    const uint8_t *data;     /* PCM data (inside the mapped file) */
    uint32_t data_size;      /* in bytes */
    uint32_t block_align;    /* bytes per frame */
    bool swap;               /* 16 bits samples must be byte swapped */
};

static bool
_wav_audio_host_is_little_endian(void)
{
    const uint16_t v = 1;

    return *(const uint8_t *)&v == 1;
}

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

    /* like audioplay: try without waiting first */
    wav_dev->fd = open(WAV_AUDIO_DEVICE, O_WRONLY | O_NONBLOCK);
    if ((wav_dev->fd < 0) && (errno == EBUSY))
    {
        WAV_LOG_WARN("%s is busy, waiting...", WAV_AUDIO_DEVICE);
        wav_dev->fd = open(WAV_AUDIO_DEVICE, O_WRONLY);
    }
    if (wav_dev->fd < 0)
    {
        WAV_LOG_ERR("can not open %s", WAV_AUDIO_DEVICE);
        free(wav_dev);
        return NULL;
    }

    /* back to blocking mode for write() */
    (void)fcntl(wav_dev->fd, F_SETFL,
                (fcntl(wav_dev->fd, F_GETFL, 0) & ~(O_NDELAY | O_NONBLOCK)));

    return wav_dev;
}

void
wav_audio_shutdown(Device *dev)
{
    if (!dev)
        return;

    /* close() waits for the queued data to be played (no flush here,
     * it would discard it) */
    if (dev->fd >= 0)
        close(dev->fd);
    free(dev);
}

bool
wav_audio_set(Device *dev, const Wav_File *wav)
{
    Audio_hdr hdr;

    if (!dev || !wav || (wav->block_align == 0))
        return false;

    /* only 16 bits signed linear PCM is handled here (8 bits WAV is
     * unsigned, 24/32 bits are not supported by the common drivers). */
    if (wav->bits_per_sample != 16)
    {
        WAV_LOG_ERR("unsupported bits per sample: %u", wav->bits_per_sample);
        return false;
    }

    memset(&hdr, 0, sizeof(hdr));
    hdr.sample_rate = wav->sample_rate;
    hdr.samples_per_unit = 1;
    hdr.bytes_per_unit = wav->bits_per_sample / 8;
    hdr.channels = wav->num_channels;
    hdr.encoding = AUDIO_ENCODING_LINEAR;
    hdr.data_size = AUDIO_UNKNOWN_SIZE;

    if (audio_set_play_config(dev->fd, &hdr) != AUDIO_SUCCESS)
    {
        WAV_LOG_ERR("audio_set_play_config() failed: the device does not "
                    "support this format (%u Hz, %u channels, %u bits)",
                    wav->sample_rate, wav->num_channels, wav->bits_per_sample);
        return false;
    }

    dev->data = (const uint8_t *)wav->samples;
    dev->data_size = wav->subchunk_2_size;
    dev->block_align = wav->block_align;

    /* WAV is little endian, the device wants samples in host byte order */
    dev->swap = !_wav_audio_host_is_little_endian();

    return true;
}

bool
wav_audio_play(Device *dev)
{
    uint8_t chunk[WAV_AUDIO_CHUNK];
    const uint8_t *ptr;
    uint32_t remaining;

    if (!dev || (dev->fd < 0) || !dev->data || (dev->block_align == 0))
        return false;

    ptr = dev->data;
    /* whole frames only */
    remaining = dev->data_size - (dev->data_size % dev->block_align);

    while (remaining > 0)
    {
        uint32_t n = (remaining < sizeof(chunk)) ? remaining : (uint32_t)sizeof(chunk);
        const uint8_t *out = ptr;
        ssize_t w;
        size_t done = 0;

        if (dev->swap)
        {
            uint32_t i;

            for (i = 0; i + 1 < n; i += 2)
            {
                chunk[i] = ptr[i + 1];
                chunk[i + 1] = ptr[i];
            }
            out = chunk;
        }

        /* write() can write less than asked */
        while (done < n)
        {
            w = write(dev->fd, out + done, n - done);
            if (w < 0)
            {
                if (errno == EINTR)
                    continue;
                WAV_LOG_ERR("write() on %s failed", WAV_AUDIO_DEVICE);
                return false;
            }
            done += (size_t)w;
        }

        ptr += n;
        remaining -= n;
    }

    /* The data is drained when the device is closed (wav_audio_shutdown()):
     * do not flush before. */

    return true;
}
