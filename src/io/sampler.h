#ifndef CSYNTH_SAMPLER_H
#define CSYNTH_SAMPLER_H

#include "../core/func.h"
#include "../core/gen.h"
#include "../util/error.h"
#include "../util/math.h"
#include "../util/progress.h"

#define SAMPLE_RATE 44100 // 44.1 kHz
#define COMPUTE_RATE 200  // 200 Hz

typedef int16_t sample_t;

// A source is a generator tree evaluated once per frame. Outputs and
// share() use the same list. Only explicit shares reuse a source.
typedef struct Source
{
    Func *func;
    Gen *gen;
    double value;
    struct Source *next;
} Source;

typedef struct
{
    Source *first;
    Source *last;
} SourceList;

/**
 * @brief Sampler state
 */
typedef struct
{
    /** @brief Output sources in channel order. Read value after sampler_next. */
    Source **channels;
    /** @brief Number of output channels */
    size_t count;
    /** @brief All sources, with dependencies before readers. */
    SourceList sources;
    /** @brief Sampling context passed into generator */
    Eval eval;
    /** @brief Linear gain applied only at the output, before quantization. */
    double gain;
} Sampler;

void sampler_free(Sampler *sampler)
{
    // Readers may still refer to source values during teardown.
    for (Source *source = sampler->sources.first; source; source = source->next)
    {
        gen_free(source->gen);
    }
    free_(sampler->channels);
    Source *source = sampler->sources.first;
    while (source)
    {
        Source *next = source->next;
        free_(source);
        source = next;
    }
    free_(sampler);
}

static double *sampler_lookup(const Scope *scope, Func *name);

static Source *sampler_source(Func *func, SourceList *sources)
{
    Func *producer = func;
    if (func && (func->flags & FuncFlagFrameRef))
    {
        if (func->count != 1)
        {
            return error_null(csErrorInvalidArgument);
        }
        for (Source *source = sources->first; source; source = source->next)
        {
            if (source->func == func)
            {
                return source;
            }
        }
        producer = func->args[0];
    }
    Scope root = {.lookup = sampler_lookup, .owner = sources};
    Gen *gen = gen_build(producer, &root);
    if (!gen)
    {
        return NULL;
    }
    Source *source = malloc_(sizeof(Source));
    if (!source)
    {
        gen_free(gen);
        return error_null(csErrorMemoryAlloc);
    }
    *source = (Source){.func = func, .gen = gen};

    // Append after building the input so its dependencies run first.
    if (sources->last)
    {
        sources->last->next = source;
    }
    else
    {
        sources->first = source;
    }
    sources->last = source;
    return source;
}

// A shared input is always built at the root, outside its readers' scopes.
static double *sampler_lookup(const Scope *scope, Func *name)
{
    if (!(name->flags & FuncFlagFrameRef))
    {
        return NULL;
    }
    Source *source = sampler_source(name, scope->owner);
    return source ? &source->value : NULL;
}

/**
 * @brief Create a sampler with multiple channels.
 *
 * @param sample_rate Sample rate, e.g. 44100.
 * @param count Number of channels.
 * @param inputs Array of input functions.
 * @return Sampler* Sampler instance.
 */
Sampler *sampler_create(size_t sample_rate, size_t count, Func **inputs)
{
    Sampler *sampler = calloc_(1, sizeof(Sampler));
    if (!sampler)
    {
        return error_null(csErrorMemoryAlloc);
    }
    sampler->channels = malloc_(count * sizeof(Source *));
    if (!sampler->channels)
    {
        free_(sampler);
        return error_null(csErrorMemoryAlloc);
    }
    for (size_t index = 0; index < count; index++)
    {
        Source *channel = sampler_source(inputs[index], &sampler->sources);
        if (!channel)
        {
            sampler_free(sampler);
            return error_null_message(csErrorInit, "Unable to build channel %zu", index + 1);
        }
        sampler->channels[index] = channel;
    }
    sampler->count = count;
    double tick = 1.0 / (double)sample_rate;
    Eval eval = {
        .wall_tick = tick,
        .compute_time = 1.0,
        .compute_tick = COMPUTE_RATE * tick,
    };
    eval.params[EvalParamPitchTick] = tick;
    eval.params[EvalParamTempoTick] = tick;
    eval.params[EvalParamSustainTick] = tick;
    sampler->eval = eval;
    sampler->gain = 1;
    return sampler;
}

sample_t sampler_quantize(double output)
{
    if (!isfinite(output))
    {
        return 0;
    }
    return (sample_t)math_clamp(output * 0x8000, -0x8000, 0x7FFF);
}

/** Advance only the clock, for example on a private FFT lookahead. */
void sampler_eval_next(Eval *eval)
{
    eval->wall_time += eval->wall_tick;
    eval->compute_time += eval->compute_tick;
    if (eval->compute_time >= 1.0)
    {
        eval->compute_flag = true;
        eval->compute_time -= 1.0;
    }
    else
    {
        eval->compute_flag = false;
    }
}

/** Advance the clock and evaluate one frame, including all output channels. */
void sampler_next(Sampler *sampler)
{
    sampler_eval_next(&sampler->eval);
    for (Source *source = sampler->sources.first; source; source = source->next)
    {
        source->value = gen_eval(source->gen, &sampler->eval);
    }
}

/** Advance the entire graph before playback so delays, noise and controls stay in sync. */
void sampler_skip(Sampler *sampler, size_t frames)
{
    if (!frames)
    {
        return;
    }
    Progress progress = progress_begin("Skipping", frames);
    for (size_t i = 0; i < frames; i++)
    {
        progress_update(&progress, i);
        sampler_next(sampler);
    }
    progress_finish(&progress);
}

/** Write frame_count interleaved frames to a buffer of frame_count * sampler->count samples. */
void sampler_sample(Sampler *sampler, size_t frame_count, sample_t *buffer)
{
    for (size_t frame = 0; frame < frame_count; frame++)
    {
        sampler_next(sampler);
        for (size_t index = 0; index < sampler->count; index++)
        {
            double output = sampler->channels[index]->value;
            *(buffer++) = sampler_quantize(output * sampler->gain);
        }
    }
}

/** Count actual generators, including readers and each source tree once. */
size_t sampler_gen_count(Sampler *sampler)
{
    size_t sum = 0;
    for (Source *source = sampler->sources.first; source; source = source->next)
    {
        sum += gen_count(source->gen);
    }
    return sum;
}

#endif // CSYNTH_SAMPLER_H
