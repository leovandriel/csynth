#include "../../../src/cleanup.h"
#include "../../../src/func/monitor/monitors.h"
#include "../../util/test.h"

void test_monitors(void)
{
    // Observing the counter leaves its values and reset behavior intact.
    Gen *counter = gen_create(gauge("count", sum(_(1))));
    Eval eval = {0};
    eval.params[EvalParamDisplayTick] = .5;
    assert_double_equal(gen_eval(counter, &eval), 0);
    assert_double_equal(gen_eval(counter, &eval), 1);
    assert_double_equal(gen_eval(counter, &eval), 2);
    gen_reset(counter);
    assert_double_equal(gen_eval(counter, &eval), 0);
    gen_free(counter);
    cleanup_all();
}
