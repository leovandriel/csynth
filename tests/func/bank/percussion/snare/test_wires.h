#include "../../../../../src/func/bank/percussion/snare/wires.h"
#include "../../../../util/test.h"

void test_wires(void)
{
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1.0 / 44100;
    Gen *rest = gen_create(wires_(3900, .9, ZERO));
    Gen *pressed = gen_create(wires_(3900, .9, ONE));
    Gen *still = gen_create(wires_create(ZERO, _(3900), _(.9), ONE));
    double energy = 0;
    for (int i = 0; i < 512; i++)
    {
        double sample = gen_eval(rest, &eval);
        energy += sample * sample;
        assert_double_equal(gen_eval(pressed, &eval), 1.6 * sample);
        assert_double_equal(gen_eval(still, &eval), 0);
    }
    assert(energy > 0);
    gen_free(rest);
    gen_free(pressed);
    gen_free(still);
    func_free();
}
