#ifndef CSYNTH_WAV_PLOT_H
#define CSYNTH_WAV_PLOT_H

#include "../../../src/io/ppm_header.h"
#include "./audio.h"

static const size_t max_pixels = UINT32_MAX / sizeof(uint32_t);

static csError write_plot(const char *filename, uint32_t *pixels, size_t width, size_t height)
{
    ppm_bgra_to_rgb((unsigned char *)pixels, width, height);
    return ppm_write_filename(filename, width, height, (unsigned char *)pixels);
}

// Each column is an FFT of the most recent window, initially padded with silence.
static csError gram(size_t window_size, double step_seconds, const PcmBuffer *buffer, const char *out_filename, size_t channel)
{
    double step = step_seconds * (double)buffer->sample_rate;
    if (!(step >= 1 && step <= (double)buffer->sample_count))
    {
        return error_type_message(csErrorInvalidArgument, "Step must span at least one sample and fit in the recording");
    }
    size_t step_size = (size_t)step;
    size_t width = buffer->sample_count / step_size;
    size_t height = window_size / 2;
    if (!height || !width || width > max_pixels / height)
    {
        return error_type_message(csErrorInvalidArgument, "Invalid spectrogram dimensions");
    }
    csError error;
    uint32_t *pixels = calloc_(width * height, sizeof(uint32_t));
    double *window = calloc_(window_size, sizeof(double));
    double *spectrum = malloc_(height * sizeof(double));
    if (!pixels || !window || !spectrum)
    {
        error = error_type(csErrorMemoryAlloc);
        goto cleanup;
    }
    size_t offset = 0;
    for (size_t x = 0; x < width; x++)
    {
        for (size_t i = 0; i < step_size; i++)
        {
            window[offset % window_size] = audio_sample(buffer, offset, channel);
            offset++;
        }
        fourier_transform(window, window_size, offset, spectrum);
        for (size_t y = 0; y < height; y++)
        {
            pixels[y * width + x] = fourier_value_to_color(spectrum[height - y - 1]);
        }
    }
    error = write_plot(out_filename, pixels, width, height);
    printf("Bin size: %.3f Hz\n", (double)buffer->sample_rate / (double)window_size);
cleanup:
    free_(spectrum);
    free_(window);
    free_(pixels);
    return error;
}

static size_t db_row(double db, double range, size_t height)
{
    double scaled = (db + range) / range * (double)height;
    return height - 1 - (size_t)math_clamp(scaled, 0.0, (double)(height - 1));
}

static csError fft(size_t window_size, const PcmBuffer *buffer, const char *out_filename, size_t channel, size_t height, double db_range)
{
    size_t width = window_size / 2;
    if (!height || !width || width > max_pixels / height)
    {
        return error_type_message(csErrorInvalidArgument, "Invalid FFT dimensions");
    }
    double bin_size = (double)buffer->sample_rate / (double)window_size;
    double *spectrum = audio_spectrum(buffer, channel, window_size);
    if (!spectrum)
    {
        return error_type(csErrorMemoryAlloc);
    }
    uint32_t *pixels = calloc_(width * height, sizeof(uint32_t));
    if (!pixels)
    {
        free_(spectrum);
        return error_type(csErrorMemoryAlloc);
    }
    // Draw horizontal guides every 20 dB.
    const uint32_t colors[] = {0xFF300000, 0xFF002000, 0xFF000050};
    for (size_t j = 1; (double)j < db_range / 20; j++)
    {
        uint32_t *row = pixels + db_row(-20.0 * (double)j, db_range, height) * width;
        for (size_t x = 0; x < width; x++)
        {
            row[x] = colors[j % 3];
        }
    }
    for (size_t x = 0; x < width; x++)
    {
        size_t y = db_row(fourier_value_to_db(spectrum[x]), db_range, height);
        pixels[y * width + x] = 0xFFFFFFFF;
    }
    csError error = write_plot(out_filename, pixels, width, height);
    printf("Bin size: %.3f Hz\n", bin_size);
    free_(pixels);
    free_(spectrum);
    return error;
}

// A negative argument requests that many cycles. Zero chooses a count automatically.
static double scope_frequency(const PcmBuffer *buffer, size_t channel, size_t height, double periods)
{
    double samples[1024];
    audio_window(buffer, channel, 0, samples, ARRAY_SIZE(samples));
    double frequency, db;
    fourier_find_dominant(samples, ARRAY_SIZE(samples), buffer->sample_rate, &frequency, &db);
    if (frequency <= 0.0)
    {
        return 0;
    }
    printf("Detected frequency: %.2f Hz\n", frequency);
    if (!periods)
    {
        periods = fmax(1.0, floor((double)height * frequency / (double)buffer->sample_rate));
        printf("Detected periods: %.0f\n", periods);
    }
    return frequency / periods;
}

static csError scope(double frequency, const PcmBuffer *buffer, const char *out_filename, size_t channel, size_t height)
{
    if (frequency <= 0.0)
    {
        frequency = scope_frequency(buffer, channel, height, -frequency);
        if (frequency <= 0.0)
        {
            return error_type_message(csErrorNotFound, "No dominant frequency found");
        }
    }
    double period = (double)buffer->sample_rate / frequency;
    if (!height || !(period > 0 && period <= (double)(max_pixels / height)))
    {
        return error_type_message(csErrorInvalidArgument, "Invalid scope dimensions");
    }
    size_t width = (size_t)ceil(period);
    uint32_t *pixels = calloc_(width * height, sizeof(uint32_t));
    if (!pixels)
    {
        return error_type(csErrorMemoryAlloc);
    }
    for (size_t x = 0; x < width; x++)
    {
        pixels[(height / 2) * width + x] = 0xFF222222;
    }
    for (size_t i = 0; i < buffer->sample_count; i++)
    {
        double amplitude = audio_sample(buffer, i, channel);
        size_t y = (size_t)math_clamp((double)height * (amplitude + 1.0) / 2.0, 0.0, (double)(height - 1));
        size_t x = (size_t)fmod((double)i, period);
        uint32_t shade = (uint32_t)math_clamp(16.0 + 240.0 * (double)i / (double)buffer->sample_count, 0.0, 255.0);
        pixels[y * width + x] = 0xFF000000 | (shade << 16) | (shade << 8) | shade;
    }
    printf("Period: %.3f samples\n", period);
    csError error = write_plot(out_filename, pixels, width, height);
    free_(pixels);
    return error;
}

#endif // CSYNTH_WAV_PLOT_H
