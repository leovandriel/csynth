#ifndef CSYNTH_LABEL_H
#define CSYNTH_LABEL_H

#include "../../io/trace_buffer.h"

// Each named measurement owns one track, shared by its live instances.
// A NULL source denotes a diagnostic rather than an audio signal.
static LabelTrack *label_track(const char *name)
{
    LabelTrack *track = calloc_(1, sizeof(LabelTrack));
    if (track)
    {
        track->label = name;
        track->next = trace_buffer_list;
        trace_buffer_list = track;
    }
    return track;
}

// Append at generator construction, before any voices start playing.
// A reset restarts the input and keeps the same entry in this list.
static csError label_init(__U size_t count, __U Gen **args, void *context)
{
    TraceInstance *v = context;
    if (!trace_buffer_registering)
    {
        v->track = NULL;
        return csErrorNone;
    }
    atomic_init(&v->latest, NAN);
    TraceInstance **end = &v->track->instances;
    while (*end)
    {
        end = &(*end)->next;
    }
    *end = v;
    return csErrorNone;
}

static void label_free(__U size_t count, void *context)
{
    TraceInstance *v = context;
    if (!v->track)
    {
        return;
    }
    TraceInstance **link = &v->track->instances;
    while (*link != v)
    {
        link = &(*link)->next;
    }
    *link = v->next;
    trace_buffer_release(v);
}

static double label_eval(__U size_t count, Gen **args, Eval *eval, void *context)
{
    double value = gen_eval(args[0], eval);
    TraceInstance *v = context;
    if (eval && v->track)
    {
        trace_buffer_add(v, eval->wall_time, value);
    }
    return value;
}

static void label_cleanup(void *initial)
{
    // Functions are freed in reverse creation order.
    LabelTrack *track = ((TraceInstance *)initial)->track;
    trace_buffer_list = track->next;
    free_(track);
}

/** Name a signal without changing how it plays. Keep the string alive
 * through playback. Reusing the result makes distinct instances in sampler
 * construction order, by channel and then recursively by argument.
 * Capture follows playback time. For read-ahead functions such as
 * convolve_fft, label the output to avoid gaps in the input trace. */
Func *label(const char *name, Func *input)
{
    if (!name || !*name || !input)
    {
        return error_null(csErrorInvalidArgument);
    }
    TraceInstance initial = {.track = label_track(name)};
    if (!initial.track)
    {
        return error_null(csErrorMemoryAlloc);
    }
    Func *output = func_create(label_init, label_eval, label_free, label_cleanup, sizeof(initial), &initial, FuncFlagSkipReset, input);
    if (!output)
    {
        label_cleanup(&initial);
        return NULL;
    }
    initial.track->source = output;
    return output;
}

#endif // CSYNTH_LABEL_H
