#ifndef CSYNTH_MAX_H
#define CSYNTH_MAX_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double max_eval(size_t count, Gen **args, Eval *eval, CS_UNUSED void *context)
{
    double max = count ? gen_eval(args[0], eval) : 0;
    for (size_t i = 1; i < count; i++)
    {
        double input = gen_eval(args[i], eval);
        if (isnan(input) || max < input)
        {
            max = input;
        }
    }
    return max;
}

/**
 * @brief Create a function that outputs the maximum value across all inputs.
 *
 * This function creates a generator that evaluates multiple input functions and
 * outputs the largest value among them for each sample. It compares the outputs
 * of all input functions and returns the maximum value found. This is useful
 * for implementing various audio effects and signal processing operations.
 *
 * Common applications include:
 * - Clamping a signal to a maximum value by comparing it with a constant
 * - Creating waveshaping/distortion effects by combining with other functions
 * - Implementing maximum-based envelope followers
 * - Building more complex signal processing chains
 *
 * The output range will be bounded by the maximum possible output of any input
 * function. For normalized audio signals in [-1, 1], the output will also stay
 * within that range.
 *
 * @param count Number of input functions to compare. An empty list yields zero. NaN propagates.
 * @param args Array of input functions to find maximum across. Must contain
 *            count elements. Each function will be evaluated once per sample.
 * @return Func* Maximum function that outputs the largest value across all
 *         inputs for each sample.
 */
Func *max_create(size_t count, Func **args)
{
    return func_create_args(NULL, max_eval, NULL, NULL, 0, NULL, FuncFlagNone, count, args, "arg");
}

#endif // CSYNTH_MAX_H
