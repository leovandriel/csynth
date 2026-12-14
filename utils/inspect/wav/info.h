#ifndef CSYNTH_WAV_INFO_H
#define CSYNTH_WAV_INFO_H

#include "./audio.h"

/**
 * @brief Format an integer with commas.
 *
 * @param n Integer to format.
 * @param buffer Buffer to store the formatted string.
 * @return char* Pointer to the formatted string.
 */
static char *fint(long long n, char *buffer)
{
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%lld", n);

    int len = (int)strlen(tmp);
    int outlen = len + (len - 1) / 3;
    buffer[outlen] = '\0';

    int in = len - 1;
    int count = 0;

    for (int i = outlen - 1; i >= 0; i--)
    {
        buffer[i] = tmp[in--];
        if (++count == 3 && in >= 0)
        {
            buffer[--i] = ',';
            count = 0;
        }
    }
    return buffer;
}

static csError info(const char *filename)
{
    WavHeader header = {0};
    csError error = wav_header_read_filename(&header, filename);
    if (error != csErrorNone)
    {
        return error;
    }
    size_t frames, channels, rate;
    error = wav_header_parse(&header, &frames, &channels, &rate);
    if (error)
    {
        return error;
    }
    char buffer[64];
    printf("Filename   : %s\n", filename);
    printf("Samples    : %s\n", fint((long long)frames, buffer));
    printf("Seconds    : %.3f\n", audio_seconds(frames, rate));
    printf("Riff type  : %.4s\n", header.riff_type);
    printf("File size  : %s\n", fint(header.file_size, buffer));
    printf("File type  : %.4s\n", header.file_type);
    printf("Format mark: %.4s\n", header.format_mark);
    printf("Format size: %s\n", fint(header.format_size, buffer));
    printf("Format type: %s\n", fint(header.format_type, buffer));
    printf("Channels   : %s\n", fint((long long)channels, buffer));
    printf("Sample rate: %s\n", fint((long long)rate, buffer));
    printf("Byte rate  : %s\n", fint(header.byte_rate, buffer));
    printf("Block align: %s\n", fint(header.block_align, buffer));
    printf("Sample bits: %s\n", fint(header.bits_sample, buffer));
    printf("Data chunk : %.4s\n", header.data_chunk);
    printf("Data size  : %s\n", fint(header.data_size, buffer));
    return csErrorNone;
}

#endif // CSYNTH_WAV_INFO_H
