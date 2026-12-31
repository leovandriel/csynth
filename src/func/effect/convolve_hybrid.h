#ifndef CSYNTH_CONVOLVE_HYBRID_H
#define CSYNTH_CONVOLVE_HYBRID_H

#include "../../util/fourier.h"
#include "./convolve_direct.h"

typedef struct
{
    ConvolveDirectContext direct;
    size_t block_size;
    size_t slots;
    size_t completed;
    size_t head_taps;
    complex double *responses;
    complex double *inputs;
    complex double *output;
} ConvolveHybridContext;

static void convolve_hybrid_free(CS_UNUSED size_t count, void *context_)
{
    ConvolveHybridContext *context = context_;
    convolve_direct_free(0, &context->direct);
    free_(context->responses);
    free_(context->inputs);
    free_(context->output);
    *context = (ConvolveHybridContext){.block_size = context->block_size};
}

static csError convolve_hybrid_init(CS_UNUSED size_t count, CS_UNUSED Gen **args, void *context_)
{
    ConvolveHybridContext *context = context_;
    // The first block and the block being captured are summed directly.
    size_t fft = 2 * context->block_size;
    csError error = convolve_direct_alloc(&context->direct, 2 * context->block_size);
    if (error)
    {
        return error;
    }
    size_t bytes = fft * sizeof(complex double);
    context->responses = malloc_(context->slots * bytes);
    context->inputs = malloc_(context->slots * bytes);
    context->output = malloc_(bytes);
    if (!context->responses || !context->inputs || !context->output)
    {
        convolve_hybrid_free(0, context);
        return error_type(csErrorMemoryAlloc);
    }
    return csErrorNone;
}

// The first block stays direct so the sound starts immediately. Move
// each subsequent block to the FFT as soon as its last sample arrives.
static void convolve_hybrid_partition(ConvolveHybridContext *context)
{
    ConvolveDirectContext *direct = &context->direct;
    size_t index = context->completed++;
    if (index == 0)
    {
        context->head_taps = direct->count;
        return;
    }
    size_t fft = 2 * context->block_size;
    complex double *response = context->responses + index * fft;
    memset(response, 0, fft * sizeof(*response));
    for (size_t i = context->head_taps; i < direct->count; i++)
    {
        ConvolveDirectTap tap = direct->taps[i];
        response[tap.delay % context->block_size] = tap.gain;
    }
    fourier_fft(response, fft, false);
    direct->count = context->head_taps;
}

// Overlap-save. Transform the last two blocks of input, then pair each
// response block with the input window from that many blocks ago.
static void convolve_hybrid_tail(ConvolveHybridContext *context)
{
    ConvolveDirectContext *direct = &context->direct;
    size_t fft = 2 * context->block_size;
    size_t slots = context->slots;
    size_t slot = direct->cursor / context->block_size;
    size_t begin = direct->cursor + direct->capacity - fft;
    complex double *input = context->inputs + slot * fft;
    for (size_t i = 0; i < fft; i++)
    {
        input[i] = direct->history[(begin + i) % direct->capacity];
    }
    fourier_fft(input, fft, false);

    complex double *output = context->output;
    memset(output, 0, fft * sizeof(*output));
    for (size_t delay = 1; delay < context->completed; delay++)
    {
        complex double *response = context->responses + delay * fft;
        input = context->inputs + ((slot + slots + 1 - delay) % slots) * fft;
        for (size_t i = 0; i < fft; i++)
        {
            output[i] += input[i] * response[i];
        }
    }
    fourier_fft(output, fft, true);
}

static double convolve_hybrid_eval(size_t count, Gen **args, Eval *eval, void *context_)
{
    ConvolveHybridContext *context = context_;
    size_t offset = context->direct.cursor % context->block_size;
    double output = convolve_direct_eval(count, args, eval, &context->direct);
    if (context->completed > 1)
    {
        // Only the second half of the FFT result has a full block of input history.
        output += creal(context->output[context->block_size + offset]);
    }
    if (offset + 1 == context->block_size)
    {
        if (context->completed < context->slots)
        {
            convolve_hybrid_partition(context);
        }
        if (context->completed > 1)
        {
            convolve_hybrid_tail(context);
        }
    }
    return output;
}

/**
 * @brief Sum the first block directly and use the FFT for completed later blocks.
 * The response lasts length samples. Choose a power of two for block_size.
 * Each transform spans two blocks.
 */
Func *convolve_hybrid_create(size_t length, size_t block_size, Func *response, Func *input)
{
    if (!length || !fourier_is_power_of_two(block_size) || !response || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    size_t slots = 1 + (length - 1) / block_size;
    if (slots > SIZE_MAX / sizeof(complex double) / 2 / block_size)
    {
        return error_null(csErrorInvalidArgument);
    }
    ConvolveHybridContext initial = {
        .direct = {.remaining = length, .capacity = slots * block_size},
        .block_size = block_size,
        .slots = slots,
    };
    return func_create(convolve_hybrid_init, convolve_hybrid_eval, convolve_hybrid_free, NULL, sizeof(initial), &initial, FuncFlagNone, response, input);
}

static void convolve_hybrid_reset(void *context_, const void *initial)
{
    ConvolveHybridContext *context = context_;
    convolve_direct_reset(&context->direct, initial);
    context->completed = 0;
    context->head_taps = 0;
}

static double convolve_hybrid_tick_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    ConvolveHybridContext *context = context_;
    if (!context->direct.started)
    {
        size_t length = math_period_samples(gen_eval(args[0], eval));
        size_t block = context->block_size;
        size_t slots = length ? 1 + (length - 1) / block : 0;
        if (slots != context->slots)
        {
            convolve_hybrid_free(0, context);
            if (slots && slots <= SIZE_MAX / sizeof(complex double) / 2 / block)
            {
                context->slots = slots;
                context->direct.capacity = slots * block;
                if (convolve_hybrid_init(0, NULL, context))
                {
                    context->slots = 0;
                }
            }
        }
        context->direct.remaining = length;
        context->direct.started = true;
    }
    return context->slots ? convolve_hybrid_eval(2, args + 1, eval, context) : 0;
}

/** Sample tick once per reset. The partition size stays fixed in samples. */
Func *convolve_hybrid_tick_create(Func *tick, size_t block_size, Func *response, Func *input)
{
    if (!tick || !fourier_is_power_of_two(block_size) || block_size > SIZE_MAX / sizeof(complex double) / 2 || !response || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    ConvolveHybridContext initial = {.block_size = block_size};
    Func *func = func_create(NULL, convolve_hybrid_tick_eval, convolve_hybrid_free, NULL, sizeof(initial), &initial, FuncFlagNone, tick, response, input);
    return func_with_reset(func, convolve_hybrid_reset);
}

#endif // CSYNTH_CONVOLVE_HYBRID_H
