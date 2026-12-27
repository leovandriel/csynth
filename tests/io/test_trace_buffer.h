#include "../../src/io/trace_buffer.h"
#include "../util/test.h"

void test_trace_buffer(void)
{
    double samples[MONITOR_CAPACITY] = {0};
    TraceInstance v = {.samples = samples};
    samples[2] = 7;
    trace_buffer_captures = &v;
    Eval eval = {.wall_time = 12, .wall_tick = 1.0 / 48000};
    MonitorBlock block = {.start = MONITOR_CAPACITY - 1, .count = 3};
    trace_buffer_begin(block, &eval);
    // A rest leaves a gap. The last slot wraps and retains non-audio units.
    trace_buffer_add(&v, 12 + eval.wall_tick, -.5);
    trace_buffer_add(&v, 12 + 3 * eval.wall_tick, 440);
    trace_buffer_add(&v, 12 + 4 * eval.wall_tick, 12);
    assert_double_equal(samples[MONITOR_CAPACITY - 1], -.5);
    assert(isnan(samples[0]));
    assert_double_equal(samples[1], 440);
    assert_double_equal(samples[2], 7);
    trace_buffer_begin(block, &eval);
    assert(isnan(samples[1]));
    trace_buffer_end();
    trace_buffer_add(&v, 12 + eval.wall_tick, .5);
    assert(isnan(samples[MONITOR_CAPACITY - 1]));
    trace_buffer_captures = NULL;
}
