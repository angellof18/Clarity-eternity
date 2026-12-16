#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "wav_private.h"
#include "wav_audio.h"
#include "wav_log.h"
#include "wav_map.h"

#define CHUNK_ID 0x46464952
#define FORMAT 0x45564157
#define SUBCHUNK_1_ID 0x20746d66
#define SUBCHUNK_2_ID 0x61746164
#define WAV_HEADER_SIZE 44

static bool
wav_check(const Wav_File *wav, size_t len)
{
    return
        (wav->chunk_id == CHUNK_ID) &&
        ((wav->chunk_size + 8) == len) &&
        (wav->format == FORMAT) &&
        (wav->subchunk_1_id == SUBCHUNK_1_ID) &&
        (wav->subchunk_1_size == 16) &&
        (wav->audio_format == 1) &&
        (wav->num_channels > 0) &&
        (wav->block_align == wav->num_channels * wav->bits_per_sample / 8) &&
        (wav->byte_rate == wav->sample_rate * wav->block_align) &&
        (wav->subchunk_2_id == SUBCHUNK_2_ID) &&
        (wav->subchunk_2_size <= (len - WAV_HEADER_SIZE));
}

int main(int argc, char *argv[])
{
    Wav_Map *map;
    Device *dev;
    const char *file;
    const uint8_t *base;
    const Wav_File *wav;
    size_t len;
    int ret = 1;

    wav_log_init();

    if (argc < 2)
    {
        WAV_LOG_ERR("Usage: %s file.wav", argv[0]);
        return 1;
    }

    file = argv[1];
    map = wav_map_new(file);
    if (!map)
    {
        WAV_LOG_ERR("can not map %s", file);
        return 1;
    }

    base = wav_map_base_get(map);
    len = wav_map_length_get(map);

    /* header of PCM is of 44 bytes long */
    if (len < WAV_HEADER_SIZE)
    {
        WAV_LOG_ERR("file %s too small", file);
        goto map_del;
    }

    wav = (const Wav_File *)base;
    if (!wav_check(wav, len))
    {
        WAV_LOG_ERR("invalid WAV (PCM) file");
        goto map_del;
    }

    printf("audio format : %u\n", wav->audio_format);
    printf("num channels : %u\n", wav->num_channels);
    printf("sample rate : %u\n", wav->sample_rate);
    printf("byte rate : %u\n", wav->byte_rate);
    printf("block align : %u\n", wav->block_align);
    printf("bits per sample : %u\n", wav->bits_per_sample);

    dev = wav_audio_init();
    if (!dev)
    {
        WAV_LOG_ERR("can not initialize audio device");
        goto map_del;
    }

    if (!wav_audio_set(dev, wav))
    {
        WAV_LOG_ERR("can not set Wav format on the audio device");
        goto audio_shutdown;
    }

    if (!wav_audio_play(dev))
    {
        WAV_LOG_ERR("can not play %s", file);
        goto audio_shutdown;
    }

    ret = 0;

  audio_shutdown:
    wav_audio_shutdown(dev);
  map_del:
    wav_map_del(map);

    return ret;
}
