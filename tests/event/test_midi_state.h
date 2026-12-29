#include "../../src/event/midi_state.h"
#include "../util/test.h"

void test_midi_state(void)
{
    Midi m = {0};
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 127, 100});
    midi_state_receive(&m, (MidiKey){MidiTypePolyphonicPressure, 0, 127, 47});
    assert_double_equal(m.pads[127].velocity, 100. / 127);
    assert_double_equal(m.pads[127].gate, 1);
    assert_long_equal(atomic_load(&m.down[127]), 100);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOff, 0, 127, 64});
    assert_double_equal(m.pads[127].gate, 0);
    assert_long_equal(atomic_load(&m.down[127]), 0);
    assert_double_equal(m.pads[127].pressure, 47. / 127);
    assert_double_equal(m.pads[127].velocity, 100. / 127);

    for (int value = 0; value <= 127; value++)
    {
        midi_state_receive(&m, (MidiKey){MidiTypeController, 0, 70, value});
        assert_double_equal(m.cc[70], value / 127.);
    }
    midi_state_receive(&m, (MidiKey){MidiTypeProgramChange, 0, 3, 0});
    midi_state_receive(&m, (MidiKey){MidiTypeChannelPressure, 0, 67, 0});
    assert_double_equal(m.program, 3. / 127);
    assert_double_equal(m.pressure, 67. / 127);
    midi_state_receive(&m, (MidiKey){MidiTypePitchBend, 0, 1, 64});
    assert_double_equal(m.bend, 8193. / 16383);
    midi_state_receive(&m, (MidiKey){MidiTypePitchBend, 0, 127, 127});
    assert_double_equal(m.bend, 1);

    midi_state_note(&m, MIDI_NOTE_COUNT, 1);
    assert_long_equal(m.held_count, 0);
    // Even a full keyboard has room for a repeated strike.
    for (int i = 0; i < MIDI_NOTE_COUNT; i++)
    {
        midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, i, 127});
    }
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 60, 80});
    assert_long_equal(m.held_count, MIDI_NOTE_COUNT);
    assert_long_equal(m.held[60], 61);
    assert_long_equal(m.held[MIDI_NOTE_COUNT - 1], 60);
    assert_double_equal(m.pads[60].hits, 2);
    assert_long_equal(atomic_load(&m.down[60]), 80);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 60, 0});
    assert_long_equal(m.held_count, MIDI_NOTE_COUNT - 1);
    assert_double_equal(m.pads[60].gate, 0);
    assert_long_equal(atomic_load(&m.down[60]), 0);
    midi_state_release(&m);
    for (int i = 0; i < MIDI_NOTE_COUNT; i++)
    {
        assert_long_equal(atomic_load(&m.down[i]), 0);
    }
    assert_long_equal(m.held_count, 0);
    assert_double_equal(m.pads[0].gate, 0);
    assert_double_equal(m.pads[127].gate, 0);
}
