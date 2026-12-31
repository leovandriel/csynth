#ifndef CSYNTH_SQ_H
#define CSYNTH_SQ_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double sq_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, CS_UNUSED void *context)
{
    double x = gen_eval(args[0], eval);
    return x * x;
}

/** Square the current sample. Read the input once at audio rate. */
Func *sq_create(Func *input)
{
    return func_create(NULL, sq_eval, NULL, NULL, 0, NULL, FuncFlagNone, input);
}

#endif // CSYNTH_SQ_H
