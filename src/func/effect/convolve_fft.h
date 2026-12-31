#ifndef CSYNTH_CONVOLVE_FFT_H
#define CSYNTH_CONVOLVE_FFT_H

#include "../../io/sampler.h"
#include "../../util/fourier.h"

typedef struct
{
    size_t length;
    size_t block_size;
    size_t cursor;
    bool started;
    bool ready;
    complex double *response;
    complex double *samples;
    double *tail;
} ConvolveFftContext;

static void convolve_fft_free(CS_UNUSED size_t count, void *context_)
{
    ConvolveFftContext *context = context_;
    free_(context->response);
    free_(context->samples);
    free_(context->tail);
    *context = (ConvolveFftContext){0};
}

static csError convolve_fft_init(CS_UNUSED size_t count, CS_UNUSED Gen **args, void *context_)
{
    ConvolveFftContext *context = context_;
    size_t bytes = 2 * context->block_size * sizeof(complex double);
    context->response = malloc_(bytes);
    context->samples = malloc_(bytes);
    context->tail = malloc_(context->block_size * sizeof(double));
    if (!context->response || !context->samples || !context->tail)
    {
        convolve_fft_free(0, context);
        return error_type(csErrorMemoryAlloc);
    }
    return csErrorNone;
}

static void convolve_fft_block(ConvolveFftContext *context, Gen **args, Eval *eval)
{
    size_t block = context->block_size;
    complex double *samples = context->samples;
    complex double *response = context->response;

    // Read ahead on a private clock. Capture the response only on the first block.
    Eval future = eval ? *eval : (Eval){0};
    Eval *clock = eval ? &future : NULL;
    for (size_t i = 0; i < block; i++)
    {
        if (!context->ready && i < context->length)
        {
            response[i] = gen_eval(args[0], clock);
        }
        samples[i] = gen_eval(args[1], clock);
        sampler_eval_next(&future);
    }
    if (eval)
    {
        eval->gen_count = future.gen_count;
    }

    // Pad both signals so the decay fits after the input without wrapping.
    if (!context->ready)
    {
        memset(response + context->length, 0, (2 * block - context->length) * sizeof(*response));
        fourier_fft(response, 2 * block, false);
        memset(context->tail, 0, block * sizeof(double));
        context->ready = true;
    }
    memset(samples + block, 0, block * sizeof(*samples));
    fourier_fft(samples, 2 * block, false);
    for (size_t i = 0; i < 2 * block; i++)
    {
        samples[i] *= response[i];
    }
    fourier_fft(samples, 2 * block, true);

    // Overlap-add. Mix in the previous tail and save this one for the next block.
    for (size_t i = 0; i < block; i++)
    {
        samples[i] += context->tail[i];
        context->tail[i] = creal(samples[block + i]);
    }
}

static double convolve_fft_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    ConvolveFftContext *context = context_;
    if (context->cursor == 0)
    {
        convolve_fft_block(context, args, eval);
    }
    double sample = creal(context->samples[context->cursor]);
    context->cursor = (context->cursor + 1) % context->block_size;
    return sample;
}

/**
 * @brief Offline convolution. Choose a power-of-two block_size >= length.
 *
 * Each block reads block_size input samples before returning its first output.
 * An outer control cannot change samples already computed. Put modulation
 * inside the input and record the output to avoid recording past the end.
 * Use convolve for live or shared inputs. You can share the FFT output.
 */
Func *convolve_fft_create(size_t length, size_t block_size, Func *response, Func *input)
{
    if (!length || !response || !input || block_size < length || !fourier_is_power_of_two(block_size) || block_size > SIZE_MAX / sizeof(complex double) / 2)
    {
        return error_null(csErrorInvalidArgument);
    }
    ConvolveFftContext initial = {.length = length, .block_size = block_size};
    return func_create(convolve_fft_init, convolve_fft_eval, convolve_fft_free, NULL, sizeof(initial), &initial, FuncFlagIsolated, response, input);
}

static void convolve_fft_reset(void *context_, CS_UNUSED const void *initial)
{
    ConvolveFftContext *context = context_;
    context->started = false;
    context->ready = false;
    context->cursor = 0;
}

static double convolve_fft_tick_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    ConvolveFftContext *context = context_;
    if (!context->started)
    {
        size_t length = math_period_samples(gen_eval(args[0], eval));
        size_t block = length ? fourier_next_power_of_two(length) : 0;
        if (block != context->block_size)
        {
            convolve_fft_free(0, context);
            if (block && block <= SIZE_MAX / sizeof(complex double) / 2)
            {
                context->block_size = block;
                convolve_fft_init(0, NULL, context);
            }
        }
        context->length = length;
        context->started = true;
    }
    return context->block_size ? convolve_fft_eval(2, args + 1, eval, context) : 0;
}

/** Offline only. The first tick determines capture length and FFT lookahead.
 * The read-ahead restriction covers all arguments, including the tick,
 * even though only the response and input are evaluated ahead of time. */
Func *convolve_fft_tick_create(Func *tick, Func *response, Func *input)
{
    if (!tick || !response || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    Func *func = func_create(NULL, convolve_fft_tick_eval, convolve_fft_free, NULL, sizeof(ConvolveFftContext), NULL, FuncFlagIsolated, tick, response, input);
    return func_with_reset(func, convolve_fft_reset);
}

#endif // CSYNTH_CONVOLVE_FFT_H
