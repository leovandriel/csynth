#include "../../../src/func/control/midi_value.h"
#include "../../util/test.h"

void test_midi_value(void)
{
    // Public MIDI channels start at 1. Wire channels start at 0.
    Gen *gen = gen_create(midi_value_create(MidiTypeController, 16, 70));
    midi_state_set(MidiTypeController, 14, 70, 127);
    midi_state_set(MidiTypeController, 15, 71, 127);
    assert_double_equal(gen_eval(gen, NULL), 0);
    midi_state_set(MidiTypeController, 15, 70, 64);
    assert_double_equal(gen_eval(gen, NULL), 64.0 / 127);
    midi_state_set(MidiTypeController, 15, 70, 127);
    assert_double_equal(gen_eval(gen, NULL), 1);
    gen_free(gen);
    func_free();
}
