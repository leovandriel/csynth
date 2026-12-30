#include "../../src/util/trace.h"
#include "./test.h"
#include <stdint.h>

void test_trace(void)
{
    Trace trace = {0};
    TracePoint p;
    assert(!trace_read(&trace, &p));
    trace.read = trace.write = SIZE_MAX - 3;
    for (size_t i = 0; i < TRACE_CAPACITY; i++)
    {
        assert(trace_write(&trace, .25 * i, -(double)i));
    }
    assert(!trace_write(&trace, 2000, 1));
    assert(trace_read(&trace, &p) && p.time == 0 && p.value == 0);
    assert(trace_write(&trace, 2001, 2));
    for (size_t i = 1; i < TRACE_CAPACITY; i++)
    {
        assert(trace_read(&trace, &p) && p.time == .25 * i && p.value == -(double)i);
    }
    assert(trace_read(&trace, &p) && p.time == 2001 && p.value == 2);
    assert(!trace_read(&trace, &p));
}
