#include "../../../src/func/util/utils.h"
#include "../../util/test.h"

static double test_utils_gain(double input, void *context)
{
    return input * *(double *)context;
}

void test_utils(void)
{
    double gain = 2;
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = .25;
    Gen *gen = gen_create(wrap_(test_utils_gain, &gain));
    assert_double_equal(gen_eval(gen, &eval), 0);
    assert_double_equal(gen_eval(gen, &eval), .5);
    gain = -1;
    assert_double_equal(gen_eval(gen, &eval), -.5);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, &eval), 0);
    gen_free(gen);
    func_free();
}
