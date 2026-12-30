#ifndef CSYNTH_TRACE_H
#define CSYNTH_TRACE_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>

// One writer and one reader. Zero-initialize and keep alive for both.
// Use seconds on a common clock. A power of two keeps indexing valid
// when the unsigned counters wrap.
#define TRACE_CAPACITY 4096

typedef struct
{
    double time, value;
} TracePoint;

typedef struct
{
    // Publish a point only after writing it. Reuse its slot only
    // after the reader has copied it. Each counter has one writer.
    atomic_size_t read, write;
    TracePoint points[TRACE_CAPACITY];
} Trace;

// Drop the new point if full. Never wait for a slow or absent reader.
static inline bool trace_write(Trace *trace, double time, double value)
{
    size_t write = trace->write;
    if (write - trace->read == TRACE_CAPACITY)
    {
        return false;
    }
    trace->points[write % TRACE_CAPACITY] = (TracePoint){time, value};
    trace->write = write + 1;
    return true;
}

static inline bool trace_read(Trace *trace, TracePoint *point)
{
    size_t read = trace->read;
    if (read == trace->write)
    {
        return false;
    }
    *point = trace->points[read % TRACE_CAPACITY];
    trace->read = read + 1;
    return true;
}

#endif // CSYNTH_TRACE_H
