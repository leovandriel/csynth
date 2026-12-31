#ifndef CSYNTH_FPS_H
#define CSYNTH_FPS_H

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/trace.h"

typedef struct
{
    Trace *trace;
    double time;
    size_t gen_count, sample_count;
} FpsContext;

static double fps_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context_)
{
    FpsContext *context = (FpsContext *)context_;
    if (!eval)
    {
        return gen_eval(args[0], eval);
    }
    size_t gen_count = eval->gen_count;
    double input = gen_eval(args[0], eval);
    size_t diff = eval->gen_count - gen_count;
    if (context->time >= 1.0)
    {
        double fps = (double)context->gen_count / (double)context->sample_count;
        trace_write(context->trace, eval->wall_time, fps);
        context->time = 0.0;
        context->gen_count = 0;
        context->sample_count = 0;
    }
    context->time += eval->wall_tick;
    context->gen_count += diff;
    context->sample_count++;
    return input;
}

/**
 * @brief Trace the average number of generator evaluations per input sample.
 *
 * share(fps(&cost, bass)) counts the work to generate the bass.
 * fps(&cost, share(bass)) counts only the read of its current sample.
 * Use play_perf for the whole composition.
 */
Func *fps(Trace *trace, Func *input)
{
    if (!trace || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    FpsContext initial = {.trace = trace, .time = .99};
    return func_create(NULL, fps_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagSkipReset, input);
}

#endif // CSYNTH_FPS_H
