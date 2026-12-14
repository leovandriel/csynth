//usr/bin/gcc "$0" -o bin/inspect_wav -Wall -Wextra -O3 -lm $([ "$1" = play ] && echo -DWAV_PLAYBACK -lportaudio) && ./bin/inspect_wav "$@"; exit $?

// To convert MP3 to WAV: ffmpeg -i in.mp3 -fflags bitexact out.wav

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "./wav/analyze.h"
#include "./wav/cut.h"
#include "./wav/info.h"
#include "./wav/play.h"
#include "./wav/plot.h"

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

// Commands that analyze or play samples require a nonempty first channel.
// Metadata and cuts also work on empty files.
static csError read_audio(PcmBuffer *buffer, const char *filename)
{
    csError error = reader_read_filename(buffer, filename);
    if (!error && !buffer->sample_count)
    {
        return error_type_message(csErrorWav, "No samples for requested channel");
    }
    return error;
}

static int inspect(int argc, char **argv, PcmBuffer *buffer)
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
        csError error = read_audio(buffer, argv[2]);
        return error ? error : play(*buffer);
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
            csError error = read_audio(buffer, argv[3]);
            return error ? error : scope(frequency, buffer, argv[4], 0, 512);
        }
        fprintf(stderr, "Usage: %s scope frequency-or-neg-periods in-filename out-filename\n", argv[0]);
    }
    else if (!strcmp(tool, "gram"))
    {
        double step;
        if (argc == 6 && parse_window(argv[2], &window) && parse_double(argv[3], &step) && step > 0)
        {
            csError error = read_audio(buffer, argv[4]);
            return error ? error : gram(window, step, buffer, argv[5], 0);
        }
        fprintf(stderr, "Usage: %s gram window-exp(1-16) step-seconds in-filename out-filename\n", argv[0]);
    }
    else if (!strcmp(tool, "fft"))
    {
        if (argc == 5 && parse_window(argv[2], &window))
        {
            csError error = read_audio(buffer, argv[3]);
            return error ? error : fft(window, buffer, argv[4], 0, 512, 160.0);
        }
        fprintf(stderr, "Usage: %s fft window-exp(1-16) in-filename out-filename\n", argv[0]);
    }
    else if (!strcmp(tool, "dominant") || !strcmp(tool, "melody"))
    {
        if (argc == 4 && parse_window(argv[2], &window))
        {
            csError error = read_audio(buffer, argv[3]);
            if (error)
            {
                return error;
            }
            return !strcmp(tool, "dominant") ? dominant(window, buffer, 0, 10) : melody(window, buffer, 0, -80.0);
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

int main(int argc, char **argv)
{
    PcmBuffer buffer = {0};
    int status = inspect(argc, argv, &buffer);
    reader_free(&buffer);
    return status;
}
