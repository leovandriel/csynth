#ifndef CSYNTH_OBSERVE_H
#define CSYNTH_OBSERVE_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/trace.h"

typedef struct
{
    Trace *trace;
    size_t skip;
} ObserveContext;

static double observe_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    ObserveContext *state = context;
    double value = gen_eval(args[0], eval);
    if (state->skip)
    {
        state->skip--;
    }
    else if (eval)
    {
        trace_write(state->trace, eval->wall_time, value);
    }
    return value;
}

/** Advance the input normally but omit its first skip evaluations. */
Func *observe_after(Trace *trace, size_t skip, Func *input)
{
    if (!trace || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    ObserveContext initial = {.trace = trace, .skip = skip};
    return func_create(NULL, observe_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagNone, input);
}

/** Pass the input through and write its values on the sampler clock.
 * Every use writes to the same destination. Give independent voices
 * separate traces. Put observe outside read-ahead effects. */
Func *observe(Trace *trace, Func *input) { return observe_after(trace, 0, input); }

#endif // CSYNTH_OBSERVE_H
