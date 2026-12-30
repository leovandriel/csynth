#include "../../../src/cleanup.h"
#include "../../../src/func/monitor/monitors.h"
#include "../../util/test.h"

void test_monitors(void)
{
    // Observing the counter leaves its values and reset behavior intact.
    Trace count = {0};
    Gen *counter = gen_create(observe(&count, sum(_(1))));
    Eval eval = {0};
    assert_double_equal(gen_eval(counter, &eval), 0);
    assert_double_equal(gen_eval(counter, &eval), 1);
    assert_double_equal(gen_eval(counter, &eval), 2);
    gen_reset(counter);
    assert_double_equal(gen_eval(counter, &eval), 0);
    TracePoint point;
    double values[] = {0, 1, 2, 0};
    for (size_t i = 0; i < ARRAY_SIZE(values); i++)
    {
        assert(trace_read(&count, &point));
        assert_double_equal(point.value, values[i]);
    }
    assert(!trace_read(&count, &point));
    gen_free(counter);
    cleanup_all();
}
