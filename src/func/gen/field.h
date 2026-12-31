#ifndef CSYNTH_FIELD_H
#define CSYNTH_FIELD_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double field_eval(CS_UNUSED size_t n, CS_UNUSED Gen **args, CS_UNUSED Eval *eval, void *ctx)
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
