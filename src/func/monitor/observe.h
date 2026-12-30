#ifndef CSYNTH_OBSERVE_H
#define CSYNTH_OBSERVE_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/trace.h"

static double observe_eval(__U size_t count, Gen **args, Eval *eval, void *context)
{
    Trace *trace = *(Trace **)context;
    double value = gen_eval(args[0], eval);
    if (eval)
    {
        trace_write(trace, eval->wall_time, value);
    }
    return value;
}

/** Pass the input through and write its values on the sampler clock.
 * Every use writes to the same destination. Give independent voices
 * separate traces. Put observe outside read-ahead effects. */
Func *observe(Trace *trace, Func *input)
{
    if (!trace || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    return func_create(NULL, observe_eval, NULL, NULL, sizeof(trace), &trace, FuncFlagNone, input);
}

#endif // CSYNTH_OBSERVE_H
