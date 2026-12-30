#ifndef CSYNTH_CLI_H
#define CSYNTH_CLI_H

#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include "../func/gen/const.h"
#include "../func/gen/wav.h"
#include "../io/writer.h"
#include "./perf.h"
#include "./terminal_run.h"
#ifdef CSYNTH_CLI_VIZ
#include "../func/monitor/observe.h"
#include "./viz.h"
#endif

typedef struct
{
    bool play, perf, viz, help;
    double start, duration, gain;
    char filename[PATH_MAX];
} Cli;

static bool cli_number(const char *arg, double *value)
{
    char *end;
    errno = 0;
    double n = strtod(arg, &end);
    if (errno || end == arg || *end || !isfinite(n) || n < 0)
    {
        return false;
    }
    *value = n;
    return true;
}

/** Parse before any expensive rendering. On --help the caller can exit immediately. */
csError cli_parse(int argc, char **argv, Cli *options)
{
    *options = (Cli){.gain = 1};
    for (int i = 1; i < argc; i++)
    {
        const char *arg = argv[i];
        if (!strcmp(arg, "--help") || !strcmp(arg, "-h"))
        {
            options->help = true;
            printf("Usage: %s [--play] [--write FILE | --wav] [--start SEC] [--duration SEC] [--gain FACTOR] [--perf] [--viz]\n"
                   "Play by default. --write exports a WAV, --wav chooses output/<name>.wav.\n"
                   "Add --play to hear the export. Loops need --duration to export.\n"
                   "--start skips seconds from the beginning. --gain is a linear multiplier (default 1).\n"
                   "--perf reports playback load. --viz opens the visualizer. Both enable playback.\n",
                   argv[0]);
            return csErrorNone;
        }
        if (!strcmp(arg, "--play"))
        {
            options->play = true;
        }
        else if (!strcmp(arg, "--perf"))
        {
            options->perf = true;
        }
        else if (!strcmp(arg, "--viz"))
        {
#ifdef CSYNTH_CLI_VIZ
            options->viz = true;
#else
            return error_type_message(csErrorInvalidArgument, "--viz requires a build with -DCSYNTH_CLI_VIZ -lSDL2");
#endif
        }
        else if (!strcmp(arg, "--write") || !strcmp(arg, "--wav"))
        {
            if (options->filename[0])
            {
                return error_type_message(csErrorInvalidArgument, "Specify only one WAV output");
            }
            int length;
            if (!strcmp(arg, "--wav"))
            {
                const char *base = strrchr(argv[0], '/');
                length = snprintf(options->filename, PATH_MAX, "output/%s.wav", base ? base + 1 : argv[0]);
            }
            else
            {
                i++;
                if (i == argc || !argv[i][0] || argv[i][0] == '-')
                {
                    return error_type_message(csErrorInvalidArgument, "--write requires a filename");
                }
                length = snprintf(options->filename, PATH_MAX, "%s", argv[i]);
            }
            if (length < 0 || length >= PATH_MAX)
            {
                return error_type_message(csErrorInvalidArgument, "WAV path too long");
            }
        }
        else
        {
            double *value;
            if (!strcmp(arg, "--start"))
            {
                value = &options->start;
            }
            else if (!strcmp(arg, "--duration"))
            {
                value = &options->duration;
            }
            else if (!strcmp(arg, "--gain"))
            {
                value = &options->gain;
            }
            else
            {
                return error_type_message(csErrorInvalidArgument, "Unknown option %s (try --help)", arg);
            }
            i++;
            if (i == argc || !cli_number(argv[i], value) || (value == &options->duration && !*value))
            {
                return error_type_message(csErrorInvalidArgument, "Invalid or missing value for %s", arg);
            }
        }
    }
    options->play = options->play || !options->filename[0] || options->perf || options->viz;
    return csErrorNone;
}

// Resolve seconds once at the source rate. Zero length means an open-ended score.
static csError cli_range(const Cli *options, size_t rate, size_t length, size_t *start, size_t *frames)
{
    double first = options->start * (double)rate + .5;
    double count = options->duration * (double)rate + .5;
    if (!(first >= .5 && first <= UINT32_MAX && count >= .5 && count <= UINT32_MAX) || (options->duration && count < 1))
    {
        return error_type_message(csErrorInvalidArgument, "Time outside the supported frame range");
    }
    *start = (size_t)first;
    *frames = (size_t)count;
    if (length)
    {
        if (*start >= length)
        {
            return error_type_message(csErrorInvalidArgument, "--start is past the end of the piece");
        }
        size_t available = length - *start;
        if (!*frames || *frames > available)
        {
            *frames = available;
        }
    }
    if (!*frames && options->filename[0])
    {
        return error_type_message(csErrorInvalidArgument, "Use --duration to export a loop");
    }
    return csErrorNone;
}

static csError cli_play(const Cli *options, size_t count, Func **channels, size_t rate, size_t start, size_t frames, double gain, Keys *keys)
{
    RunLoop audio = options->perf ? perf_run_channels(count, channels) : player_run_channels(count, channels);
    if (!audio.context)
    {
        return csErrorMemoryAlloc;
    }
    PlayerRun *player = options->perf ? &((Perf *)audio.context)->playback : audio.context;
    player->sample_rate = rate;
    player->gain = gain;
    player->start = start;

    RunLoop loops[5] = {audio, interrupt_run(), sleep_run(PLAY_SLEEP_DURATION)};
    size_t n = 3;
    if (keys && !options->viz)
    {
        loops[n++] = computer(keys);
    }
    if (frames)
    {
        loops[n++] = time_run((double)frames / (double)rate);
    }
#ifdef CSYNTH_CLI_VIZ
    if (options->viz)
    {
        // The CLI accepts mono or stereo. Observe each channel before output gain.
        Trace left = {0}, right = {0};
        Func *signals[] = {observe_after(&left, start, channels[0]), NULL};
        if (count == 2)
        {
            signals[1] = observe_after(&right, start, channels[1]);
            loops[n++] = viz_keys(keys, row(scope(&left, "left"), scope(&right, "right")),
                                  row(spectrogram(&left, "left"), spectrogram(&right, "right")));
        }
        else
        {
            loops[n++] = viz_keys(keys, scope(&left, "mix"), spectrogram(&left, "mix"));
        }
        player->channels = signals;
        return run_loop_run(n, loops);
    }
#endif
    return run_loop_run(n, loops);
}

