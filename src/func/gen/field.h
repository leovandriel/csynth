#ifndef CSYNTH_FIELD_H
#define CSYNTH_FIELD_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double field_eval(__U size_t n, __U Gen **args, __U Eval *eval, void *ctx)
{
    const double *value = *(const double **)ctx;
    return *value;
}

/** Read a caller-owned number on each evaluation. Keep its address valid
 * for all readers and update it on the rendering thread between samples. */
Func *field(const double *x)
{
    if (!x)
    {
        return error_null(csErrorInvalidArgument);
    }
    return func_create(NULL, field_eval, NULL, NULL, sizeof(x), &x, FuncFlagNone);
}

#endif // CSYNTH_FIELD_H
