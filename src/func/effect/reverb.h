#ifndef CSYNTH_REVERB_H
#define CSYNTH_REVERB_H

#include <stdlib.h>
#include <string.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../mem/buffer.h"

/** @see reverb_create */
typedef struct
{
    /** @brief Buffer to store samples. */
    Buffer buffer;
    /** @brief Index of the next sample. */
    size_t index;
} ReverbContext;

static double reverb_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    ReverbContext *context = (ReverbContext *)context_;
    double tick = gen_eval(args[0], eval);
    double decay = gen_eval(args[1], eval);
    double input = gen_eval(args[2], eval);
    if (eval == NULL || eval->compute_flag)
    {
        size_t size = buffer_sample_count(1, tick);
        buffer_resize(&context->buffer, size, &context->index);
    }
    double *samples = context->buffer.samples;
    double output = input;
    if (context->buffer.size > 0)
    {
        samples[context->index] = samples[context->index] * decay + input;
        output = samples[context->index];
        if (++context->index >= context->buffer.size)
        {
            context->index = 0;
        }
    }
    return output;
}

static void reverb_reset(void *context_, CS_UNUSED const void *initial_)
{
    ReverbContext *context = (ReverbContext *)context_;
    buffer_reset(&context->buffer, &context->index);
}

static void reverb_free(CS_UNUSED size_t count, void *context_)
{
    ReverbContext *context = (ReverbContext *)context_;
    buffer_free(&context->buffer);
}

/**
 * @brief Create a function that generates reverb, using fixed interval and
 * decay.
 *
 * @param tick Periods per sample.
 * @param decay Decay factor per period.
 * @param input Input signal.
 * @return Func* Reverb function.
 */
Func *reverb_create(Func *tick, Func *decay, Func *input)
{
    Func *func = func_create(NULL, reverb_eval, reverb_free, NULL, sizeof(ReverbContext), NULL, FuncFlagNone, tick, decay, input);
    return func_with_reset(func, reverb_reset);
}

#endif // CSYNTH_REVERB_H
