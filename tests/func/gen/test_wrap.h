#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/wrap.h"
#include "../../util/test.h"

static double test_wrap_add(double input, CS_UNUSED void *context)
{
    assert_double_equal(input, 3);
    return input + 4;
}

static double test_wrap_gain(double input, void *context)
{
    return input * *(double *)context;
}

static void test_wrap_timer(void)
{
    double gain = 2;
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = .25;
    Gen *gen = gen_create(wrap_(test_wrap_gain, &gain));
    assert_double_equal(gen_eval(gen, &eval), 0);
    assert_double_equal(gen_eval(gen, &eval), .5);
    gain = -1;
    assert_double_equal(gen_eval(gen, &eval), -.5);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, &eval), 0);
    gen_free(gen);
    func_free();
}

void test_wrap(void)
{
    test_wrap_timer();
    Func *fun = wrap_create(test_wrap_add, _(3), NULL);
    Gen *gen = gen_create(fun);
    assert_double_equal(gen_eval(gen, NULL), 7);
    gen_free(gen);
    func_free();
}
