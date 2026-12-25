#include "../../../src/func/control/midi_keyboard.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/param.h"
#include "../../../src/func/op/sum.h"
#include "../../util/test.h"

static void test_held_voice(void)
{
    // Count samples since each attack. The younger voice should keep its age.
    Gen *gen = gen_create(midi_keyboard_count(1, 12, 2, sum_create(_(1))));
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 60, 64);
    assert_double_equal(gen_eval(gen, NULL), 0);
    assert_double_equal(gen_eval(gen, NULL), 1);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 64, 64);
    assert_double_equal(gen_eval(gen, NULL), 2);
    control_event_broadcast_midi(0, MidiTypeNoteOff, 0, 60, 0);
    assert_double_equal(gen_eval(gen, NULL), 1);

    // Reusing the released voice resets only that voice.
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 67, 64);
    assert_double_equal(gen_eval(gen, NULL), 2);
    assert_double_equal(gen_eval(gen, NULL), 4);
    control_event_broadcast_midi(0, MidiTypeNoteOff, 0, 64, 0);
    assert_double_equal(gen_eval(gen, NULL), 2);
    gen_free(gen);
}

void test_midi_keyboard(void)
{
    test_held_voice();
    Gen *gen = gen_create(midi_keyboard_count(1, 12, 2, param(EvalParamVelocity)));
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 60, 64);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 64, 32);
    assert_double_equal(gen_eval(gen, NULL), 96.0 / 127);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 60, 0);
    assert_double_equal(gen_eval(gen, NULL), 32.0 / 127);
    control_event_broadcast_midi(0, MidiTypeNoteOff, 0, 64, 32);
    assert_double_equal(gen_eval(gen, NULL), 0);
    gen_free(gen);
    // The low-level keyboard transposes each voice and leaves gain to the instrument.
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = .125;
    eval.params[EvalParamVelocity] = .3;
    gen = gen_create(midi_keyboard_count(2, 12, 2, param_create(EvalParamPitchTick)));
    control_event_broadcast_midi(0, MidiTypeNoteOn, 0, 12, 64);
    assert_double_equal(gen_eval(gen, &eval), 0);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 1, 12, 32);
    assert_double_equal(gen_eval(gen, &eval), .25);
    control_event_broadcast_midi(0, MidiTypeNoteOn, 1, 24, 64);
    assert_double_equal(gen_eval(gen, &eval), .75);
    control_event_broadcast_midi(0, MidiTypeNoteOff, 1, 12, 0);
    assert_double_equal(gen_eval(gen, &eval), .5);
    assert_double_equal(eval.params[EvalParamPitchTick], .125);
    assert_double_equal(eval.params[EvalParamVelocity], .3);
    gen_free(gen);
    assert_long_equal(event_list_size(), 0);
    logger_set_level(LoggerLevelMute);
    assert_null(midi_keyboard_count(1, 12, 0, _(1)));
    assert_null(midi_keyboard_count(1, 12, SIZE_MAX, _(1)));
    assert_null(midi_keyboard_create(1, 12, ARGS_FUNC(_(1), NULL)));
    func_free();
}
