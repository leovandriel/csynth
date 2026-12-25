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
    // The shorthands apply velocity once. A custom voice can choose a different curve.
    Gen *single = gen_create(key(1, 60, ONE));
    Gen *keys = gen_create(midi_keyboard(1, ONE));
    Gen *custom = gen_create(midi_keyboard_voice(1, mul(velocity(), velocity())));
    eval.params[EvalParamVelocity] = .25;
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 60, 32);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 64, 127);
    double soft = 32.0 / 127;
    assert_double_equal(gen_eval(single, &eval), soft);
    assert_double_equal(gen_eval(keys, &eval), soft + 1);
    assert_double_equal(gen_eval(custom, &eval), soft * soft + 1);
    assert_double_equal(eval.params[EvalParamVelocity], .25);
    control_event_broadcast_midi(0, MidiTypeNoteOff, 0, 60, 0);
    assert_double_equal(gen_eval(single, &eval), 0);
    assert_double_equal(gen_eval(custom, &eval), 1);
    gen_free(single);
    gen_free(keys);
    gen_free(custom);
    func_free();
}
