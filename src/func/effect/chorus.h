#ifndef CSYNTH_CHORUS_H
#define CSYNTH_CHORUS_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../mem/buffer.h"

/** @see chorus_create */
typedef struct
{
    /** @brief Buffer for storing delayed samples. */
    Buffer buffer;
    /** @brief Index of the next sample to write. */
    size_t index;
} ChorusContext;

static double chorus_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    ChorusContext *context = (ChorusContext *)context_;
    double tick = gen_eval(args[0], eval);
    double modulation = gen_eval(args[1], eval);
    double delay = gen_eval(args[2], eval);
    double depth = gen_eval(args[3], eval);
    double input = gen_eval(args[4], eval);
    if (eval == NULL || eval->compute_flag)
    {
        size_t size = buffer_sample_count(delay, tick);
        buffer_resize(&context->buffer, size, &context->index);
    }
    double output = input;
    double *samples = context->buffer.samples;
    if (context->buffer.size > 0 && tick > 0)
    {
        double length = (double)context->buffer.size;
        double tap = depth / tick * modulation + length * .5;
        // Let deep modulation wrap around the delay line in either direction.
        if (tap < 0 || tap >= length)
        {
            tap = fmod(floor(tap), length);
            if (tap < 0)
            {
                tap += length;
            }
        }
        size_t offset = isfinite(tap) ? (size_t)tap : 0;
        size_t index = (context->index + context->buffer.size - offset) % context->buffer.size;
        output = 0.5 * (input + samples[index]);
        samples[context->index] = input;
        if (++context->index >= context->buffer.size)
        {
            context->index = 0;
        }
    }
    return output;
}

static void chorus_reset(void *context_, CS_UNUSED const void *initial_)
{
    ChorusContext *context = (ChorusContext *)context_;
    buffer_reset(&context->buffer, &context->index);
}

static void chorus_free(CS_UNUSED size_t count, void *context_)
{
    ChorusContext *context = (ChorusContext *)context_;
    buffer_free(&context->buffer);
}

/**
 * @brief Create a function that implements a chorus effect.
 *
 * @param tick Periods per sample.
 * @param modulation Modulation signal, typically a sine wave.
 * @param delay Delay time in seconds, typically 20ms.
 * @param depth Modulation depth in seconds, typically 3ms.
 * @param input Input signal.
 * @return Func* Chorus function.
 */
Func *chorus_create(Func *tick, Func *modulation, Func *delay, Func *depth, Func *input)
{
    Func *func = func_create(NULL, chorus_eval, chorus_free, NULL, sizeof(ChorusContext), NULL, FuncFlagNone, tick, modulation, delay, depth, input);
    return func_with_reset(func, chorus_reset);
}

#endif // CSYNTH_CHORUS_H
