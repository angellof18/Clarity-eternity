#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#include <windows.h>

#define INITGUID
#include <initguid.h>
#include <audioclient.h>
#include <mmdeviceapi.h>

#include "wav_audio.h"
#include "wav_log.h"

struct Device
{
    IAudioClient2 *client;
    IAudioRenderClient *client_render;
    const uint8_t *data;
    uint32_t data_size;
    UINT32 block_align;
    bool com_init;
};

Device *
wav_audio_init(void)
{
    Device *wav_dev;
    IMMDeviceEnumerator *dev_enum = NULL;
    IMMDevice *dev = NULL;
    HRESULT res;

    wav_dev = (Device *)calloc(1, sizeof(Device));
    if (!wav_dev)
    {
        WAV_LOG_ERR("calloc() failed");
        return NULL;
    }

    res = CoInitializeEx(NULL,
			 COINIT_MULTITHREADED | COINIT_SPEED_OVER_MEMORY);
    if (SUCCEEDED(res))
        wav_dev->com_init = true;
    else if (res != RPC_E_CHANGED_MODE)
    {
        WAV_LOG_ERR("CoInitializeEx() failed");
        goto free_dev;
    }

    res = CoCreateInstance(&CLSID_MMDeviceEnumerator,
                           NULL,
                           CLSCTX_ALL,
                           &IID_IMMDeviceEnumerator,
                           (void**)&dev_enum);

    if (FAILED(res))
    {
        WAV_LOG_ERR("CoCreateInstance() failed");
        goto co_shutdown;
    }

    res = dev_enum->lpVtbl->GetDefaultAudioEndpoint(dev_enum,
                                                    eRender,
                                                    eMultimedia,
                                                    &dev);
    dev_enum->lpVtbl->Release(dev_enum);
    if (FAILED(res))
    {
        WAV_LOG_ERR("dev_enum Release() failed");
        goto co_shutdown;
    }

    res =dev->lpVtbl->Activate(dev,
                               &IID_IAudioClient,
                               CLSCTX_ALL,
                               NULL,
                               (void**)&(wav_dev->client));
    dev->lpVtbl->Release(dev);
    if (FAILED(res))
    {
        WAV_LOG_ERR("Activate() failed");
        goto co_shutdown;
    }

    return wav_dev;

  co_shutdown:
    if (wav_dev->com_init)
        CoUninitialize();
  free_dev:
    free(wav_dev);
    return NULL;
}

void
wav_audio_shutdown(Device *dev)
{
    if (!dev)
        return;

    if (dev->client)
        dev->client->lpVtbl->Stop(dev->client);
    if (dev->client_render)
        dev->client_render->lpVtbl->Release(dev->client_render);
    if (dev->client)
        dev->client->lpVtbl->Release(dev->client);

    if (dev->com_init)
        CoUninitialize();
    free(dev);
}

bool
wav_audio_set(Device *dev, const Wav_File *wav)
{
    WAVEFORMATEX fmt;
    HRESULT res;

    if (!dev || !wav)
        return false;

    /* additional test: we divide later by block_align */
    if (wav->block_align == 0)
        return false;

    memset(&fmt, 0, sizeof(fmt));

    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = wav->num_channels;
    fmt.nSamplesPerSec = wav->sample_rate;
    fmt.wBitsPerSample = wav->bits_per_sample;
    fmt.nBlockAlign = wav->block_align;
    fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;

    /* buffer size in seconds */
    const float BUFFER_SIZE_IN_SECONDS = 2.0f;
    /* hundred of nanoseconds */
    const int64_t REFTIMES_PER_SEC = 10000000;
    REFERENCE_TIME buffer_duration = (REFERENCE_TIME)(REFTIMES_PER_SEC * BUFFER_SIZE_IN_SECONDS);
    DWORD flags = (AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM |
                   AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY);

    res = dev->client->lpVtbl->Initialize(dev->client,
                                          AUDCLNT_SHAREMODE_SHARED,
                                          flags,
                                          buffer_duration,
                                          0,
                                          &fmt,
                                          NULL);
    if (FAILED(res))
    {
        WAV_LOG_ERR("Initialize() faild");
        return false;
    }

    res = dev->client->lpVtbl->GetService(dev->client,
                                          &IID_IAudioRenderClient,
                                          (void**)&(dev->client_render));
    if (FAILED(res))
    {
        WAV_LOG_ERR("GetService() faild");
        return false;
    }

    dev->data = (const uint8_t *)wav->samples;
    dev->data_size = wav->subchunk_2_size;
    dev->block_align = wav->block_align;

    return true;
}

static bool
_wav_audio_fill(Device *dev,
                UINT32 buffer_frames,
                UINT32 total_frames,
                UINT32 *written)
{
    HRESULT res;
    UINT32 padding;
    UINT32 available;
    UINT32 n;
    BYTE *buf;

    res = dev->client->lpVtbl->GetCurrentPadding(dev->client, &padding);
    if (FAILED(res))
        return false;

    available = buffer_frames - padding;
    n = total_frames - *written;
    if (n > available)
        n = available;
    if (n == 0)
        return true;

    res = dev->client_render->lpVtbl->GetBuffer(dev->client_render, n, &buf);
    if (FAILED(res))
        return false;

    memcpy(buf,
           dev->data + (size_t)(*written) * dev->block_align,
           (size_t)n * dev->block_align);

    res = dev->client_render->lpVtbl->ReleaseBuffer(dev->client_render, n, 0);
    if (FAILED(res))
        return false;

    *written += n;

    return true;
 }

bool
wav_audio_play(Device *dev)
{
    HRESULT res;
    UINT32 buffer_frames;
    UINT32 total_frames;
    UINT32 written = 0;
    UINT32 padding;

    if (!dev || !dev->client || !dev->data)
        return false;

    total_frames = dev->data_size / dev->block_align;

    res = dev->client->lpVtbl->GetBufferSize(dev->client, &buffer_frames);
    if (FAILED(res))
        return false;

    /* pre-fill the buffer so that there is no underrun at start */
    if (!_wav_audio_fill(dev, buffer_frames, total_frames, &written))
         return false;

    res = dev->client->lpVtbl->Start(dev->client);
    if (FAILED(res))
        return false;

    while (written < total_frames)
    {
        Sleep(10);
        if (!_wav_audio_fill(dev, buffer_frames, total_frames, &written))
        {
            dev->client->lpVtbl->Stop(dev->client);
            return false;
        }
    }

    do
    {
        Sleep(10);
        res = dev->client->lpVtbl->GetCurrentPadding(dev->client, &padding);
    } while (SUCCEEDED(res) && (padding > 0));

    dev->client->lpVtbl->Stop(dev->client);

    return true;
}