// A PCM mix is already at its output level. With unity gain the writer
// can copy the selected frames directly, without a second sampler.
static csError cli_buffer(const Cli *options, PcmBuffer song)
{
    csError error = csErrorNone;
    if (options->filename[0] && options->gain == 1)
    {
        error = writer_write_filename(&song, options->filename);
        if (error || !options->play)
        {
            return error;
        }
    }
    Func *tick = const_(1. / (double)song.sample_rate);
    Func *mix[2] = {wav_create(song, false, 0, tick)};
    if (song.channel_count == 2)
    {
        mix[1] = wav_create(song, false, 1, tick);
    }
    if (options->filename[0] && options->gain != 1)
    {
        error = writer_channels((double)song.sample_count / (double)song.sample_rate, 0, options->gain, NULL, options->filename, song.sample_rate, song.channel_count, mix);
    }
    if (!error && options->play)
    {
        error = cli_play(options, song.channel_count, mix, song.sample_rate, 0, song.sample_count, options->gain, NULL);
    }
    return error;
}

/** Use a borrowed, already mixed mono or stereo buffer. The caller retains ownership. */
csError cli_pcm(const Cli *options, PcmBuffer song)
{
    if (!song.samples || !song.sample_count || !song.sample_rate || (song.channel_count != 1 && song.channel_count != 2) ||
        !isfinite(options->gain) || options->gain < 0)
    {
        return error_type(csErrorInvalidArgument);
    }
    size_t start, frames;
    csError error = cli_range(options, song.sample_rate, song.sample_count, &start, &frames);
    if (error)
    {
        return error;
    }
    song.samples += start * song.channel_count;
    song.sample_count = frames;
    error = cli_buffer(options, song);
    // The borrowed samples are still live when we release the playback graph.
    func_free();
    return error;
}

static csError cli_score(const Cli *options, double duration, Keys *keys, size_t count, Func **channels)
{
    double length = duration * SAMPLE_RATE + .5;
    if (!(duration >= 0 && length <= UINT32_MAX) || (duration && length < 1))
    {
        return error_type(csErrorInvalidArgument);
    }
    size_t start, frames;
    csError error = cli_range(options, SAMPLE_RATE, (size_t)length, &start, &frames);
    if (error)
    {
        return error;
    }
    double gain = options->gain * PLAYER_GAIN;
    if (!options->filename[0])
    {
        return cli_play(options, count, channels, SAMPLE_RATE, start, frames, gain, keys);
    }

    // Keep file I/O off the audio thread. For --write --play, replay the
    // actual export so a stateful or randomized score runs only once.
    error = writer_channels((double)frames / SAMPLE_RATE, start, gain, NULL, options->filename, SAMPLE_RATE, count, channels);
    if (error || !options->play)
    {
        return error;
    }
    PcmBuffer saved = {0};
    error = reader_read_filename(&saved, options->filename);
    if (error)
    {
        return error;
    }
    Cli replay = {.play = true, .perf = options->perf, .viz = options->viz, .gain = 1};
    error = cli_buffer(&replay, saved);
    reader_free(&saved);
    return error;
}

static csError cli_run(int argc, char **argv, double duration, Keys *keys, size_t count, Func **channels)
{
    Cli options;
    csError error = cli_parse(argc, argv, &options);
    if (!error && !options.help)
    {
        error = cli_score(&options, duration, keys, count, channels);
    }
    cleanup_all();
    return error;
}

/**
 * Use cli_time or cli_time_stereo for a fixed length in seconds.
 * Use cli or cli_stereo for loops. Exporting a loop requires --duration.
 *
 *     return cli_time_stereo(argc, argv, 76, left, right);
 *
 *     ./demo/pieces/afterburn.c --start 60 --duration 10
 *     ./demo/pieces/night_train.c --duration 30 --write output/train.wav
 *     ./demo/pieces/slipstream.c --write output/mix.wav --play --gain 0.8
 *
 * Playback is the default. --start runs the earlier audio silently to preserve
 * the state of the instruments and effects. For pre-rendered scores such as
 * Undertow, cli_pcm selects the excerpt after the full render.
 * See --help for all flags. The demos enable --viz when sdl2-config is available.
 */
csError cli_time(int argc, char **argv, double duration, Func *input) { return cli_run(argc, argv, duration, NULL, ARGS_FUNC(input)); }
csError cli_time_stereo(int argc, char **argv, double duration, Func *left, Func *right) { return cli_run(argc, argv, duration, NULL, ARGS_FUNC(left, right)); }
csError cli(int argc, char **argv, Func *input) { return cli_time(argc, argv, 0, input); }
csError cli_stereo(int argc, char **argv, Func *left, Func *right) { return cli_time_stereo(argc, argv, 0, left, right); }
csError cli_keyboard(int argc, char **argv, Keys *keys, Func *input) { return cli_run(argc, argv, 0, keys, ARGS_FUNC(input)); }

#endif // CSYNTH_CLI_H
