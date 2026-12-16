#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <alsa/asoundlib.h>

#include "wav_audio.h"
#include "wav_log.h"

struct Device
{
    snd_pcm_t *pcm;
    const uint8_t *data;     /* PCM data (inside the mapped file) */
    uint32_t data_size;      /* in bytes */
    unsigned int block_align; /* bytes per frame */
};

Device *
wav_audio_init(void)
{
    Device *wav_dev;
    int res;

    wav_dev = (Device *)calloc(1, sizeof(Device));
    if (!wav_dev)
    {
        WAV_LOG_ERR("calloc() failed");
        return NULL;
    }

    res = snd_pcm_open(&wav_dev->pcm,
                       "default",
                       SND_PCM_STREAM_PLAYBACK,
                       0);
    if (res < 0)
    {
        WAV_LOG_ERR("snd_pcm_open() failed: %s", snd_strerror(res));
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

    if (dev->pcm)
        snd_pcm_close(dev->pcm);
    free(dev);
}

bool
wav_audio_set(Device *dev, const Wav_File *wav)
{
    snd_pcm_format_t format;
    int res;

    if (!dev || !wav || (wav->block_align == 0))
        return false;

    /* WAV PCM data is little endian; 8 bits samples are unsigned,
     * the others are signed. */
    switch (wav->bits_per_sample)
    {
        case 8:
            format = SND_PCM_FORMAT_U8;
            break;
        case 16:
            format = SND_PCM_FORMAT_S16_LE;
            break;
        case 24:
            format = SND_PCM_FORMAT_S24_3LE; /* packed on 3 bytes */
            break;
        case 32:
            format = SND_PCM_FORMAT_S32_LE;
            break;
        default:
            WAV_LOG_ERR("unsupported bits per sample: %u", wav->bits_per_sample);
            return false;
    }

    res = snd_pcm_set_params(dev->pcm,
                             format,
                             SND_PCM_ACCESS_RW_INTERLEAVED,
                             wav->num_channels,
                             wav->sample_rate,
                             1,       /* allow ALSA software resampling */
                             500000); /* latency: 0.5 s (in us) */
    if (res < 0)
    {
        WAV_LOG_ERR("snd_pcm_set_params() failed: %s", snd_strerror(res));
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
    snd_pcm_uframes_t remaining;
    snd_pcm_sframes_t n;
    int res;

    if (!dev || !dev->pcm || !dev->data || (dev->block_align == 0))
        return false;

    ptr = dev->data;
    remaining = dev->data_size / dev->block_align;

    while (remaining > 0)
    {
        n = snd_pcm_writei(dev->pcm, ptr, remaining);
        if (n < 0)
        {
            /* handles underrun (-EPIPE) and suspend (-ESTRPIPE) */
            n = snd_pcm_recover(dev->pcm, (int)n, 0);
            if (n < 0)
            {
                WAV_LOG_ERR("snd_pcm_writei() failed: %s", snd_strerror((int)n));
                return false;
            }
            continue;
        }

        ptr += (size_t)n * dev->block_align;
        remaining -= (snd_pcm_uframes_t)n;
    }

    /* wait until everything has been played */
    res = snd_pcm_drain(dev->pcm);
    if (res < 0)
    {
        WAV_LOG_ERR("snd_pcm_drain() failed: %s", snd_strerror(res));
        return false;
    }

    return true;
}
