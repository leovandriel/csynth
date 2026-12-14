#ifndef CSYNTH_READER_H
#define CSYNTH_READER_H

#include <stdio.h>
#include <string.h>

#include "./file.h"
#include "./wav_header.h"

/**
 * @brief PCM samples.
 */
typedef struct
{
    /** @brief PCM sample data. */
    sample_t *samples;
    /** @brief Number of samples. */
    size_t sample_count;
    /** @brief Number of channels. */
    size_t channel_count;
    /** @brief Sample rate, e.g. 44100. */
    size_t sample_rate;
} PcmBuffer;

/**
 * @brief Read samples from a WAV file.
 *
 * @param buffer Sample data buffer.
 * @param file File handle to read from.
 * @return csError Error code, zero on success.
 */
csError reader_read_file(PcmBuffer *buffer, FILE *file)
{
    WavHeader header = {0};
    csError error = wav_header_read_file(&header, file);
    if (error != csErrorNone)
    {
        return error;
    }
    error = wav_header_parse(&header, &buffer->sample_count, &buffer->channel_count, &buffer->sample_rate);
    if (error != csErrorNone)
    {
        return error;
    }
    // Grow only as data arrives. A short file (including a pipe) can
    // advertise up to 4 GiB of samples in its header.
    size_t count = header.data_size / sizeof(sample_t);
    size_t read_count = 0;
    sample_t *samples = NULL;
    while (read_count < count)
    {
        size_t chunk = read_count ? read_count : 32768;
        if (chunk > count - read_count)
        {
            chunk = count - read_count;
        }
        size_t capacity = read_count + chunk;
        if (capacity > SIZE_MAX / sizeof(sample_t))
        {
            free_(samples);
            return error_type(csErrorMemoryAlloc);
        }
        sample_t *grown = realloc_(samples, capacity * sizeof(sample_t));
        if (!grown)
        {
            free_(samples);
            return error_type(csErrorMemoryAlloc);
        }
        samples = grown;
        if (fread(samples + read_count, sizeof(sample_t), chunk, file) != chunk)
        {
            free_(samples);
            return error_type(csErrorFileRead);
        }
        read_count = capacity;
    }
    buffer->samples = samples;
    return csErrorNone;
}

sample_t reader_sample(PcmBuffer *buffer, double time, int channel)
{
    double frame = time * (double)buffer->sample_rate + 0.5;
    if (channel < 0 || (size_t)channel >= buffer->channel_count || !(time >= 0 && frame < (double)buffer->sample_count))
    {
        return 0;
    }
    return buffer->samples[(size_t)frame * buffer->channel_count + (size_t)channel];
}

void reader_free(PcmBuffer *buffer)
{
    free_(buffer->samples);
}

csError reader_read_filename(PcmBuffer *buffer, const char *filename)
{
    FILE *file = fopen_(filename, "rb");
    if (file == NULL)
    {
        return error_type_message(csErrorFileOpen, "Unable to open file: %s", filename);
    }
    csError error = reader_read_file(buffer, file);
    if (error != csErrorNone)
    {
        fclose_(file);
        return error;
    }
    if (fclose_(file) == EOF)
    {
        reader_free(buffer);
        buffer->samples = NULL;
        return error_type(csErrorFileClose);
    }
    return csErrorNone;
}

#endif // CSYNTH_READER_H
