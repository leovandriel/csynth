#include "../util/test.h"
#include <portmidi.h>

// Supply one note without opening a MIDI device.
static bool overflow;
static int read_note(CS_UNUSED PortMidiStream *stream, PmEvent *events, int count)
{
    assert(count > 0);
    if (overflow)
    {
        return pmBufferOverflow;
    }
    events[0] = (PmEvent){.message = Pm_Message(0x92, 64, 90), .timestamp = 250};
    return 1;
}

static int terminations;
#define Pm_Initialize() pmNoError
#define Pm_CountDevices() 0
#define Pm_Terminate() (++terminations, pmNoError)
#define Pm_Read read_note
#include "../../src/ui/midi.h"
#undef Pm_Read
#undef Pm_Initialize
#undef Pm_CountDevices
#undef Pm_Terminate

void test_midi(void)
{
    Midi piano = {0};
    MidiContext context = {.channels.channel[3] = &piano};
    logger_set_level(LoggerLevelMute);
    assert_long_equal(midi_init(&context), csErrorMidi);
    assert_long_equal(terminations, 1);
    assert_null(context.stream);

    assert_long_equal(midi_read(&context), csErrorNone);
    assert_double_equal(piano.pads[64].velocity, 90. / 127);
    assert_double_equal(piano.pads[64].gate, 1);

    Midi first = {0}, last = {0};
    context.channels = (MidiChannels){.channel = {[1] = &first, [16] = &last}};
    midi_state_receive(&first, MidiTypeNoteOn, 60, 64);
    midi_state_receive(&last, MidiTypeNoteOn, 63, 64);
    overflow = true;
    control_queue_start();
    assert_long_equal(midi_read(&context), csErrorNone);
    assert_double_equal(first.pads[60].gate, 1);
    control_queue_drain();
    assert_double_equal(first.pads[60].gate, 0);
    assert_double_equal(last.pads[63].gate, 0);
    control_queue_stop();
}
