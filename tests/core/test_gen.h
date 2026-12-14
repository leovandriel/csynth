#include "../../src/core/gen.h"
#include "../../src/func/gen/const.h"
#include "../../src/func/gen/param.h"
#include "../../src/func/gen/sine.h"
#include "../../src/func/op/mul.h"
#include "../../src/func/op/sum.h"
#include "../util/test.h"

void test_gen_count(void)
{
    Func *input = mul_create(ARGS_FUNC(const_create(0.5), sine_create(const_create(0.1))));
    Gen *gen = gen_create(input);
    Eval eval = {0};
    assert_long_equal(eval.gen_count, 0);
    gen_eval(gen, &eval);
    assert_long_equal(eval.gen_count, 4);
    gen_eval(gen, &eval);
    assert_long_equal(eval.gen_count, 8);
    gen_free(gen);
}

void test_gen(void)
{
    test_gen_count();

    // Reusing a function in a patch must give each branch an independent clock.
    Func *ramp = sum_create(const_create(1));
    Gen *pair = gen_create(mul_create(ARGS_FUNC(ramp, ramp)));
    assert_long_equal(gen_count(pair), 5);
    assert_double_equal(gen_eval(pair, NULL), 0);
    assert_double_equal(gen_eval(pair, NULL), 1);
    gen_reset(pair->args[0]);
    assert_double_equal(gen_eval(pair, NULL), 0);
    assert_double_equal(gen_eval(pair, NULL), 3);
    gen_reset(pair);
    assert_double_equal(gen_eval(pair, NULL), 0);
    assert_double_equal(gen_eval(pair, NULL), 1);
    gen_free(pair);
    func_free();
}
