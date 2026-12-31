#ifndef CSYNTH_MEM_H
#define CSYNTH_MEM_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/trace.h"

#ifdef ALLOC_TRACE
typedef struct
{
    Trace *allocated, *freed;
    double time;
} MemContext;

static double mem_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    MemContext *mem = context;
    if (eval)
    {
        if (mem->time >= 1)
        {
            AllocStat stat = alloc_stat();
            trace_write(mem->allocated, eval->wall_time, stat.alloc_size);
            trace_write(mem->freed, eval->wall_time, stat.free_size);
            mem->time = 0;
        }
        mem->time += eval->wall_tick;
    }
    return gen_eval(args[0], eval);
}
#endif

/** Report currently allocated bytes and total freed bytes once a second. */
Func *mem(Trace *allocated, Trace *freed, Func *input)
{
    if (!allocated || !freed || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
#ifdef ALLOC_TRACE
    MemContext initial = {.allocated = allocated, .freed = freed, .time = 1};
    return func_create(NULL, mem_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagSkipReset, input);
#else
    return input;
#endif
}

#endif // CSYNTH_MEM_H
