#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include <unistd.h>

#include <AudioToolbox/AudioToolbox.h>

#include "wav_audio.h"
#include "wav_log.h"

struct Device
{
    AudioComponentInstance unit;
    const uint8_t *data;       /* PCM data (inside the mapped file) */
    uint32_t data_size;        /* in bytes */
    uint32_t block_align;      /* bytes per frame */
    _Atomic uint32_t pos;      /* bytes already given to CoreAudio */
    bool initialized;          /* AudioUnitInitialize() done */
};

/* Called by CoreAudio on its real-time thread: no malloc, no log, no lock. */
static OSStatus
_wav_audio_render_cb(void *ref,
                     AudioUnitRenderActionFlags *flags,
                     const AudioTimeStamp *timestamp,
                     UInt32 bus,
                     UInt32 nframes,
                     AudioBufferList *io_data)
{
    Device *dev = (Device *)ref;
    uint32_t pos;
    uint32_t remaining;
    uint32_t want;
    uint32_t n;
    UInt32 i;

    (void)flags;
    (void)timestamp;
    (void)bus;

    pos = atomic_load_explicit(&dev->pos, memory_order_relaxed);
    remaining = (pos < dev->data_size) ? (dev->data_size - pos) : 0;

    /* interleaved format: one buffer. If CoreAudio gives more, we silence them. */
    for (i = 0; i < io_data->mNumberBuffers; i++)
    {
        AudioBuffer *buf = &io_data->mBuffers[i];

        if (i > 0)
        {
            memset(buf->mData, 0, buf->mDataByteSize);
            continue;
        }

        want = nframes * dev->block_align;
        if (want > buf->mDataByteSize)
            want = buf->mDataByteSize;

        n = (want < remaining) ? want : remaining;
        memcpy(buf->mData, dev->data + pos, n);
        /* fill the end with silence (8 bits WAV is unsigned: silence is 0x80,
         * but this only happens at the very end of the file) */
        if (n < buf->mDataByteSize)
            memset((uint8_t *)buf->mData + n, 0, buf->mDataByteSize - n);

        atomic_store_explicit(&dev->pos, pos + n, memory_order_relaxed);
    }

    return noErr;
}

Device *
wav_audio_init(void)
{
    Device *wav_dev;
    AudioComponentDescription desc;
    AudioComponent comp;
    OSStatus res;

    wav_dev = (Device *)calloc(1, sizeof(Device));
    if (!wav_dev)
    {
        WAV_LOG_ERR("calloc() failed");
        return NULL;
    }

    memset(&desc, 0, sizeof(desc));
    desc.componentType = kAudioUnitType_Output;
    desc.componentSubType = kAudioUnitSubType_DefaultOutput;
    desc.componentManufacturer = kAudioUnitManufacturer_Apple;

    comp = AudioComponentFindNext(NULL, &desc);
    if (!comp)
    {
        WAV_LOG_ERR("AudioComponentFindNext() failed");
        goto free_dev;
    }

    res = AudioComponentInstanceNew(comp, &wav_dev->unit);
    if (res != noErr)
    {
        WAV_LOG_ERR("AudioComponentInstanceNew() failed (%d)", (int)res);
        goto free_dev;
    }

    return wav_dev;

  free_dev:
    free(wav_dev);
    return NULL;
}

void
wav_audio_shutdown(Device *dev)
{
    if (!dev)
        return;

    if (dev->unit)
    {
        AudioOutputUnitStop(dev->unit);
        if (dev->initialized)
            AudioUnitUninitialize(dev->unit);
        AudioComponentInstanceDispose(dev->unit);
    }

    free(dev);
}

bool
wav_audio_set(Device *dev, const Wav_File *wav)
{
    AudioStreamBasicDescription fmt;
    AURenderCallbackStruct cb;
    OSStatus res;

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

    /* format of the data we provide to the unit (input scope, bus 0).
     * The default output unit converts it to the device format.
     * WAV PCM is little endian (same as the host on x86 / ARM Macs),
     * 8 bits samples are unsigned, the others are signed. */
    memset(&fmt, 0, sizeof(fmt));
    fmt.mSampleRate = wav->sample_rate;
    fmt.mFormatID = kAudioFormatLinearPCM;
    fmt.mFormatFlags = kAudioFormatFlagIsPacked;
    if (wav->bits_per_sample != 8)
        fmt.mFormatFlags |= kAudioFormatFlagIsSignedInteger;
    fmt.mBytesPerPacket = wav->block_align;
    fmt.mFramesPerPacket = 1;
    fmt.mBytesPerFrame = wav->block_align;
    fmt.mChannelsPerFrame = wav->num_channels;
    fmt.mBitsPerChannel = wav->bits_per_sample;

    res = AudioUnitSetProperty(dev->unit,
                               kAudioUnitProperty_StreamFormat,
                               kAudioUnitScope_Input,
                               0,
                               &fmt,
                               sizeof(fmt));
    if (res != noErr)
    {
        WAV_LOG_ERR("AudioUnitSetProperty(StreamFormat) failed (%d)", (int)res);
        return false;
    }

    dev->data = (const uint8_t *)wav->samples;
    dev->data_size = wav->subchunk_2_size;
    dev->block_align = wav->block_align;
    atomic_store(&dev->pos, 0);

    cb.inputProc = _wav_audio_render_cb;
    cb.inputProcRefCon = dev;

    res = AudioUnitSetProperty(dev->unit,
                               kAudioUnitProperty_SetRenderCallback,
                               kAudioUnitScope_Input,
                               0,
                               &cb,
                               sizeof(cb));
    if (res != noErr)
    {
        WAV_LOG_ERR("AudioUnitSetProperty(SetRenderCallback) failed (%d)", (int)res);
        return false;
    }

    res = AudioUnitInitialize(dev->unit);
    if (res != noErr)
    {
        WAV_LOG_ERR("AudioUnitInitialize() failed (%d)", (int)res);
        return false;
    }
    dev->initialized = true;

    return true;
}

bool
wav_audio_play(Device *dev)
{
    OSStatus res;

    if (!dev || !dev->initialized || !dev->data)
        return false;

    res = AudioOutputUnitStart(dev->unit);
    if (res != noErr)
    {
        WAV_LOG_ERR("AudioOutputUnitStart() failed (%d)", (int)res);
        return false;
    }

    /* the render callback consumes the data on its own thread:
     * wait until everything has been given to CoreAudio */
    while (atomic_load_explicit(&dev->pos, memory_order_relaxed) < dev->data_size)
        usleep(10000);

    /* leave some time for the device buffers to be played */
    usleep(300000);

    AudioOutputUnitStop(dev->unit);

    return true;
}
