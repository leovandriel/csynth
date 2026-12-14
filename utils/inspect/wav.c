//usr/bin/gcc "$0" -o bin/inspect_wav -Wall -Wextra -O3 -lm $([ "$1" = play ] && echo -DWAV_PLAYBACK -lportaudio) && ./bin/inspect_wav "$@"; exit $?

// To convert MP3 to WAV: ffmpeg -i in.mp3 -fflags bitexact out.wav

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../../src/io/ppm_header.h"
#include "../../src/io/reader.h"
#include "../../src/io/wav_header.h"
#include "../../src/io/writer.h"
#include "../../src/util/fourier.h"
#include "../../src/util/note.h"
#include "../../src/util/sort.h"

/**
 * @brief Format an integer with commas.
 *
 * @param n Integer to format.
 * @param buffer Buffer to store the formatted string.
 * @return char* Pointer to the formatted string.
 */
char *fint(long long n, char *buffer)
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

csError info(const char *filename)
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
    // wav_header_parse rejects zero rates. Clang loses the check on conversion to double.
    printf("Seconds    : %.3f\n", (double)frames / (double)rate); // NOLINT(clang-analyzer-optin.taint.TaintedDiv)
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

static csError read_audio(PcmBuffer *buffer, const char *filename, size_t channel)
{
    csError error = reader_read_filename(buffer, filename);
    if (error)
    {
        return error;
    }
    if (!buffer->sample_count || channel >= buffer->channel_count)
    {
        reader_free(buffer);
        return error_type_message(csErrorWav, "No samples for requested channel");
    }
    return csErrorNone;
}

#ifdef WAV_PLAYBACK
#include <portaudio.h>

typedef struct
{
    PcmBuffer buffer;
    size_t offset;
} PlayData;

static int play_callback(__U const void *input, void *output_, size_t count, __U const PaStreamCallbackTimeInfo *info, __U PaStreamCallbackFlags flags, void *data_)
{
    PlayData *data = (PlayData *)data_;
    int16_t *output = (int16_t *)output_;
    for (size_t frame = 0; frame < count; frame++)
    {
        for (size_t index = 0; index < data->buffer.channel_count; index++)
        {
            *(output++) = data->buffer.samples[data->offset];
            data->offset++;
            if (data->offset >= data->buffer.sample_count * data->buffer.channel_count)
            {
                data->offset = 0;
            }
        }
    }
    return paContinue;
}

/**
 * @brief Play a WAV file with PortAudio.
 *
 * @param filename Path to the WAV file to play.
 * @return csError Error code, zero on success.
 */
