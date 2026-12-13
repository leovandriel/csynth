#include "../../../src/func/control/midi_keyboard.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/param.h"
#include "../../util/test.h"

void test_midi_keyboard(void)
{
    Gen *gen = gen_create(midi_keyboard_count(1, 12, 2, const_create(1)));
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 60, 64);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 64, 32);
    assert_double_equal(gen_eval(gen, NULL), 1.5);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 60, 0);
    assert_double_equal(gen_eval(gen, NULL), .5);
    control_event_broadcast_midi(0, MidiTypeNoteOff, 0, 64, 32);
    assert_double_equal(gen_eval(gen, NULL), 0);
    gen_free(gen);
    // Test pitch and velocity scaling on the actual evaluation path.
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = .125;
    gen = gen_create(midi_keyboard_count(2, 12, 2, param_create(EvalParamPitchTick)));
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 12, 64);
    assert_double_equal(gen_eval(gen, &eval), 0);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 1, 12, 32);
    assert_double_equal(gen_eval(gen, &eval), .125);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 1, 24, 64);
    assert_double_equal(gen_eval(gen, &eval), .625);
    control_event_broadcast_midi(0, MidiTypeNoteOff, 1, 12, 0);
    assert_double_equal(gen_eval(gen, &eval), .5);
    assert_double_equal(eval.params[EvalParamPitchTick], .125);
    gen_free(gen);
    assert_long_equal(event_list_size(), 0);
    func_free();
}
