#include "../../../src/func/effect/effects.h"
#include "../../../src/func/gen/impulse.h"
#include "../../util/test.h"

void test_effects(void)
{
    // A delayed impulse followed by echoes every two samples.
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamTempoTick] = .125;
    eval.params[EvalParamSustainTick] = .25;
    Gen *gen = gen_create(reverb_(.5, .5, delay_(.25, impulse_create())));
    double expected[] = {0, 0, 1, 0, .5, 0, .25, 0, .125};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(gen, &eval), expected[i]);
    }
    gen_free(gen);
    func_free();
}
