#ifndef CSYNTH_RESTART_H
#define CSYNTH_RESTART_H

#include "../../core/func.h"
#include "../../core/gen.h"

static double restart_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    bool *started = context;
    if (gen_eval(args[0], eval) > 0)
    {
        gen_reset(args[1]);
        *started = true;
    }
    return *started ? gen_eval(args[1], eval) : 0;
}

/** Wait in silence for a positive sample. Each positive sample restarts
 * the input immediately. Between hits the input continues playing. */
Func *restart(Func *hits, Func *input)
{
    return func_create(NULL, restart_eval, NULL, NULL, sizeof(bool), NULL, FuncFlagNone, hits, input);
}

#endif // CSYNTH_RESTART_H
