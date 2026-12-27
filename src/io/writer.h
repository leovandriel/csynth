#ifndef CSYNTH_WRITER_H
#define CSYNTH_WRITER_H

#include <stdio.h>
#include <string.h>

#include "../util/cleanup.h"
#include "./file.h"
#include "./reader.h"
#include "./wav_header.h"

#define WRITER_BUFFER_SIZE 4096

// Open the destination only after validation and sampler setup have succeeded.
// A caller-supplied stream stays open.
static csError writer_begin(FILE **file, const char *filename, WavHeader *header)
{
    if (filename)
    {
        *file = fopen_(filename, "wb");
        if (!*file)
        {
            return error_type_message(csErrorFileOpen, "Unable to open file: %s", filename);
        }
    }
    return *file ? wav_header_write_file(header, *file) : error_type(csErrorInvalidArgument);
}

static csError writer_finish(FILE *file, const char *filename, csError error)
{
    if (filename && file && fclose_(file) == EOF && !error)
    {
        return error_type(csErrorFileClose);
    }
    return error;
}

static csError writer_pcm(PcmBuffer *buffer, FILE *file, const char *filename)
{
    if (buffer->sample_count && !buffer->samples)
    {
        return error_type(csErrorInvalidArgument);
    }
    WavHeader header = {0};
    csError error = wav_header_update(&header, buffer->sample_count, buffer->channel_count, buffer->sample_rate);
    if (error)
    {
        return error;
    }
    error = writer_begin(&file, filename, &header);
    size_t count = buffer->sample_count * buffer->channel_count;
    if (!error && count && fwrite(buffer->samples, sizeof(sample_t), count, file) != count)
    {
        error = error_type(csErrorFileWrite);
    }
    return writer_finish(file, filename, error);
}

csError writer_write_file(PcmBuffer *buffer, FILE *file) { return writer_pcm(buffer, file, NULL); }
csError writer_write_filename(PcmBuffer *buffer, const char *filename) { return writer_pcm(buffer, NULL, filename); }

static csError writer_channels(double duration, size_t start, double gain, FILE *file, const char *filename, size_t sample_rate, size_t channel_count, Func **channels)
{
    double frames = duration * (double)sample_rate + 0.5;
    if (!(duration >= 0 && frames <= UINT32_MAX) || (channel_count && !channels))
    {
        return error_type(csErrorInvalidArgument);
    }
    uint32_t sample_count = (uint32_t)frames;
    WavHeader header = {0};
    csError error = wav_header_update(&header, sample_count, channel_count, sample_rate);
    if (error)
    {
        return error;
    }
    Sampler *sampler = sampler_create(sample_rate, channel_count, channels);
    if (!sampler)
    {
        return error_type_message(csErrorInit, "Unable to create sampler for WAV output");
    }
    // Even a very wide interleaved frame must fit in one write.
    size_t capacity = channel_count > WRITER_BUFFER_SIZE ? channel_count : WRITER_BUFFER_SIZE;
    sample_t *buffer = malloc_(capacity * sizeof(*buffer));
    if (!buffer)
    {
        sampler_free(sampler);
        return error_type(csErrorMemoryAlloc);
    }
    size_t buffer_samples = capacity / channel_count;
    error = writer_begin(&file, filename, &header);
    sampler->gain = gain;
    if (!error)
    {
        sampler_skip(sampler, start);
    }
    while (!error && sample_count)
    {
        size_t samples = buffer_samples < sample_count ? buffer_samples : sample_count;
        sampler_sample(sampler, samples, buffer);
        size_t count = fwrite(buffer, sizeof(sample_t), channel_count * samples, file);
        if (count != channel_count * samples)
        {
            error = error_type(csErrorFileWrite);
            break;
        }
        sample_count -= samples;
    }
    free_(buffer);
    sampler_free(sampler);
    return writer_finish(file, filename, error);
}

/** Sample duration seconds into a caller-owned stream and keep the composition. */
csError writer_write_channels_no_cleanup(double duration, FILE *file, size_t sample_rate, size_t channel_count, Func **channels)
{
    return writer_channels(duration, 0, 1, file, NULL, sample_rate, channel_count, channels);
}

csError writer_write_channels_file(double duration, FILE *file, size_t sample_rate, size_t count, Func **channels)
{
    csError error = writer_write_channels_no_cleanup(duration, file, sample_rate, count, channels);
    cleanup_all();
    return error;
}

csError writer_write_channels_filename(double duration, const char *filename, size_t sample_rate, size_t channel_count, Func **channels)
{
    csError error = writer_channels(duration, 0, 1, NULL, filename, sample_rate, channel_count, channels);
    // On open failure the caller can retry with another filename.
    if (error != csErrorFileOpen)
    {
        cleanup_all();
    }
    return error;
}

csError write_channels(double duration, const char *filename, size_t count, Func **channels) { return writer_write_channels_filename(duration, filename, SAMPLE_RATE, count, channels); } /* writer_ */
csError write_mono(double duration, const char *filename, Func *input) { return write_channels(duration, filename, ARGS_FUNC(input)); }                                                   /* writer_ */
csError write_mono_(double duration, Func *input) { return write_mono(duration, DEFAULT_WAV_FILENAME, input); }                                                                           /* writer_ */
csError write_stereo(double duration, const char *filename, Func *left, Func *right) { return write_channels(duration, filename, ARGS_FUNC(left, right)); }                               /* writer_ */

#endif // CSYNTH_WRITER_H
