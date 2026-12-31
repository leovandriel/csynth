#ifndef CSYNTH_LERP_H
#define CSYNTH_LERP_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/math.h"

static double lerp_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, CS_UNUSED void *context)
{
    double left = gen_eval(args[0], eval);
    double right = gen_eval(args[1], eval);
    double amount = gen_eval(args[2], eval);
    return math_lerp(left, right, amount);
}

/** Read each input once per sample, including both endpoints at amounts 0 and 1. */
Func *lerp_create(Func *left, Func *right, Func *amount)
{
    return func_create(NULL, lerp_eval, NULL, NULL, 0, NULL, FuncFlagNone, left, right, amount);
}

#endif // CSYNTH_LERP_H
