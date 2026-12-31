#ifndef CSYNTH_RESONATE_H
#define CSYNTH_RESONATE_H

#include "./biquad.h"

static double resonate_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    BiquadContext *context = context_;
    double pitch_tick = gen_eval(args[0], eval);
    double decay_tick = gen_eval(args[1], eval);
    double input = gen_eval(args[2], eval);
    if (eval == NULL || eval->compute_flag || context->cb0 == 0)
    {
        double omega = 2 * M_PI * pitch_tick;
        // Set (1 - alpha) / (1 + alpha) to exp(-2 * decay_tick).
        double alpha = tanh(decay_tick);
        biquad_set_bandpass(context, omega, alpha, .5 * sin(omega));
    }
    return biquad_process(context, input);
}

/**
 * @brief Let an input excite a resonance with independent pitch and decay.
 * @param pitch_tick Center frequency in cycles per sample, between 0 and 0.5.
 * @param decay_tick Fraction of the decay time per sample. The ringing
 * amplitude falls to 1/e after one decay time.
 * @param input Signal that excites the filter.
 */
Func *resonate_create(Func *pitch_tick, Func *decay_tick, Func *input)
{
    return func_create(NULL, resonate_eval, NULL, NULL, sizeof(BiquadContext), NULL, FuncFlagNone, pitch_tick, decay_tick, input);
}

#endif // CSYNTH_RESONATE_H
