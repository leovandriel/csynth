#include "../../../src/func/filter/filters.h"
#include "../../util/test.h"

static void test_lag_rate(int rate)
{
    // One attack time closes 1 - 1/e of the gap, one release leaves 1/e.
    Eval eval = {0};
    eval.params[EvalParamSustainTick] = 1.0 / rate;
    Func *input = param(EvalParamVelocity);
    Gen *level = gen_create(follow_(.01, .05, input));
    double value = 0;
    for (int i = 0; i < rate / 100; i++)
    {
        eval.params[EvalParamVelocity] = i % 2 ? 1 : -1;
        value = gen_eval(level, &eval);
    }
    double peak = 1 - exp(-1);
    assert_double_range(value, peak - 1e-12, peak + 1e-12);
    eval.params[EvalParamVelocity] = 0;
    for (int i = 0; i < rate / 20; i++)
        value = gen_eval(level, &eval);
    double tail = peak * exp(-1);
    assert_double_range(value, tail - 1e-12, tail + 1e-12);
    gen_free(level);
    func_free();
}

void test_lag(void)
{
    test_sample_rates(test_lag_rate);

    // Start between compute ticks, then change both times. Only the
    // coefficients wait until the next compute tick.
    Eval eval = {0};
    eval.params[EvalParamSustainTick] = log(2);
    eval.params[EvalParamVelocity] = 1;
    Func *time = param(EvalParamVelocity);
    Func *input = param(EvalParamPitchTick);
    Gen *smooth = gen_create(lag(time, time, input));
    eval.params[EvalParamPitchTick] = 1;
    assert_double_equal(gen_eval(smooth, &eval), .5);
    eval.params[EvalParamVelocity] = 0;
    eval.params[EvalParamPitchTick] = -1;
    assert_double_equal(gen_eval(smooth, &eval), -.25);
    eval.compute_flag = true;
    assert_double_equal(gen_eval(smooth, &eval), -1);
    gen_reset(smooth);
    eval.compute_flag = false;
    eval.params[EvalParamVelocity] = 1;
    assert_double_equal(gen_eval(smooth, &eval), -.5);
    gen_free(smooth);
    func_free();
}
