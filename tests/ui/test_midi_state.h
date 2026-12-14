#include "../../src/ui/midi_state.h"
#include "../util/test.h"

void test_midi_state(void)
{
    midi_state_set(MidiTypeNoteOn, 15, 127, 100);
    midi_state_set(MidiTypePolyphonicPressure, 15, 127, 47);
    assert_double_equal(midi_state_get(MidiTypeNoteOn, 15, 127), 100.0 / 127);
    assert_double_equal(midi_state_get(MidiTypeNoteOn, 0, 127), 0);
    midi_state_set(MidiTypeNoteOff, 15, 127, 64);
    assert_double_equal(midi_state_get(MidiTypeNoteOn, 15, 127), 0);
    assert_double_equal(midi_state_get(MidiTypePolyphonicPressure, 15, 127), 47.0 / 127);

    midi_state_set(MidiTypeProgramChange, 0, 3, 0);
    midi_state_set(MidiTypeChannelPressure, 0, 67, 0);
    assert_double_equal(midi_state_get(MidiTypeProgramChange, 0, 0), 3.0 / 127);
    assert_double_equal(midi_state_get(MidiTypeChannelPressure, 0, 0), 67.0 / 127);

    // Pitch bend combines two seven-bit bytes, least significant first.
    midi_state_set(MidiTypePitchBend, 0, 1, 64);
    assert_double_equal(midi_state_get(MidiTypePitchBend, 0, 0), 8193.0 / 16383);
    midi_state_set(MidiTypePitchBend, 0, 127, 127);
    assert_double_equal(midi_state_get(MidiTypePitchBend, 0, 0), 1);
}
