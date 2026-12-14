#ifndef CSYNTH_WAV_ANALYZE_H
#define CSYNTH_WAV_ANALYZE_H

#include "../../../src/util/note.h"
#include "../../../src/util/sort.h"
#include "./audio.h"

static int freq_compare(const void *a, const void *b, const void *context)
{
    double *array = (double *)context;
    double a_value = array[*(size_t *)a];
    double b_value = array[*(size_t *)b];
    return a_value < b_value ? 1 : (a_value > b_value ? -1 : 0);
}

// Ignore peaks next to a louder bin, which are usually part of the same peak.
static bool near_louder_bin(const size_t *order, size_t i)
{
    for (size_t j = 0; j < i; j++)
    {
        size_t diff = order[i] > order[j] ? order[i] - order[j] : order[j] - order[i];
        if (diff <= 1)
        {
            return true;
        }
    }
    return false;
}

static void print_note(double frequency, const char *separator)
{
    double index = note_frequency_to_index(frequency);
    double fraction = index - round(index);
    char note[16];
    note_index_to_string(index, note, sizeof(note));
    printf("%s%s%s%.0f%%", note, separator, fraction > 0.0 ? "+" : "-", fabs(fraction) * 100.0);
}

// List the strongest peaks relative to the first one.
static csError dominant(size_t window_size, const PcmBuffer *buffer, size_t channel, size_t count)
{
    size_t bins = window_size / 2;
    if (bins < 3 || bins > SIZE_MAX / sizeof(size_t))
    {
        return error_type_message(csErrorInvalidArgument, "Need a peak bin with two neighbors");
    }
    double bin_size = (double)buffer->sample_rate / (double)window_size;
    double *spectrum = audio_spectrum(buffer, channel, window_size);
    if (!spectrum)
    {
        return error_type(csErrorMemoryAlloc);
    }
    size_t *order = calloc_(bins, sizeof(size_t));
    if (!order)
    {
        free_(spectrum);
        return error_type(csErrorMemoryAlloc);
    }
    for (size_t i = 0; i < bins; i++)
    {
        order[i] = i;
    }
    sort(order, bins, sizeof(size_t), freq_compare, spectrum);
    double dominant_freq = -1.0, dominant_db = -1.0;
    size_t found = 0;
    for (size_t i = 0; i < bins && found < count; i++)
    {
        size_t index = order[i];
        if (index == 0 || index == bins - 1 || near_louder_bin(order, i))
        {
            continue;
        }
        double frequency, db;
        if (!fourier_interpolate_max(spectrum, index, bin_size, &frequency, &db))
        {
            continue;
        }
        if (found++ == 0)
        {
            dominant_freq = frequency;
            dominant_db = db;
        }
        printf("%.2f Hz (%s%.2f), %.2f dB (%s%.2f), ",
               frequency, frequency >= dominant_freq ? "x" : "/",
               frequency >= dominant_freq ? frequency / dominant_freq : dominant_freq / frequency,
               db, db > dominant_db ? "+" : "-", fabs(db - dominant_db));
        print_note(frequency, "");
        putchar('\n');
    }
    free_(spectrum);
    free_(order);
    return csErrorNone;
}

// Print the strongest note in each complete window.
static csError melody(size_t window_size, const PcmBuffer *buffer, size_t channel, double db_threshold)
{
    double *fft_array = malloc_(window_size * sizeof(double));
    if (fft_array == NULL)
    {
        return error_type(csErrorMemoryAlloc);
    }
    for (size_t i = 0; i < buffer->sample_count / window_size; i++)
    {
        size_t start = i * window_size;
        audio_window(buffer, channel, start, fft_array, window_size);
        double frequency = -1.0, db = -1.0;
        fourier_find_dominant(fft_array, window_size, buffer->sample_rate, &frequency, &db);
        if (frequency < 1.0 || db < db_threshold)
        {
            continue;
        }
        printf("%.3fs: ", audio_seconds(start, buffer->sample_rate));
        print_note(frequency, " ");
        printf(" (%.2f dB)\n", db);
    }
    free_(fft_array);
    return csErrorNone;
}

#endif // CSYNTH_WAV_ANALYZE_H
