#ifndef CSYNTH_OCTAVES_H
#define CSYNTH_OCTAVES_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../gen/const.h"
#include "../op/add.h"
#include "../op/mul.h"
#include "../op/pow.h"
#include "../time/scale.h"

/**
 * @brief Stack copies of the input one octave apart.
 *
 * @param range Number of voices including the input. Negative stacks down.
 * @param gain Log gain of the last voice. The first voice has unit gain.
 * @param input Input function.
 * @return Func* Stacked voices.
 */
Func *octaves_create(int range, Func *gain, Func *input)
{
    size_t count = range < 0 ? -(size_t)range : (size_t)range;
    if (count == 1)
    {
        return input;
    }
    Func *voices = add_create(count, NULL);
    if (!voices)
    {
        return error_null_message(csErrorInit, "Unable to stack %zu octaves", count);
    }
    double sign = range < 0 ? -1.0 : 1.0;
    for (size_t i = 0; i < count; i++)
    {
        double gain_factor = (double)i / (double)(count - 1);
        double pitch_factor = exp2((double)i * sign);
        Func *gain_ = pow_create(const_(M_E), mul_create(ARGS_FUNC(const_(gain_factor), gain)));
        Func *input_ = scale_create(EvalParamPitchTick, const_(pitch_factor), input);
        voices->args[i] = mul_create(ARGS_FUNC(gain_, input_));
    }
    return voices;
}

#endif // CSYNTH_OCTAVES_H
