#ifndef CSYNTH_CONVOLVE_DIRECT_H
#define CSYNTH_CONVOLVE_DIRECT_H

#include "../../core/func.h"
#include "../../core/gen.h"

typedef struct
{
    size_t delay;
    double gain;
} ConvolveDirectTap;

typedef struct
{
    size_t remaining;
    size_t capacity;
    size_t cursor;
    double *history;
    size_t count;
    ConvolveDirectTap *taps;
} ConvolveDirectContext;

static void convolve_direct_free(__U size_t count, void *context_)
{
    ConvolveDirectContext *context = context_;
    free_(context->history);
    free_(context->taps);
}

static csError convolve_direct_alloc(ConvolveDirectContext *context, size_t taps)
{
    context->history = malloc_(context->capacity * sizeof(double));
    context->taps = malloc_(taps * sizeof(ConvolveDirectTap));
    if (!context->history || !context->taps)
    {
        convolve_direct_free(0, context);
        return error_type(csErrorMemoryAlloc);
    }
    return csErrorNone;
}

static csError convolve_direct_init(__U size_t count, __U Gen **args, void *context_)
{
    ConvolveDirectContext *context = context_;
    return convolve_direct_alloc(context, context->capacity);
}

static double convolve_direct_eval(__U size_t count, Gen **args, Eval *eval, void *context_)
{
    ConvolveDirectContext *context = context_;
    size_t cursor = context->cursor;
    // The response at delay k first contributes on input sample k.
    if (context->remaining)
    {
        double gain = gen_eval(args[0], eval);
        if (gain != 0)
        {
            context->taps[context->count++] = (ConvolveDirectTap){cursor, gain};
        }
        context->remaining--;
    }

    // Each tap adds a scaled copy of a past input, including delay zero.
    context->history[cursor] = gen_eval(args[1], eval);
    double output = 0;
    for (size_t i = 0; i < context->count; i++)
    {
        ConvolveDirectTap tap = context->taps[i];
        size_t index = cursor >= tap.delay ? cursor - tap.delay : cursor + context->capacity - tap.delay;
        output += tap.gain * context->history[index];
    }
    context->cursor = cursor + 1 == context->capacity ? 0 : cursor + 1;
    return output;
}

/** @brief Sum each nonzero tap in the first length samples of response. */
Func *convolve_direct_create(size_t length, Func *response, Func *input)
{
    if (!length || length > SIZE_MAX / sizeof(ConvolveDirectTap) || !response || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    ConvolveDirectContext initial = {.remaining = length, .capacity = length};
    return func_create(convolve_direct_init, convolve_direct_eval, convolve_direct_free, NULL, sizeof(initial), &initial, FuncFlagNone, response, input);
}

#endif // CSYNTH_CONVOLVE_DIRECT_H
