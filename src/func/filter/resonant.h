#ifndef CSYNTH_RESONANT_H
#define CSYNTH_RESONANT_H

#include "./biquad.h"

static double resonant_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    BiquadContext *context = context_;
    double tick = gen_eval(args[0], eval);
    double q = gen_eval(args[1], eval);
    double input = gen_eval(args[2], eval);
    // A one-sample strike can arrive between coefficient updates after a reset.
    if (eval == NULL || eval->compute_flag || context->cb0 == 0)
    {
        double omega = 2 * M_PI * tick;
        double alpha = sin(omega) / (2 * q);
        biquad_set_bandpass(context, omega, alpha, q * alpha);
    }
    return biquad_process(context, input);
}

/**
 * @brief A band-pass filter whose gain at the center frequency is Q.
 * Higher Q gives a narrower, taller peak and a longer ring after a strike.
 *
 * @param tick Center frequency in cycles per sample, between 0 and 0.5.
 * @param q_factor Positive quality factor. Use bandpass_create for unit peak gain.
 * @param input Signal to filter.
 */
Func *resonant_create(Func *tick, Func *q_factor, Func *input)
{
    return func_create(NULL, resonant_eval, NULL, NULL, sizeof(BiquadContext), NULL, FuncFlagNone, tick, q_factor, input);
}

#endif // CSYNTH_RESONANT_H
