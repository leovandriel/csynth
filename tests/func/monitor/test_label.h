#include "../../../src/func/gen/param.h"
#include "../../../src/func/monitor/label.h"
#include "../../util/test.h"

void test_label(void)
{
    Func *input = label("test", param(EvalParamVelocity));
    assert_not_null(input);
    assert_null(trace_buffer_list->instances);
    trace_buffer_registering = true;
    Gen *first = gen_create(input);
    assert_not_null(first);
    Gen *second = gen_create(input);
    trace_buffer_registering = false;
    assert_not_null(second);
    Trace *track = trace_buffer_list;
    assert_not_null(track);
    TraceInstance *a = track->instances;
    TraceInstance *b = a->next;
    assert_null(a->samples);
    assert_null(b->samples);
    assert_double_equal(gen_eval(first, NULL), 0);

    // A label without a reader passes through even out-of-range values.
    Eval eval = {.wall_tick = 1.0 / SAMPLE_RATE};
    eval.params[EvalParamVelocity] = 5;
    assert_double_equal(gen_eval(first, &eval), 5);
    assert_null(a->samples);

    // Evaluation order and resets do not change the instance order.
    assert_long_equal(trace_buffer_capture(a), csErrorNone);
    assert_long_equal(trace_buffer_capture(b), csErrorNone);
    trace_buffer_begin((MonitorBlock){.count = 2}, &eval);
    sampler_eval_next(&eval);
    eval.params[EvalParamVelocity] = -2;
    assert_double_equal(gen_eval(second, &eval), -2);
    gen_reset(first);
    eval.params[EvalParamVelocity] = .25;
    assert_double_equal(gen_eval(first, &eval), .25);
    sampler_eval_next(&eval);
    assert_double_equal(gen_eval(second, &eval), .25);
    trace_buffer_end();
    assert_long_equal(eval.gen_count, 8);
    assert_ptr_equal(track->instances, a);
    assert_ptr_equal(a->next, b);
    assert_double_equal(a->samples[0], .25);
    assert_double_equal(b->samples[0], -2);
    assert(isnan(a->samples[1]));
    assert_double_equal(b->samples[1], .25);
    gen_free(first);
    assert_ptr_equal(track->instances, b);
    gen_free(second);
    assert_null(trace_buffer_captures);
    assert_null(track->instances);
    func_free();
    assert_null(trace_buffer_list);
}
