#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/param.h"
#include "../../../src/func/op/tanh.h"
#include "../../util/test.h"

void test_tanh(void)
{
    Gen *gen1 = gen_create(tanh_create(const_create(0)));
    Gen *gen2 = gen_create(tanh_create(const_create(1)));
    Gen *gen3 = gen_create(tanh_create(const_create(2)));
    assert_double_equal(gen_eval(gen1, NULL), 0.0);
    assert_double_equal(gen_eval(gen2, NULL), 0.7615941559557649);
    assert_double_equal(gen_eval(gen3, NULL), 0.9640275800758169);
    gen_free(gen1);
    gen_free(gen2);
    gen_free(gen3);
    // Both paths read the same changing input. Only the control path holds its result.
    Func *input = param(EvalParamPitchTick);
    Gen *fast = gen_create(tanh_fast_create(input));
    Gen *held = gen_create(tanh_create(input));
    Eval eval = {.compute_flag = true};
    double last = -1;
    for (int i = -6000; i <= 6000; i++)
    {
        double x = (double)i / 1000;
        eval.params[EvalParamPitchTick] = x;
        double sample = gen_eval(fast, &eval);
        assert_double_range(sample, last, 1);
        assert(fabs(sample - tanh(x)) < .024);
        assert_double_equal(gen_eval(held, &eval), tanh(-6));
        eval.compute_flag = false;
        last = sample;
    }
    eval.compute_flag = true;
    assert_double_equal(gen_eval(held, &eval), tanh(6));
    gen_free(fast);
    gen_free(held);
    func_free();
}
