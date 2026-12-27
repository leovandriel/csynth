#ifndef CSYNTH_PERF_H
#define CSYNTH_PERF_H

#include <stdatomic.h>
#include <time.h>

#include "./play.h"

typedef struct
{
    size_t frames, blocks, evals;
    size_t over_budget, underflows;
    double audio, elapsed, longest;
} PerfStats;

typedef struct
{
    PlayerRun playback;
    PerfStats total, interval, snapshot;
    atomic_bool ready;
    FILE *out;
} Perf;

static double perf_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void perf_add(PerfStats *stats, size_t frames, size_t evals, double audio, double elapsed, PaStreamCallbackFlags flags)
{
    stats->frames += frames;
    stats->blocks++;
    stats->evals += evals;
    stats->audio += audio;
    stats->elapsed += elapsed;
    if (elapsed > stats->longest)
    {
        stats->longest = elapsed;
    }
    stats->over_budget += elapsed > audio;
    stats->underflows += (flags & paOutputUnderflow) != 0;
}

static int perf_callback(const void *input, void *output, unsigned long frames, const PaStreamCallbackTimeInfo *info, PaStreamCallbackFlags flags, void *data)
{
    Perf *run = data;
    Sampler *sampler = run->playback.player.sampler;
    size_t before = sampler->eval.gen_count;
    double start = perf_now();
    int result = player_callback(input, output, frames, info, flags, sampler);
    double elapsed = perf_now() - start;
    double audio = (double)frames * sampler->eval.wall_tick;
    size_t evals = sampler->eval.gen_count - before;
    perf_add(&run->total, frames, evals, audio, elapsed, flags);
    perf_add(&run->interval, frames, evals, audio, elapsed, flags);

    // The run loop owns the snapshot while ready. If busy, keep accumulating.
    if (run->interval.audio >= 1 && !atomic_load(&run->ready))
    {
        run->snapshot = run->interval;
        run->interval = (PerfStats){0};
        atomic_store(&run->ready, true);
    }
    return result;
}

static csError perf_init(void *context)
{
    Perf *run = context;
    PlayerRun *playback = &run->playback;
    return player_open_callback(&playback->player, playback->sample_rate, playback->gain, playback->start, playback->count, playback->channels, perf_callback, run);
}

static void perf_print(FILE *out, const char *label, const PerfStats *stats)
{
    fprintf(out, "%s %.1f%% load  %.2f ms max  %zu/%zu over budget  underflows %zu  %.0f evals/frame",
            label, 100 * stats->elapsed / stats->audio, 1000 * stats->longest,
            stats->over_budget, stats->blocks, stats->underflows, (double)stats->evals / (double)stats->frames);
}

static csRunOrError perf_tick(void *context)
{
    Perf *run = context;
    if (atomic_load(&run->ready))
    {
        if (isatty(fileno(run->out)))
        {
            perf_print(run->out, "\r\e[Kperf", &run->snapshot);
            fflush(run->out);
        }
        atomic_store(&run->ready, false);
    }
    return (csRunOrError){.run = csContinue};
}

static void perf_free(void *context)
{
    Perf *run = context;
    // Stop the callback before reading its totals, including the last partial interval.
    player_close(&run->playback.player);
    if (run->total.frames)
    {
        perf_print(run->out, isatty(fileno(run->out)) ? "\r\e[Ktotal" : "total", &run->total);
        fputc('\n', run->out);
    }
}

/** Report callback load once per second in a terminal and print a summary on exit. */
RunLoop perf_run_channels(size_t count, Func **channels)
{
    Perf *run = calloc_(1, sizeof(Perf));
    if (run)
    {
        run->playback = (PlayerRun){.sample_rate = SAMPLE_RATE, .gain = PLAYER_GAIN, .count = count, .channels = channels};
        run->out = stderr;
        atomic_init(&run->ready, false);
    }
    return (RunLoop){.init = perf_init, .tick = perf_tick, .free = perf_free, .context = run, .manage_context = true};
}

#define perf_run(...) perf_run_channels(ARGS_FUNC(__VA_ARGS__))
#define play_perf(__input, ...) run_loop(perf_run(__input), interrupt_run(), sleep_run(PLAY_SLEEP_DURATION), __VA_ARGS__)
#define play_perf_stereo(__left, __right, ...) run_loop(perf_run(__left, __right), interrupt_run(), sleep_run(PLAY_SLEEP_DURATION), __VA_ARGS__)

#endif // CSYNTH_PERF_H
