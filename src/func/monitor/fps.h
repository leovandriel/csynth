#ifndef CSYNTH_FPS_H
#define CSYNTH_FPS_H

#include "./label.h"

typedef struct
{
    TraceInstance trace;
    double time;
    size_t gen_count, sample_count;
} FpsContext;

static double fps_eval(__U size_t count, Gen **args, Eval *eval, void *context_)
{
    FpsContext *context = (FpsContext *)context_;
    if (!eval || !context->trace.track)
    {
        return gen_eval(args[0], eval);
    }
    size_t gen_count = eval->gen_count;
    double input = gen_eval(args[0], eval);
    size_t diff = eval->gen_count - gen_count;
    if (context->time >= 1.0)
    {
        double fps = (double)context->gen_count / (double)context->sample_count;
        trace_buffer_add(&context->trace, eval->wall_time, fps);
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
 * @brief Display the average number of generator evaluations per input sample.
 *
 * share(fps("bass", bass)) counts the work to generate the bass.
 * fps("bass", share(bass)) counts only the read of its current sample.
 * Use play_perf for the whole composition.
 */
Func *fps_create(const char *name, Func *input)
{
    if (!name || !*name || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    FpsContext initial = {.trace.track = label_track(name), .time = .99};
    if (!initial.trace.track)
    {
        return error_null(csErrorMemoryAlloc);
    }
    Func *output = func_create(label_init, fps_eval, label_free, label_cleanup, sizeof(initial), &initial, FuncFlagSkipReset, input);
    if (!output)
    {
        label_cleanup(&initial.trace);
    }
    return output;
}

#endif // CSYNTH_FPS_H
