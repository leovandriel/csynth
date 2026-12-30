#include "../util/test.h"
#include <portmidi.h>

// Supply one note without opening a MIDI device.
static bool overflow;
static int read_note(__U PortMidiStream *stream, PmEvent *events, int count)
{
    assert(count > 0);
    if (overflow)
    {
        return pmBufferOverflow;
    }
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
    assert_long_equal(control_event_count(), 0);

    Midi first = {0}, last = {0};
    context.channels = (MidiChannels){.channel = {[1] = &first, [16] = &last}};
    midi_state_receive(&first, (MidiKey){MidiTypeNoteOn, 0, 60, 64});
    midi_state_receive(&last, (MidiKey){MidiTypeNoteOn, 15, 63, 64});
    overflow = true;
    logger_set_level(LoggerLevelMute);
    control_queue_start();
    assert_long_equal(midi_read_broadcast(&context), csErrorNone);
    assert_double_equal(first.pads[60].gate, 1);
    control_queue_drain();
    assert_double_equal(first.pads[60].gate, 0);
    assert_double_equal(last.pads[63].gate, 0);
    control_queue_stop();
}
