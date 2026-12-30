#ifndef CSYNTH_MEM_H
#define CSYNTH_MEM_H

#include "./label.h"

#ifdef ALLOC_TRACE
typedef struct
{
    TraceInstance allocated, freed;
    double time;
} MemContext;

static csError mem_init(size_t count, Gen **args, void *context)
{
    MemContext *mem = context;
    label_init(count, args, &mem->allocated);
    return label_init(count, args, &mem->freed);
}

static void mem_free(size_t count, void *context)
{
    MemContext *mem = context;
    label_free(count, &mem->allocated);
    label_free(count, &mem->freed);
}

static void mem_cleanup(void *initial)
{
    MemContext *mem = initial;
    label_cleanup(&mem->freed);
    label_cleanup(&mem->allocated);
}

static double mem_eval(__U size_t count, Gen **args, Eval *eval, void *context)
{
    MemContext *mem = context;
    if (eval && mem->allocated.track)
    {
        if (mem->time >= 1)
        {
            AllocStat stat = alloc_stat();
            trace_buffer_add(&mem->allocated, eval->wall_time, stat.alloc_size);
            trace_buffer_add(&mem->freed, eval->wall_time, stat.free_size);
            mem->time = 0;
        }
        mem->time += eval->wall_tick;
    }
    return gen_eval(args[0], eval);
}
#endif

/** Report currently allocated bytes and total freed bytes once a second. */
Func *mem_create(Func *input)
{
#ifdef ALLOC_TRACE
    if (!input)
    {
        return error_null(csErrorInvalidArgument);
    }
    MemContext initial = {.allocated.track = label_track("alloc"), .time = 1};
    if (!initial.allocated.track)
    {
        return error_null(csErrorMemoryAlloc);
    }
    initial.freed.track = label_track("free");
    if (!initial.freed.track)
    {
        label_cleanup(&initial.allocated);
        return error_null(csErrorMemoryAlloc);
    }
    Func *output = func_create(mem_init, mem_eval, mem_free, mem_cleanup, sizeof(initial), &initial, FuncFlagSkipReset, input);
    if (!output)
    {
        mem_cleanup(&initial);
    }
    return output;
#else
    return input;
#endif
}

#endif // CSYNTH_MEM_H
