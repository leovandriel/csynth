#include "../../../src/func/op/ops.h"
#include "../../util/test.h"

void test_ops(void)
{
    for (int i = -2; i <= 2; i++)
    {
        double value = i * .5;
        Gen *round_trip = gen_create(ar(kr(_(value))));
        assert_double_equal(gen_eval(round_trip, NULL), value);
        gen_free(round_trip);
        Gen *range = gen_create(kr_range_(200, 600, _(value)));
        assert_double_equal(gen_eval(range, NULL), 400 + 200 * value);
        gen_free(range);
    }

    Gen *clipped = gen_create(clamp_(-1, 1, add_(-2, sum(_(1)))));
    double expected[] = {-1, -1, 0, 1, 1};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(clipped, NULL), expected[i]);
    }
    gen_free(clipped);

    Gen *decay = gen_create(decay_op_(.5, sum(_(.25))));
    assert_double_equal(gen_eval(decay, NULL), 1);
    assert_double_equal(gen_eval(decay, NULL), exp(-.5));
    assert_double_equal(gen_eval(decay, NULL), exp(-1));
    gen_free(decay);
    func_free();
}
