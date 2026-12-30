#include "../../../src/func/control/midi_keyboard.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/param.h"
#include "../../../src/func/op/ops.h"
#include "../../util/test.h"

static void test_held_voice(void)
{
    // Count samples since each attack. The younger voice should keep its age.
    Midi m = {0};
    Gen *gen = gen_create(midi_keyboard_create(&m, 2, sum_create(_(1))));
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 60, 127});
    assert_double_equal(gen_eval(gen, NULL), 0);
    assert_double_equal(gen_eval(gen, NULL), 1);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 64, 127});
    assert_double_equal(gen_eval(gen, NULL), 2);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOff, 0, 60, 0});
    assert_double_equal(gen_eval(gen, NULL), 1);

    // Reusing the released voice resets only that voice.
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 67, 127});
    assert_double_equal(gen_eval(gen, NULL), 2);
    assert_double_equal(gen_eval(gen, NULL), 4);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOff, 0, 64, 0});
    assert_double_equal(gen_eval(gen, NULL), 2);
    gen_free(gen);
}

static void test_voice_priority(void)
{
    Midi m = {0};
    Func *age = add_(1, sum(_(1)));
    Gen *chord = gen_create(midi_keyboard_create(&m, 2, age));
    Gen *bass = gen_create(midi_keyboard_create(&m, 1, age));
    midi_state_note(&m, 60, 1);
    assert_double_equal(gen_eval(chord, NULL), 1);
    assert_double_equal(gen_eval(bass, NULL), 1);
    midi_state_note(&m, 64, 1);
    assert_double_equal(gen_eval(chord, NULL), 2 + 1);
    assert_double_equal(gen_eval(bass, NULL), 1);
    // 60 drops out. 64 continues. 67 starts on both instruments.
    midi_state_note(&m, 67, 1);
    assert_double_equal(gen_eval(chord, NULL), 2 + 1);
    assert_double_equal(gen_eval(bass, NULL), 1);
    // Releasing 67 brings back 60 in the chord and 64 in the bass.
    midi_state_note(&m, 67, 0);
    assert_double_equal(gen_eval(chord, NULL), 1 + 3);
    assert_double_equal(gen_eval(bass, NULL), 1);
    // Repeating 60 promotes it and retriggers it without restarting 64.
    midi_state_note(&m, 60, 1);
    assert_double_equal(gen_eval(chord, NULL), 1 + 4);
    assert_double_equal(gen_eval(bass, NULL), 1);
    gen_reset(bass);
    assert_double_equal(gen_eval(bass, NULL), 1);
    assert_double_equal(gen_eval(chord, NULL), 2 + 5);
    midi_state_release(&m);
    assert_double_equal(gen_eval(bass, NULL), 0);
    assert_double_equal(gen_eval(chord, NULL), 0);
    gen_free(bass);
    gen_free(chord);
}

static Func *touch_age(Func *touch)
{
    return mul(touch, add_(1, sum(_(1))));
}

static void test_voice_touch(void)
{
    Midi m = {0};
    Func *voice = midi_keyboard_voice(&m, 1, touch_age);
    Gen *a = gen_create(voice);
    Gen *b = gen_create(voice);
    midi_state_note(&m, 60, .25);
    assert_double_equal(gen_eval(a, NULL), .25);
    assert_double_equal(gen_eval(a, NULL), .5);
    // The second copy starts fresh. Resetting it cannot change the first.
    assert_double_equal(gen_eval(b, NULL), .25);
    gen_reset(b);
    assert_double_equal(gen_eval(a, NULL), .75);
    midi_state_note(&m, 64, .5);
    assert_double_equal(gen_eval(a, NULL), .5);
    midi_state_note(&m, 64, 0);
    assert_double_equal(gen_eval(a, NULL), .25);
    gen_free(b);
    gen_free(a);
}

void test_midi_keyboard(void)
{
    test_voice_touch();
    test_voice_priority();
    test_held_voice();
    Midi m = {0};
    Gen *gen = gen_create(midi_keyboard_create(&m, 2, _(1)));
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 60, 64});
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 64, 32});
    assert_double_equal(gen_eval(gen, NULL), 96.0 / 127);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 60, 0});
    assert_double_equal(gen_eval(gen, NULL), 32.0 / 127);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOff, 0, 64, 32});
    assert_double_equal(gen_eval(gen, NULL), 0);
    gen_free(gen);
    // Each voice temporarily transposes the pitch clock.
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = .125;
    gen = gen_create(midi_keyboard_create(&m, 2, param_create(EvalParamPitchTick)));
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 72, 127});
    assert_double_equal(gen_eval(gen, &eval), .25);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 84, 127});
    assert_double_equal(gen_eval(gen, &eval), .75);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOff, 0, 72, 0});
    assert_double_equal(gen_eval(gen, &eval), .5);
    assert_double_equal(eval.params[EvalParamPitchTick], .125);
    gen_free(gen);
    assert_long_equal(control_event_count(), 0);
    logger_set_level(LoggerLevelMute);
    assert_null(midi_keyboard_voice(&m, 1, NULL));
    assert_null(midi_keyboard_create(NULL, 2, _(1)));
    assert_null(midi_keyboard_create(&m, 2, NULL));
    assert_null(midi_keyboard_create(&m, 0, _(1)));
    assert_null(midi_keyboard_create(&m, MIDI_NOTE_COUNT + 1, _(1)));
    func_free();
}
