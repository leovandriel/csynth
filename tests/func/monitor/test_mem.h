#ifndef ALLOC_TRACE
#define ALLOC_TRACE
#endif

#include "../../../src/func/gen/const.h"
#include "../../../src/func/monitor/mem.h"
#include "../../util/test.h"

void test_mem(void)
{
    Func *input = mem_create(const_create(.5));
    Sampler *live = trace_buffer_sampler(100, ARGS_FUNC(input));
    LabelTrack *freed = trace_buffer_list;
    LabelTrack *allocated = freed->next;
    assert_string_equal(freed->label, "free");
    assert_string_equal(allocated->label, "alloc");
    AllocStat before = alloc_stat();
    sampler_next(live);
    assert_double_equal(live->channels[0]->value, .5);
    assert_double_equal(atomic_load(&allocated->instances->latest), before.alloc_size);
    assert_double_equal(atomic_load(&freed->instances->latest), before.free_size);

    void *extra = malloc_(64);
    sampler_next(live);
    assert_double_equal(atomic_load(&allocated->instances->latest), before.alloc_size);
    for (int i = 0; i < 100; i++)
    {
        sampler_next(live);
    }
    assert_double_equal(atomic_load(&allocated->instances->latest), before.alloc_size + 64);
    free_(extra);
    sampler_free(live);
    assert_null(freed->instances);
    assert_null(allocated->instances);
    func_free();
    assert_null(trace_buffer_list);
}