csError play(const char *filename)
{
    PlayData data = {0};
    csError error = read_audio(&data.buffer, filename, 0);
    if (error != csErrorNone)
    {
        return error;
    }
    PaError pa_error = Pa_Initialize();
    if (pa_error != paNoError)
    {
        reader_free(&data.buffer);
        return error_type_message(csErrorPortAudio, "Unable to initialize: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    PaStream *stream = NULL;
    pa_error = Pa_OpenDefaultStream(&stream, 0, (int)data.buffer.channel_count, paInt16, (int)data.buffer.sample_rate, 256, play_callback, &data);
    if (pa_error != paNoError)
    {
        Pa_Terminate();
        reader_free(&data.buffer);
        return error_type_message(csErrorPortAudio, "Unable to open stream: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    pa_error = Pa_StartStream(stream);
    if (pa_error != paNoError)
    {
        Pa_CloseStream(stream);
        Pa_Terminate();
        reader_free(&data.buffer);
        return error_type_message(csErrorPortAudio, "Unable to start stream: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    getchar();
    pa_error = Pa_StopStream(stream);
    if (pa_error != paNoError)
    {
        Pa_CloseStream(stream);
        Pa_Terminate();
        reader_free(&data.buffer);
        return error_type_message(csErrorPortAudio, "Unable to stop stream: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    pa_error = Pa_CloseStream(stream);
    if (pa_error != paNoError)
    {
        Pa_Terminate();
        reader_free(&data.buffer);
        return error_type_message(csErrorPortAudio, "Unable to close stream: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    pa_error = Pa_Terminate();
    if (pa_error != paNoError)
    {
        reader_free(&data.buffer);
        return error_type_message(csErrorPortAudio, "Unable to terminate: %s", Pa_GetErrorText(pa_error), pa_error);
    }
    reader_free(&data.buffer);
    return csErrorNone;
}
#endif // WAV_PLAYBACK

/**
 * @brief Cut a WAV file.
 *
 * @param start Start sample index.
 * @param length Maximum number of frames to copy.
 * @param in_filename Input filename.
 * @param out_filename Output filename.
 * @return csError Error code, zero on success.
 */
csError cut(size_t start, size_t length, const char *in_filename, const char *out_filename)
{
    PcmBuffer buffer = {0};
    csError error = reader_read_filename(&buffer, in_filename);
    if (error)
    {
        return error;
    }
    if (start > buffer.sample_count)
    {
        reader_free(&buffer);
        return error_type_message(csErrorInvalidArgument, "Start is past the end of the recording");
    }
    PcmBuffer slice = buffer;
    slice.sample_count -= start;
    if (length < slice.sample_count)
    {
        slice.sample_count = length;
    }
    if (start)
    {
        slice.samples += start * buffer.channel_count;
    }
    error = writer_write_filename(&slice, out_filename);
    reader_free(&buffer);
    return error;
}

// Bound the entire bitmap, including the conversion from BGRA to RGB.
static const size_t max_pixels = UINT32_MAX / sizeof(uint32_t);

/**
 * @brief Create a spectrogram of a WAV file.
 *
 * @param window_size FFT window size in samples
 * @param step_seconds Step size in seconds
 * @param in_filename Input filename
 * @param out_filename Output filename
 * @param channel Channel index
 * @return csError Error code, zero on success
 */
csError gram(size_t window_size, double step_seconds, const char *in_filename, const char *out_filename, size_t channel)
{
    PcmBuffer buffer = {0};
    csError error = read_audio(&buffer, in_filename, channel);
    if (error != csErrorNone)
    {
        return error;
    }
    double step = step_seconds * (double)buffer.sample_rate;
    if (!(step >= 1 && step <= (double)buffer.sample_count))
    {
        reader_free(&buffer);
        return error_type_message(csErrorInvalidArgument, "Step must span at least one sample and fit in the recording");
    }
    size_t step_size = (size_t)step;
    size_t width = buffer.sample_count / step_size;
    size_t height = window_size / 2;
    if (!width || width > max_pixels / height)
    {
        reader_free(&buffer);
        return error_type_message(csErrorInvalidArgument, "Invalid spectrogram dimensions");
    }
    uint32_t *image_buffer = (uint32_t *)calloc_(width * height, sizeof(uint32_t));
    if (image_buffer == NULL)
    {
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    double *in_buffer = calloc_(window_size, sizeof(double));
    if (in_buffer == NULL)
    {
        free_(image_buffer);
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    double *out_buffer = (double *)malloc_(height * sizeof(double));
    if (out_buffer == NULL)
    {
        free_(in_buffer);
        free_(image_buffer);
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    size_t sample_offset = 0, frame_offset = 0;
    for (size_t i = 0; i < buffer.sample_count; i++)
    {
        in_buffer[sample_offset % window_size] = (double)buffer.samples[i * buffer.channel_count + channel] / (double)0x8000;
        sample_offset++;
        if (sample_offset % step_size == 0)
        {
            fourier_transform(in_buffer, window_size, sample_offset, out_buffer);
            for (size_t j = 0; j < height; j++)
            {
                image_buffer[j * width + frame_offset] = fourier_value_to_color(out_buffer[height - j - 1]);
            }
            frame_offset++;
        }
    }
    ppm_bgra_to_rgb((unsigned char *)image_buffer, width, height);
    error = ppm_write_filename(out_filename, width, height, (unsigned char *)image_buffer);
    printf("Bin size: %.3f Hz\n", (double)buffer.sample_rate / (double)window_size);
    free_(out_buffer);
    free_(in_buffer);
    free_(image_buffer);
    reader_free(&buffer);
    return error;
}

/**
 * @brief Create a FFT plot of a given frequency.
 *
 * @param window_size FFT window size in samples
 * @param in_filename Input filename
 * @param out_filename Output filename
 * @param channel Channel index
 * @param height Height of the plot
 * @param db_range DB range
 * @return csError Error code, zero on success
 */
csError fft(size_t window_size, const char *in_filename, const char *out_filename, size_t channel, size_t height, double db_range)
{
    PcmBuffer buffer = {0};
    csError error = read_audio(&buffer, in_filename, channel);
    if (error != csErrorNone)
    {
        return error;
    }
    size_t width = window_size / 2;
    if (!height || !width || width > max_pixels / height)
    {
        reader_free(&buffer);
        return error_type_message(csErrorInvalidArgument, "Invalid FFT dimensions");
    }
    uint32_t *image_buffer = (uint32_t *)calloc_(width * height, sizeof(uint32_t));
    if (image_buffer == NULL)
    {
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    double *in_buffer = (double *)malloc_(window_size * sizeof(double));
    if (in_buffer == NULL)
    {
        free_(image_buffer);
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    for (size_t j = 1; (double)j < db_range / 20; j += 1)
    {
        size_t scaled = (size_t)math_clamp((-20.0 * (double)j + db_range) / db_range * (double)height, 0.0, (double)(height - 1));
        uint32_t *row = image_buffer + (height - scaled - 1) * width;
        for (size_t i = 0; i < width; i++)
        {
            row[i] = ((const uint32_t[]){0xFF300000, 0xFF002000, 0xFF000050})[j % 3];
        }
    }
    for (size_t i = 0; i < window_size; i++)
    {
        in_buffer[i] = (double)buffer.samples[(i % buffer.sample_count) * buffer.channel_count + channel] / (double)0x8000;
    }
    fourier_transform(in_buffer, window_size, 0, in_buffer);
    for (size_t j = 0; j < width; j++)
    {
        double db = fourier_value_to_db(in_buffer[j]);
        size_t scaled = (size_t)math_clamp((db + db_range) / db_range * (double)height, 0.0, (double)(height - 1));
        image_buffer[(height - scaled - 1) * width + j] = 0xFFFFFFFF;
    }
    ppm_bgra_to_rgb((unsigned char *)image_buffer, width, height);
    error = ppm_write_filename(out_filename, width, height, (unsigned char *)image_buffer);
    printf("Bin size: %.3f Hz\n", (double)buffer.sample_rate / (double)window_size);
    free_(in_buffer);
    free_(image_buffer);
    reader_free(&buffer);
    return error;
}

/**
 * @brief Create a scope plot of a given frequency.
 *
 * @param frequency Frequency that will be primarily visible
 * @param periods Number of periods to plot
 * @param in_filename Input filename
 * @param out_filename Output filename
 * @param channel Channel index
 * @param height Height of the plot
 * @return csError Error code, zero on success
 */
csError scope(double frequency_or_periods, const char *in_filename, const char *out_filename, size_t channel, size_t height)
{
    PcmBuffer buffer = {0};
    csError error = read_audio(&buffer, in_filename, channel);
    if (error != csErrorNone)
    {
        return error;
    }
    double frequency = frequency_or_periods;
    // Auto-detect frequency
    if (frequency_or_periods <= 0.0)
    {
        size_t window_size = 1 << 10;
        double *fft_array = (double *)malloc_(window_size * sizeof(double));
        if (fft_array == NULL)
        {
            reader_free(&buffer);
            return error_type(csErrorMemoryAlloc);
        }
        for (size_t i = 0; i < window_size; i++)
        {
            fft_array[i] = (double)buffer.samples[(i % buffer.sample_count) * buffer.channel_count + channel] / (double)0x8000;
        }
        double db = 0.0;
        fourier_find_dominant(fft_array, window_size, buffer.sample_rate, &frequency, &db);
        free_(fft_array);
        if (frequency <= 0.0)
        {
            reader_free(&buffer);
            return error_type_message(csErrorNotFound, "No dominant frequency found");
        }
        printf("Detected frequency: %.2f Hz\n", frequency);
        // Auto-detect period count
        double periods = -frequency_or_periods;
        if (frequency_or_periods == 0.0)
        {
            periods = fmax(1.0, floor((double)height * frequency / (double)buffer.sample_rate));
            printf("Detected periods: %.0f\n", periods);
        }
        frequency /= periods;
    }
    double period = (double)buffer.sample_rate / frequency;
    if (!(period > 0 && period <= (double)(max_pixels / height)))
    {
        reader_free(&buffer);
        return error_type_message(csErrorInvalidArgument, "Invalid scope dimensions");
    }
    size_t width = (size_t)ceil(period);
    uint32_t *image_buffer = (uint32_t *)calloc_(width * height, sizeof(uint32_t));
    if (image_buffer == NULL)
    {
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    for (size_t i = 0; i < width; i++)
    {
        image_buffer[(height / 2) * width + i] = 0xFF222222;
    }
    for (size_t i = 0; i < buffer.sample_count; i++)
    {
        double amplitude = (double)buffer.samples[(i % buffer.sample_count) * buffer.channel_count + channel] / (double)0x8000;
        size_t y = (size_t)math_clamp((double)height * (amplitude + 1.0) / 2.0, 0.0, (double)(height - 1));
        size_t color = (size_t)math_clamp((double)0x10 + (double)0xF0 * (double)i / (double)buffer.sample_count, 0.0, 0xFF);
        size_t x = (size_t)floor(fmod((double)i, period));
        image_buffer[y * width + x] = 0xFF000000 + (color << 16) + (color << 8) + color;
    }
    printf("Period: %.3f samples\n", period);
    ppm_bgra_to_rgb((unsigned char *)image_buffer, width, height); // assumes little endian
    error = ppm_write_filename(out_filename, width, height, (unsigned char *)image_buffer);
    free_(image_buffer);
    reader_free(&buffer);
    return error;
}

static int freq_compare(const void *a, const void *b, const void *context)
{
    double *array = (double *)context;
    double a_value = array[*(size_t *)a];
    double b_value = array[*(size_t *)b];
    return a_value < b_value ? 1 : (a_value > b_value ? -1 : 0);
}

/**
 * @brief Find the dominant frequencies in a WAV file.
 *
 * @param window_size FFT window size in samples
 * @param filename Input filename
 * @param channel Channel index
 * @param count Number of frequencies to find
 * @return csError Error code, zero on success
 */
csError dominant(size_t window_size, const char *filename, size_t channel, size_t count)
{
    PcmBuffer buffer = {0};
    csError error = read_audio(&buffer, filename, channel);
    if (error != csErrorNone)
    {
        return error;
    }
    size_t bins = window_size / 2;
    if (bins < 3 || bins > SIZE_MAX / sizeof(size_t))
    {
        reader_free(&buffer);
        return error_type_message(csErrorInvalidArgument, "Need a peak bin with two neighbors");
    }
    double *fft_array = (double *)malloc_(window_size * sizeof(double));
    if (fft_array == NULL)
    {
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    size_t *sort_array = calloc_(bins, sizeof(size_t));
    if (sort_array == NULL)
    {
        free_(fft_array);
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    for (size_t i = 0; i < window_size; i++)
    {
        fft_array[i] = (double)buffer.samples[(i % buffer.sample_count) * buffer.channel_count + channel] / (double)0x8000;
    }
    fourier_transform(fft_array, window_size, 0, fft_array);
    for (size_t i = 0; i < bins; i++)
    {
        sort_array[i] = i;
    }
    sort(sort_array, bins, sizeof(size_t), freq_compare, fft_array);
    double bin_size = (double)buffer.sample_rate / (double)window_size;
    double dominant_freq = -1.0, dominant_db = -1.0;
    size_t found = 0;
    for (size_t i = 0; i < bins; i++)
    {
        size_t index = sort_array[i];
        // ignore DC and Nyquist frequencies
        if (index == 0 || index == bins - 1)
        {
            continue;
        }
        // skip is near previous bin
        bool is_near = false;
        for (size_t j = 0; j < i; j++)
        {
            size_t diff = index > sort_array[j] ? index - sort_array[j] : sort_array[j] - index;
            if (diff <= 1)
            {
                is_near = true;
                break;
            }
        }
        if (is_near)
        {
            continue;
        }
        double frequency = -1.0, db = -1.0;
        if (!fourier_interpolate_max(fft_array, index, bin_size, &frequency, &db))
        {
            continue;
        }
        if (found == 0)
        {
            dominant_freq = frequency;
            dominant_db = db;
        }
        double note_index = note_frequency_to_index(frequency);
        double note_index_frac = note_index - round(note_index);
        char note[16];
        note_index_to_string(note_index, note, sizeof(note));
        printf("%.2f Hz (%s%.2f), %.2f dB (%s%.2f), %s%s%.0f%%\n",
               frequency,
               frequency >= dominant_freq ? "x" : "/",
               frequency >= dominant_freq ? frequency / dominant_freq : dominant_freq / frequency,
               db,
               db > dominant_db ? "+" : "-",
               db > dominant_db ? db - dominant_db : dominant_db - db,
               note,
               note_index_frac > 0.0 ? "+" : "-",
               fabs(note_index_frac) * 100.0);
        if (++found >= count)
        {
            break;
        }
    }
    free_(fft_array);
    free_(sort_array);
    reader_free(&buffer);
    return error;
}

/**
 * @brief Find the melody in a WAV file.
 *
 * @param window_size FFT window size in samples
 * @param filename Input filename
 * @param channel Channel index
 * @param db_threshold DB threshold, below this value is ignored
 * @return csError Error code, zero on success
 */
csError melody(size_t window_size, const char *filename, size_t channel, double db_threshold)
{
    PcmBuffer buffer = {0};
    csError error = read_audio(&buffer, filename, channel);
    if (error != csErrorNone)
    {
        return error;
    }
    double *fft_array = (double *)malloc_(window_size * sizeof(double));
    if (fft_array == NULL)
    {
        reader_free(&buffer);
        return error_type(csErrorMemoryAlloc);
    }
    for (size_t i = 0; i < buffer.sample_count / window_size; i++)
    {
        for (size_t j = 0; j < window_size; j++)
        {
            fft_array[j] = (double)buffer.samples[(i * window_size + j) * buffer.channel_count + channel] / (double)0x8000;
        }
        double frequency = -1.0, db = -1.0;
        fourier_find_dominant(fft_array, window_size, buffer.sample_rate, &frequency, &db);
        if (frequency < 1.0 || db < db_threshold)
        {
            continue;
        }
        double note_index = note_frequency_to_index(frequency);
        double note_index_frac = note_index - round(note_index);
        char note[16];
        note_index_to_string(note_index, note, sizeof(note));
        printf("%.3fs: %s %s%.0f%% (%.2f dB)\n",
               (double)(i * window_size) / (double)buffer.sample_rate,
               note,
               note_index_frac > 0.0 ? "+" : "-",
               fabs(note_index_frac) * 100.0,
               db);
    }

    free_(fft_array);
    reader_free(&buffer);
    return error;
}

static bool parse_size(const char *text, size_t *result)
{
    char *end;
    errno = 0;
    unsigned long long value = strtoull(text, &end, 10);
    if (!isdigit((unsigned char)*text) || *end || errno || value > SIZE_MAX)
    {
        return false;
    }
    *result = (size_t)value;
    return true;
}

static bool parse_double(const char *text, double *result)
{
    char *end;
    errno = 0;
    *result = strtod(text, &end);
    return end != text && !*end && !errno && isfinite(*result);
}

static bool parse_window(const char *text, size_t *window)
{
    // fourier_transform and the recursive FFT use about 48 stack bytes per sample.
    size_t exponent;
    if (!parse_size(text, &exponent) || exponent < 1 || exponent > 16)
    {
        return false;
    }
    *window = 1;
    for (size_t i = 0; i < exponent; i++)
    {
        *window *= 2;
    }
    return true;
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s info|play|cut|gram|fft|scope|dominant|melody ...\n", argv[0]);
        return 1;
    }
    const char *tool = argv[1];
    if (!strcmp(tool, "info") && argc == 3)
    {
        return info(argv[2]);
    }
    if (!strcmp(tool, "play") && argc == 3)
    {
#ifdef WAV_PLAYBACK
        return play(argv[2]);
#else
        return error_type_message(csErrorPortAudio, "For playback, compile with -DWAV_PLAYBACK -lportaudio");
#endif
    }

    size_t window;
    if (!strcmp(tool, "cut"))
    {
        size_t start, length;
        if (argc == 6 && parse_size(argv[2], &start) && parse_size(argv[3], &length))
        {
            return cut(start, length, argv[4], argv[5]);
        }
        fprintf(stderr, "Usage: %s cut start length in-filename out-filename\n", argv[0]);
    }
    else if (!strcmp(tool, "scope"))
    {
        double frequency;
        if (argc == 5 && parse_double(argv[2], &frequency))
        {
            return scope(frequency, argv[3], argv[4], 0, 512);
        }
        fprintf(stderr, "Usage: %s scope frequency-or-neg-periods in-filename out-filename\n", argv[0]);
    }
    else if (!strcmp(tool, "gram"))
    {
        double step;
        if (argc == 6 && parse_window(argv[2], &window) && parse_double(argv[3], &step) && step > 0)
        {
            return gram(window, step, argv[4], argv[5], 0);
        }
        fprintf(stderr, "Usage: %s gram window-exp(1-16) step-seconds in-filename out-filename\n", argv[0]);
    }
    else if (!strcmp(tool, "fft"))
    {
        if (argc == 5 && parse_window(argv[2], &window))
        {
            return fft(window, argv[3], argv[4], 0, 512, 160.0);
        }
        fprintf(stderr, "Usage: %s fft window-exp(1-16) in-filename out-filename\n", argv[0]);
    }
    else if (!strcmp(tool, "dominant") || !strcmp(tool, "melody"))
    {
        if (argc == 4 && parse_window(argv[2], &window))
        {
            return !strcmp(tool, "dominant") ? dominant(window, argv[3], 0, 10) : melody(window, argv[3], 0, -80.0);
        }
        fprintf(stderr, "Usage: %s %s window-exp(1-16) filename\n", argv[0], tool);
    }
    else if (!strcmp(tool, "info") || !strcmp(tool, "play"))
    {
        fprintf(stderr, "Usage: %s %s filename\n", argv[0], tool);
    }
    else
    {
        return error_type_message(csErrorInvalidArgument, "Unknown tool: %s", tool);
    }
    return 1;
}
