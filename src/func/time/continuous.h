#ifndef CSYNTH_CONTINUOUS_H
#define CSYNTH_CONTINUOUS_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double continuous_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, CS_UNUSED void *context)
{
    return gen_eval(args[0], eval);
}

/**
 * @brief Wrap a function to prevent it from being reset.
 *
 * The input keeps its state across resets and advances only when evaluated.
 * In seq_loop_(.5, continuous(phrase), ZERO), the phrase pauses during the
 * rest and resumes where it left off. See demo/sketches/rests.c.
 *
 * @param input Input function to wrap.
 * @return Func* Continuous function.
 */
Func *continuous_create(Func *input)
{
    return func_create(NULL, continuous_eval, NULL, NULL, 0, NULL, FuncFlagStopReset, input);
}

#endif // CSYNTH_CONTINUOUS_H
