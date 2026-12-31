#ifndef CSYNTH_ABS_H
#define CSYNTH_ABS_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"

static double abs_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, CS_UNUSED void *context)
{
    return fabs(gen_eval(args[0], eval));
}

/** Full-wave rectification. Read the input once per sample. */
Func *abs_create(Func *input)
{
    return func_create(NULL, abs_eval, NULL, NULL, 0, NULL, FuncFlagNone, input);
}

#endif // CSYNTH_ABS_H
