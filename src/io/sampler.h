#ifndef CSYNTH_SAMPLER_H
#define CSYNTH_SAMPLER_H

#include "../core/func.h"
#include "../core/gen.h"
#include "../util/error.h"
#include "../util/math.h"
#include "../util/progress.h"

#define SAMPLE_RATE 44100 // 44.1 kHz
#define DISPLAY_RATE 10   // 10 FPS
#define COMPUTE_RATE 200  // 200 Hz

typedef int16_t sample_t;

/**
 * @brief Sampler state
 */
typedef struct
{
    /** @brief Array of output channels */
    Gen **channels;
    /** @brief Number of output channels */
    size_t count;
    /** @brief Sampling context passed into generator */
    Eval eval;
    /** @brief Linear gain applied only at the output, before quantization. */
    double gain;
} Sampler;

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
    Sampler *sampler = (Sampler *)malloc_(sizeof(Sampler));
    if (sampler == NULL)
    {
        return error_null(csErrorMemoryAlloc);
    }
    Gen **channels = (Gen **)malloc_(count * sizeof(Gen *));
    if (channels == NULL)
    {
        free_(sampler);
        return error_null(csErrorMemoryAlloc);
    }
    for (size_t index = 0; index < count; index++)
    {
        Func *input = inputs[index];
        Gen *channel = gen_create(input);
        if (channel == NULL)
        {
            for (size_t i = 0; i < index; i++)
            {
                gen_free(channels[i]);
            }
            free_(channels);
            free_(sampler);
            return error_null_message(csErrorInit, "Unable to build channel %zu", index + 1);
        }
        channels[index] = channel;
    }
    double tick = 1.0 / (double)sample_rate;
    Eval eval = {
        .wall_tick = tick,
        .compute_time = 1.0,
        .compute_tick = COMPUTE_RATE * tick,
    };
    eval.params[EvalParamDisplayTick] = DISPLAY_RATE * tick;
    eval.params[EvalParamPitchTick] = tick;
    eval.params[EvalParamTempoTick] = tick;
    eval.params[EvalParamSustainTick] = tick;
    *sampler = (Sampler){
        .channels = channels,
        .count = count,
        .eval = eval,
        .gain = 1,
    };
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
        sampler_eval_next(&sampler->eval);
        for (size_t c = 0; c < sampler->count; c++)
        {
            gen_eval(sampler->channels[c], &sampler->eval);
        }
    }
    progress_finish(&progress);
}

/** Write frame_count interleaved frames to a buffer of frame_count * sampler->count samples. */
void sampler_sample(Sampler *sampler, size_t frame_count, sample_t *buffer)
{
    for (size_t frame = 0; frame < frame_count; frame++)
    {
        sampler_eval_next(&sampler->eval);
        for (size_t index = 0; index < sampler->count; index++)
        {
            double output = gen_eval(sampler->channels[index], &sampler->eval);
            *(buffer++) = sampler_quantize(output * sampler->gain);
        }
    }
}

void sampler_free(Sampler *sampler)
{
    for (size_t index = 0; index < sampler->count; index++)
    {
        gen_free(sampler->channels[index]);
    }
    free_(sampler->channels);
    sampler->channels = NULL;
    free_(sampler);
}

size_t sampler_gen_count(Sampler *sampler)
{
    size_t sum = 0;
    for (size_t index = 0; index < sampler->count; index++)
    {
        sum += gen_count(sampler->channels[index]);
    }
    return sum;
}

#endif // CSYNTH_SAMPLER_H
