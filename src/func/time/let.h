#ifndef CSYNTH_LET_H
#define CSYNTH_LET_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double *let_scope(const Scope *scope, Func *name)
{
    Gen *gen = scope->owner;
    double *values = gen->context;
    for (size_t i = 0; i < scope->child; i++)
    {
        if (gen->func->args[i] == name)
        {
            return &values[i];
        }
    }
    return NULL;
}

static double let_eval(size_t count, Gen **args, Eval *eval, void *context)
{
    double *values = context;
    for (size_t i = 0; i < count - 1; i++)
    {
        values[i] = gen_eval(args[i], eval);
    }
    return gen_eval(args[count - 1], eval);
}

/**
 * Evaluate each input once per call. Later arguments read the current
 * value wherever they use the same Func pointer. Return the last argument.
 * Each instance has its own inputs and follows its caller's clock and resets.
 * A share source or a read-ahead function starts a separate scope.
 */
Func *let_create(size_t count, Func **inputs)
{
    if (count < 2 || count > SIZE_MAX / sizeof(double))
    {
        return error_null(csErrorInvalidArgument);
    }
    Func *func = func_create_args(NULL, let_eval, NULL, NULL, (count - 1) * sizeof(double), NULL, FuncFlagNone, count, inputs, "arg");
    return func_with_scope(func, let_scope);
}

#endif // CSYNTH_LET_H
