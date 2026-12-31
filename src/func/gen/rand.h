#ifndef CSYNTH_RAND_H
#define CSYNTH_RAND_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/random.h"

static double rand_eval(CS_UNUSED size_t count, CS_UNUSED Gen **args, CS_UNUSED Eval *eval, void *context_)
{
    return random_uniform(context_ ? (Random *)context_ : &random_global);
}

typedef struct
{
    Random random;
    size_t sides;
} RandRollContext;

static double rand_roll_eval(CS_UNUSED size_t count, CS_UNUSED Gen **args, CS_UNUSED Eval *eval, void *context_)
{
    RandRollContext *context = context_;
    return (double)(random_unsigned_long(&context->random) % context->sides);
}

/** A repeatable stream of integer indices from zero through sides - 1. */
Func *rand_roll_create(size_t seed, size_t sides)
{
    if (!sides)
    {
        return error_null_message(csErrorInvalidArgument, "roll needs at least one side");
    }
    RandRollContext initial = {.random = random_create(seed), .sides = sides};
    return func_create(NULL, rand_roll_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagNone);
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
