#ifndef WAV_AUDIO_H
#define WAV_AUDIO_H

typedef struct Device Device;

typedef struct Wav_File Wav_File;

struct Wav_File
{
    uint32_t chunk_id;
    uint32_t chunk_size;
    uint32_t format;
    uint32_t subchunk_1_id;
    uint32_t subchunk_1_size;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    uint32_t subchunk_2_id;
    uint32_t subchunk_2_size;
    uint16_t samples[];
};

Device *wav_audio_init(void);

void wav_audio_shutdown(Device *dev);

bool wav_audio_set(Device *dev, const Wav_File *wav);

bool wav_audio_play(Device *dev);

#endif
