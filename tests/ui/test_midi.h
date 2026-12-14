#include "../util/test.h"
#include <portmidi.h>

// Supply one note without opening a MIDI device.
static int read_note(__U PortMidiStream *stream, PmEvent *events, int count)
{
    assert(count > 0);
    events[0] = (PmEvent){.message = Pm_Message(0x92, 64, 90), .timestamp = 250};
    return 1;
}

#define Pm_Read read_note
#include "../../src/ui/midi.h"
#undef Pm_Read

static ControlEvent note;

static void capture_note(ControlEvent *event, __U void *context)
{
    note = *event;
}

void test_midi(void)
{
    ControlEventContext listener = {.handle_event = capture_note};
    assert_long_equal(control_event_add(&listener), csErrorNone);
    MidiContext context = {0};
    assert_long_equal(midi_read_broadcast(&context), csErrorNone);
    assert_double_equal(note.time, .25);
    assert_long_equal(note.key.midi.type, MidiTypeNoteOn);
    assert_long_equal(note.key.midi.channel, 2);
    assert_long_equal(note.key.midi.data1, 64);
    assert_long_equal(note.key.midi.data2, 90);
    assert_long_equal(control_event_remove(&listener), csErrorNone);
    event_free();
}
