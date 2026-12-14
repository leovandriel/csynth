#ifndef CSYNTH_WAV_AUDIO_H
#define CSYNTH_WAV_AUDIO_H

#include "../../../src/io/reader.h"
#include "../../../src/util/fourier.h"

static double audio_seconds(size_t frames, size_t sample_rate)
{
    // wav_header_parse rejects zero rates. Clang loses the check on conversion to double.
    return (double)frames / (double)sample_rate; // NOLINT(clang-analyzer-optin.taint.TaintedDiv)
}

static double audio_sample(const PcmBuffer *buffer, size_t frame, size_t channel)
{
    if (channel >= buffer->channel_count || frame >= buffer->sample_count)
    {
        return 0;
    }
    const sample_t *samples = buffer->samples + frame * buffer->channel_count;
    return (double)samples[channel] / 32768.0;
}

// Wrap short recordings to fill an analysis window.
static void audio_window(const PcmBuffer *buffer, size_t channel, size_t frame, double *samples, size_t count)
{
    for (size_t i = 0; i < count; i++)
    {
        samples[i] = audio_sample(buffer, (frame + i) % buffer->sample_count, channel);
    }
}

// The caller owns the returned array. The first half holds the magnitude bins.
static double *audio_spectrum(const PcmBuffer *buffer, size_t channel, size_t window_size)
{
    double *samples = malloc_(window_size * sizeof(double));
    if (samples)
    {
        audio_window(buffer, channel, 0, samples, window_size);
        fourier_transform(samples, window_size, 0, samples);
    }
    return samples;
}

#endif // CSYNTH_WAV_AUDIO_H
