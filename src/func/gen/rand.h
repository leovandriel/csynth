#ifndef CSYNTH_RAND_H
#define CSYNTH_RAND_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/random.h"

static double rand_eval(__U size_t count, __U Gen **args, __U Eval *eval, void *context_)
{
    return random_uniform(context_ ? (Random *)context_ : &random_global);
}

/** A private, repeatable stream of values in [0, 1]. */
Func *rand_seed_create(size_t seed)
{
    Random initial = random_create(seed);
    return func_create(NULL, rand_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagNone);
}

/**
 * @brief Create a function that outputs uniformly distributed pseudo random
 * values on interval [0, 1].
 *
 * This implementation uses a global random number generator to produce values
 * with uniform distribution. Each call to the function returns a new random
 * value independent of previous values.
 *
 * @return Func* Random noise function that outputs values in the range [0, 1].
 */
Func *rand_create(void)
{
    return func_create(NULL, rand_eval, NULL, NULL, 0, NULL, FuncFlagNone);
}

#endif // CSYNTH_RAND_H
