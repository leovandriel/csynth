#include "../../../src/func/gen/wrap.h"
#include "../../util/test.h"

static double sq_count(double value, void *context)
{
    size_t *calls = context;
    (*calls)++;
    return value;
}

void test_sq(void)
{
    size_t calls = 0;
    Gen *gen = gen_create(sq(wrap(sq_count, add_(-2, sum(_(1))), &calls)));
    assert_not_null(gen);
    Eval eval = {0};
    double expected[] = {4, 1, 0, 1, 4};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(gen, &eval), expected[i]);
        assert_long_equal(calls, i + 1);
    }
    gen_free(gen);
    func_free();
}
