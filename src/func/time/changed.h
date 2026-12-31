#ifndef CSYNTH_CHANGED_H
#define CSYNTH_CHANGED_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double changed_eval(CS_UNUSED size_t n, Gen **args, Eval *eval, void *ctx)
{
    double *last = ctx;
    double x = gen_eval(args[0], eval);
    bool change = x != *last;
    *last = x;
    return change;
}

/** Return one when the input differs from its previous evaluation, otherwise
 * zero. The previous value starts at zero, including after a reset. */
Func *changed(Func *x)
{
    return func_create(NULL, changed_eval, NULL, NULL, sizeof(double), NULL, FuncFlagNone, x);
}

#endif // CSYNTH_CHANGED_H
