#ifndef CSYNTH_HARMONICS_H
#define CSYNTH_HARMONICS_H

#include <math.h>
#include <stdint.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/math.h"

/** Signed amplitude of sine harmonic n, starting with the fundamental at 1. */
typedef double (*harmonics_weight)(size_t n);

typedef struct
{
    double phase;
    double *weights;
    size_t last;
    bool odd_only;
} HarmonicsContext;

static double harmonics_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    HarmonicsContext *context = context_;
    double tick = gen_eval(args[0], eval);
    double phase = context->phase;
    context->phase += tick;
    context->phase -= floor(context->phase);

    double frequency = fabs(tick);
    if (frequency == 0 || frequency >= .5 || !context->last)
    {
        return 0;
    }

    // All partials follow one phase, including those returning below Nyquist.
    // sin(x + d) = 2 cos(d) sin(x) - sin(x - d). For odd harmonics only,
    // advance by two, starting with sin(-angle) instead of sin(0).
    size_t step = context->odd_only ? 2 : 1;
    double coefficient = 2 * math_cos_turns((double)step * phase);
    double current = math_sin_turns(phase);
    double previous = context->odd_only ? -current : 0;
    double sum = 0;
    for (size_t n = 1; n <= context->last && (double)n * frequency < .5; n += step)
    {
        sum += context->weights[n - 1] * current;
        double next = coefficient * current - previous;
        previous = current;
        current = next;
    }
    return sum;
}

static void harmonics_cleanup(void *initial_)
{
    HarmonicsContext *initial = initial_;
    free_(initial->weights);
}

/**
 * Sum harmonically related sines strictly below Nyquist. Tick is signed
 * cycles per sample. DC and out-of-band fundamentals are silent.
 * At construction, call weight(n) once for each n from 1 to max_harmonic.
 * Voices share the weights but advance their own phase. During a glide,
 * harmonics enter or leave the sum as they cross Nyquist.
 */
Func *harmonics_create(Func *tick, size_t max_harmonic, harmonics_weight weight)
{
    if (!tick || !weight || max_harmonic > SIZE_MAX / sizeof(double))
    {
        return error_null(csErrorInvalidArgument);
    }
    HarmonicsContext initial = {.odd_only = true};
    if (max_harmonic)
    {
        initial.weights = malloc_(max_harmonic * sizeof(double));
        if (!initial.weights)
        {
            return error_null(csErrorMemoryAlloc);
        }
    }
    for (size_t n = 1; n <= max_harmonic; n++)
    {
        double level = weight(n);
        initial.weights[n - 1] = level;
        if (level != 0)
        {
            initial.last = n;
            initial.odd_only = initial.odd_only && n % 2 != 0;
        }
    }
    Func *output = func_create(NULL, harmonics_eval, NULL, harmonics_cleanup, sizeof(initial), &initial, FuncFlagNone, tick);
    if (!output)
    {
        free_(initial.weights);
    }
    return output;
}

#endif // CSYNTH_HARMONICS_H
