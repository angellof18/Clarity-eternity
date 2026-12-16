#ifndef WAV_PRIVATE_H
#define WAV_PRIVATE_H

static __inline__ unsigned char
wav_read_uint8(const unsigned char *ptr)
{
    return *ptr;
}

static __inline__ unsigned short
wav_read_uint16_be(const unsigned char *ptr)
{
    return (unsigned short)((ptr[0] << 8) | ptr[1]);
}

static __inline__ unsigned short
wav_read_uint16_le(const unsigned char *ptr)
{
    return (unsigned short)((ptr[1] << 8) | ptr[0]);
}

static __inline__ unsigned int
wav_read_uint32_be(const unsigned char *ptr)
{
    return (unsigned int)((ptr[0] << 24) | (ptr[1] << 16) | (ptr[2] << 8) | ptr[3]);
}

static __inline__ unsigned int
wav_read_uint32_le(const unsigned char *ptr)
{
    return (unsigned int)((ptr[3] << 24) | (ptr[2] << 16) | (ptr[1] << 8) | ptr[0]);
}

#endif
