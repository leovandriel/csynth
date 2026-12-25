#include "../../../src/func/op/ops.h"
#include "../../util/test.h"

void test_lerp(void)
{
    // Both signals advance even while only one of them is audible.
    Gen *blend = gen_create(lerp(sum(_(1)), sum(_(3)), sum(_(.5))));
    Eval eval = {0};
    double expected[] = {0, 2, 6, 12};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(blend, &eval), expected[i]);
    }
    gen_reset(blend);
    assert_double_equal(gen_eval(blend, &eval), 0);
    gen_free(blend);

    Gen *range = gen_create(lerp_(10, 20, _(-.5)));
    assert_double_equal(gen_eval(range, NULL), 5);
    gen_free(range);
    func_free();
}
