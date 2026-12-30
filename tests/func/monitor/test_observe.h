#include "../../../src/func/comp/comps.h"
#include "../../../src/func/gen/field.h"
#include "../../../src/func/monitor/observe.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

void test_observe(void)
{
    Trace trace = {0};
    TracePoint point;
    double rest = 0;
    Func *counter = observe(&trace, sum(_(.25)));
    Func *song = pick(field(&rest), counter, _(0));
    Sampler *s = sampler_create(8, ARGS_FUNC(song));
    sample_t out[4];
    sampler_sample(s, 2, out);
    rest = 1;
    sampler_sample(s, 1, out + 2);
    rest = 0;
    sampler_sample(s, 1, out + 3);
    assert(out[0] == 0 && out[1] == 8192 && out[2] == 0 && out[3] == 16384);
    assert(trace_read(&trace, &point) && point.time == .125 && point.value == 0);
    assert(trace_read(&trace, &point) && point.time == .25 && point.value == .25);
    assert(trace_read(&trace, &point) && point.time == .5 && point.value == .5);
    assert(!trace_read(&trace, &point));
    sampler_free(s);

    // A seek longer than the queue must not crowd out the first audible sample.
    size_t skip = TRACE_CAPACITY + 1;
    Func *ramp = sum(_(1. / 8192));
    s = sampler_create(8192, ARGS_FUNC(observe_after(&trace, skip, ramp)));
    sampler_skip(s, skip);
    assert(!trace_read(&trace, &point));
    sampler_next(s);
    assert(trace_read(&trace, &point));
    assert_double_equal(point.time, (double)(skip + 1) / 8192);
    assert_double_equal(point.value, (double)skip / 8192);
    assert_double_equal(s->channels[0]->value, point.value);
    sampler_free(s);
    func_free();
}
