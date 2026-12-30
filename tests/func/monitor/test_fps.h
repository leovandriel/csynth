#include "../../../src/func/gen/const.h"
#include "../../../src/func/monitor/fps.h"
#include "../../util/test.h"

void test_fps(void)
{
    Func *input = fps_create("evals", const_create(.25));
    Sampler *offline = sampler_create(100, ARGS_FUNC(input));
    sampler_next(offline);
    assert_null(trace_buffer_list->instances);
    assert_double_equal(offline->channels[0]->value, .25);
    sampler_free(offline);

    Sampler *live = trace_buffer_sampler(100, ARGS_FUNC(input));
    TraceInstance *v = trace_buffer_list->instances;
    assert_string_equal(v->track->label, "evals");
    sampler_next(live);
    assert(isnan(atomic_load(&v->latest)));
    sampler_next(live);
    assert_double_equal(atomic_load(&v->latest), 1);
    assert_double_equal(live->channels[0]->value, .25);
    gen_reset(live->channels[0]->gen);
    assert_ptr_equal(trace_buffer_list->instances, v);
    sampler_free(live);
    assert_null(trace_buffer_list->instances);
    func_free();
    assert_null(trace_buffer_list);
}
