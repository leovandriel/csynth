#ifndef CSYNTH_PARTIALS_H
#define CSYNTH_PARTIALS_H

#include <string.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/math.h"
#include "./const.h"

/** A cosine at a multiple of the fundamental. The ratio may be fractional.
 * Decay is the exponential rate per second (zero sustains indefinitely). */
typedef struct
{
    double ratio, gain, decay;
} Partial;

/** Fill every partial from the current control values, in argument order. */
typedef void (*partial_shape)(size_t count, Partial *parts, size_t control_count, const double *values);

/** One damped partial at its current phase in radians. Both inputs may
 * change on every sample, including during a bend or a change of sustain. */
static inline double partials_component(Partial part, double phase, double age)
{
    return part.gain * math_exp(-age * part.decay) * math_cos_turns(phase * (1 / (2 * PI)));
}

static double partials_sample(size_t count, const Partial *parts, double phase, double age)
{
    double output = 0;
    for (size_t i = 0; i < count; i++)
    {
        Partial p = parts[i];
        output += partials_component(p, p.ratio * phase, age);
    }
    return output;
}

typedef struct
{
    size_t count;
    partial_shape shape;
    double *values;
    bool ready;
    Partial parts[];
} PartialsContext;

static csError partials_init(size_t count, CS_UNUSED Gen **args, void *context)
{
    PartialsContext *bank = context;
    bank->values = calloc_(count - 2, sizeof(double));
    return bank->values ? csErrorNone : csErrorMemoryAlloc;
}

static void partials_free(CS_UNUSED size_t count, void *context)
{
    PartialsContext *bank = context;
    free_(bank->values);
}

static double partials_eval(size_t count, Gen **args, Eval *eval, void *context)
{
    PartialsContext *bank = context;
    double phase = gen_eval(args[0], eval);
    double age = gen_eval(args[1], eval);
    if (bank->shape)
    {
        bool changed = !bank->ready;
        for (size_t i = 0; i < count - 2; i++)
        {
            double value = gen_eval(args[i + 2], eval);
            changed |= value != bank->values[i];
            bank->values[i] = value;
        }
        if (changed)
        {
            bank->shape(bank->count, bank->parts, count - 2, bank->values);
            bank->ready = true;
        }
    }
    return partials_sample(bank->count, bank->parts, phase, age);
}

static Func *partials_build(size_t count, const Partial *parts, partial_shape shape, size_t input_count, Func **inputs)
{
    if (!count)
    {
        return const_create(0);
    }
    if ((!shape && !parts) || input_count < 2 || !inputs || count > (SIZE_MAX - sizeof(PartialsContext)) / sizeof(Partial))
    {
        return error_null(csErrorInvalidArgument);
    }
    size_t size = sizeof(PartialsContext) + count * sizeof(Partial);
    PartialsContext *initial = calloc_(1, size);
    if (!initial)
    {
        return error_null(csErrorMemoryAlloc);
    }
    initial->count = count;
    initial->shape = shape;
    if (parts)
    {
        memcpy(initial->parts, parts, count * sizeof(Partial));
    }
    bool controls = input_count > 2;
    Func *bank = func_create_args(controls ? partials_init : NULL, partials_eval, controls ? partials_free : NULL, NULL,
                                  size, initial, FuncFlagNone, input_count, inputs, "phase, age, control");
    free_(initial);
    return bank;
}

/** Phase in radians and age in seconds. The partials are copied at creation. */
Func *partials_create(Func *phase, Func *age, size_t count, const Partial *parts)
{
    return partials_build(count, parts, NULL, ARGS_FUNC(phase, age));
}

/** Inputs are phase, age and any number of controls, all read at audio rate.
 * The shape runs on the first sample after a reset and whenever a control
 * changes. A continuously moving control can call it on every sample. */
Func *partials_at_create(size_t count, partial_shape shape, size_t input_count, Func **inputs)
{
    return partials_build(count, NULL, shape, input_count, inputs);
}

#endif // CSYNTH_PARTIALS_H
