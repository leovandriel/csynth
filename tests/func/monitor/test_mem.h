#ifndef ALLOC_TRACE
#define ALLOC_TRACE
#endif

#include "../../../src/func/gen/const.h"
#include "../../../src/func/monitor/mem.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

void test_mem(void)
{
    Trace allocated = {0}, freed = {0};
    TracePoint p;
    Func *input = mem(&allocated, &freed, const_create(.5));
    Sampler *s = sampler_create(100, ARGS_FUNC(input));
    AllocStat before = alloc_stat();
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, .5);
    assert(trace_read(&allocated, &p));
    assert_double_equal(p.value, before.alloc_size);
    assert(trace_read(&freed, &p));
    assert_double_equal(p.value, before.free_size);
    assert_double_equal(p.time, .01);

    void *extra = malloc_(64);
    sampler_next(s);
    assert(!trace_read(&allocated, &p));
    for (int i = 0; i < 100; i++)
    {
        sampler_next(s);
    }
    assert(trace_read(&allocated, &p));
    assert_double_equal(p.value, before.alloc_size + 64);
    free_(extra);
    sampler_free(s);
    func_free();
}
