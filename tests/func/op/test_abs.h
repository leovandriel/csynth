#include "../../../src/func/op/ops.h"
#include "../../util/test.h"

void test_abs(void)
{
    // A running sum crosses zero between compute ticks.
    Eval eval = {0};
    Gen *gen = gen_create(abs_op(add_(-2, sum(_(1)))));
    double expected[] = {2, 1, 0, 1, 2};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(gen, &eval), expected[i]);
    }
    gen_free(gen);
    func_free();
}
