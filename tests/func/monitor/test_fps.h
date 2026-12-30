#include "../../../src/func/gen/const.h"
#include "../../../src/func/monitor/fps.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

void test_fps(void)
{
    Trace cost = {0};
    TracePoint p;
    Sampler *s = sampler_create(100, ARGS_FUNC(fps(&cost, const_create(.25))));
    sampler_next(s);
    assert(!trace_read(&cost, &p));
    sampler_next(s);
    assert(trace_read(&cost, &p));
    assert_double_equal(p.value, 1);
    assert_double_equal(p.time, .02);
    assert_double_equal(s->channels[0]->value, .25);
    gen_reset(s->channels[0]->gen);
    sampler_next(s);
    sampler_next(s);
    assert(!trace_read(&cost, &p));
    sampler_free(s);
    func_free();
}
