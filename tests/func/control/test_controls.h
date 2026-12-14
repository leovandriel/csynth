#include "../../../src/func/control/controls.h"
#include "../../util/test.h"

void test_controls(void)
{
    // A full knob turn takes one second to reach its target.
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = .25;
    Gen *linear = gen_create(knob_(1, 70, 100, 500));
    Gen *exponential = gen_create(knob_ex_(1, 70, 100, 1600));
    midi_state_set(MidiTypeController, 0, 70, 127);
    assert_double_equal(gen_eval(linear, &eval), 200);
    assert_double_equal(gen_eval(exponential, &eval), 200);
    assert_double_equal(gen_eval(linear, &eval), 300);
    assert_double_equal(gen_eval(exponential, &eval), 400);
    midi_state_set(MidiTypeController, 0, 70, 0);
    assert_double_equal(gen_eval(linear, &eval), 200);
    assert_double_equal(gen_eval(linear, &eval), 100);
    gen_free(linear);
    gen_free(exponential);
    func_free();
}
