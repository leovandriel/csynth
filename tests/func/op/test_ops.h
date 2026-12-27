#include "../../../src/func/op/ops.h"
#include "../../util/test.h"

void test_ops(void)
{
    Func *empty[] = {avg(), min(), max()};
    for (size_t i = 0; i < ARRAY_SIZE(empty); i++)
    {
        Gen *silent = gen_create(empty[i]);
        assert_double_equal(gen_eval(silent, NULL), 0);
        gen_free(silent);
    }
    Gen *product = gen_create(mul());
    assert_double_equal(gen_eval(product, NULL), 1);
    gen_free(product);
    Gen *mean = gen_create(avg(_(2), _(3), _(7)));
    assert_double_equal(gen_eval(mean, NULL), 4);
    gen_free(mean);

    Func *invalid[] = {min(_(NAN), _(.5)), min(_(.5), _(NAN)), max(_(NAN), _(.5)), max(_(.5), _(NAN)), clamp_(-1, 1, _(NAN))};
    for (size_t i = 0; i < ARRAY_SIZE(invalid); i++)
    {
        Gen *gen = gen_create(invalid[i]);
        assert(isnan(gen_eval(gen, NULL)));
        gen_free(gen);
    }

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

    // Both offset and scale can change at audio rate.
    Gen *moving = gen_create(affine(sum(_(1)), sum(_(.5)), _(-3)));
    assert_double_equal(gen_eval(moving, NULL), 0);
    assert_double_equal(gen_eval(moving, NULL), -.5);
    assert_double_equal(gen_eval(moving, NULL), -1);
    gen_free(moving);

    Gen *falling = gen_create(affine_(4, -2, sum(_(1))));
    assert_double_equal(gen_eval(falling, NULL), 4);
    assert_double_equal(gen_eval(falling, NULL), 2);
    assert_double_equal(gen_eval(falling, NULL), 0);
    gen_free(falling);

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
