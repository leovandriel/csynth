#ifndef CSYNTH_TRACE_BUFFER_H
#define CSYNTH_TRACE_BUFFER_H

#include "./monitor.h"

// Each label has one instance per live generator. Only observed instances
// have a sample buffer. NAN marks a frame that never evaluated this branch.
typedef struct TraceInstance
{
    struct LabelTrack *track;
    struct TraceInstance *next, *captured;
    _Atomic double latest; // Scalar readers need no sample history.
    double *samples;
} TraceInstance;

typedef struct LabelTrack
{
    const char *label;
    Func *source;
    TraceInstance *instances;
    struct LabelTrack *next;
} LabelTrack;

static LabelTrack *trace_buffer_list;

// Only the one live player registers generators. An offline render of the
// same Func must never occupy a slot or write into a playback capture.
static _Thread_local bool trace_buffer_registering;

static inline Sampler *trace_buffer_sampler(size_t rate, size_t count, Func **channels)
{
    trace_buffer_registering = true;
    Sampler *sampler = sampler_create(rate, count, channels);
    trace_buffer_registering = false;
    return sampler;
}

// Published with monitor_start. Never unlink on window close: the audio
// callback may still own the current block. Generator teardown runs after
// the player has stopped.
static TraceInstance *trace_buffer_captures;

static inline csError trace_buffer_capture(TraceInstance *v)
{
    if (!v->samples)
    {
        v->samples = malloc_(MONITOR_CAPACITY * sizeof(double));
        if (!v->samples)
        {
            return error_type(csErrorMemoryAlloc);
        }
        v->captured = trace_buffer_captures;
        trace_buffer_captures = v;
    }
    return csErrorNone;
}

static inline void trace_buffer_release(TraceInstance *v)
{
    if (v->samples)
    {
        TraceInstance **link = &trace_buffer_captures;
        while (*link != v)
        {
            link = &(*link)->captured;
        }
        *link = v->captured;
        free_(v->samples);
        v->samples = NULL;
        v->captured = NULL;
    }
}

// Only the player thread uses this cursor. The monitor publishes all
// selected signals together with their corresponding stereo frames.
static struct
{
    MonitorBlock block;
    double start, rate;
} trace_buffer_cursor;

static inline void trace_buffer_begin(MonitorBlock block, const Eval *eval)
{
    trace_buffer_cursor.block = block;
    if (!block.count || !trace_buffer_captures)
    {
        return;
    }
    trace_buffer_cursor.start = eval->wall_time;
    trace_buffer_cursor.rate = 1 / eval->wall_tick;
    for (TraceInstance *v = trace_buffer_captures; v; v = v->captured)
    {
        for (size_t i = 0; i < block.count; i++)
        {
            v->samples[(block.start + i) % MONITOR_CAPACITY] = NAN;
        }
    }
}

static inline void trace_buffer_end(void)
{
    trace_buffer_cursor.block.count = 0;
}

static inline void trace_buffer_add(TraceInstance *v, double time, double value)
{
    if (!isfinite(value))
    {
        return;
    }
    atomic_store_explicit(&v->latest, value, memory_order_relaxed);
    MonitorBlock block = trace_buffer_cursor.block;
    if (!block.count || !v->samples)
    {
        return;
    }
    // The sampler advances wall time before evaluating the first frame.
    double frame = (time - trace_buffer_cursor.start) * trace_buffer_cursor.rate - .5;
    if (frame >= 0 && frame < (double)block.count)
    {
        v->samples[(block.start + (size_t)frame) % MONITOR_CAPACITY] = value;
    }
}

#endif // CSYNTH_TRACE_BUFFER_H
