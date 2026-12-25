#ifndef CSYNTH_PATTERN_H
#define CSYNTH_PATTERN_H

#include <stdlib.h>

#include "../../core/func.h"
#include "../../util/random.h"
#include "../filter/sample.h"
#include "../gen/const.h"
#include "../gen/gauss.h"
#include "../op/add.h"
#include "../op/mul.h"
#include "./seq.h"

/**
 * @brief A trigger pattern defined in a string.
 *
 * @param seed Seed for the individual trigger offsets.
 * @param string String of '.' and ' ' characters.
 * @param tick Periods per sample.
 * @param timing Timing variance of each trigger.
 * @param input Input function to be triggered.
 * @return Func* Pattern function.
 */
Func *pattern_seed_create(size_t seed, const char *string, Func *tick, Func *timing, Func *input)
{
    size_t length = strlen(string);
    Func **array = (Func **)malloc_((length * 2 + 1) * sizeof(Func *));
    if (array == NULL)
    {
        return error_null(csErrorMemoryAlloc);
    }
    // Derive a repeatable stream for each trigger, independent of evaluation order.
    Random seeds = random_create(seed);
    size_t index = 0;
    array[index++] = tick;
    for (size_t i = 0; i < length; i++)
    {
        if (string[i] == '.')
        {
            Func *offset = sample_create(gauss_seed_create(random_unsigned_long(&seeds)));
            array[index++] = add_create(ARGS_FUNC(const_create(i), mul_create(ARGS_FUNC(offset, timing))));
            array[index++] = input;
        }
    }
    Func *output = seq_abs_create(index, array);
    free_(array);
    return output;
}

Func *pattern_create(const char *string, Func *tick, Func *timing, Func *input)
{
    return pattern_seed_create(0, string, tick, timing, input);
}

#endif // CSYNTH_PATTERN_H
