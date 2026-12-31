#ifndef CSYNTH_CONVOLVE_DIRECT_H
#define CSYNTH_CONVOLVE_DIRECT_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/math.h"

typedef struct
{
    size_t delay;
    double gain;
} ConvolveDirectTap;

typedef struct
{
    bool started;
    size_t remaining;
    size_t capacity;
    size_t cursor;
    double *history;
    size_t count;
    ConvolveDirectTap *taps;
} ConvolveDirectContext;

static void convolve_direct_free(CS_UNUSED size_t count, void *context_)
{
    ConvolveDirectContext *context = context_;
    free_(context->history);
    free_(context->taps);
    *context = (ConvolveDirectContext){0};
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

static csError convolve_direct_init(CS_UNUSED size_t count, CS_UNUSED Gen **args, void *context_)
{
    ConvolveDirectContext *context = context_;
    return convolve_direct_alloc(context, context->capacity);
}

static double convolve_direct_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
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

static void convolve_direct_reset(void *context_, CS_UNUSED const void *initial)
{
    ConvolveDirectContext *context = context_;
    context->started = false;
    context->count = 0;
    context->cursor = 0;
}

static double convolve_direct_tick_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    ConvolveDirectContext *context = context_;
    if (!context->started)
    {
        size_t length = math_period_samples(gen_eval(args[0], eval));
        if (length != context->capacity)
        {
            convolve_direct_free(0, context);
            if (length && length <= SIZE_MAX / sizeof(ConvolveDirectTap))
            {
                context->capacity = length;
                convolve_direct_alloc(context, length);
            }
        }
        context->remaining = context->capacity;
        context->started = true;
    }
    return context->capacity ? convolve_direct_eval(2, args + 1, eval, context) : 0;
}

/** Sample tick (periods per sample) once per reset to size the response. */
Func *convolve_direct_tick_create(Func *tick, Func *response, Func *input)
{
    if (!tick || !response || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    Func *func = func_create(NULL, convolve_direct_tick_eval, convolve_direct_free, NULL, sizeof(ConvolveDirectContext), NULL, FuncFlagNone, tick, response, input);
    return func_with_reset(func, convolve_direct_reset);
}

#endif // CSYNTH_CONVOLVE_DIRECT_H
