#include "../../src/event/keyboard_input.h"
#include "../../src/event/midi_input.h"
#include "../util/test.h"

static void test_midi_destinations(void)
{
    Midi a = {0}, b = {0};
    MidiChannels channels = {.channel = {[1] = &a, [16] = &b}};
    control_queue_start();
    midi_input_send(&channels, 0, MidiTypeNoteOn, 0, 60, 64);
    midi_input_send(&channels, 0, MidiTypeNoteOn, 15, 72, 127);
    midi_input_send(&channels, 0, MidiTypeController, 15, 70, 32);
    midi_input_send(&channels, 0, MidiTypeController, 1, 70, 64);
    midi_input_send(&channels, 0, MidiTypeController, 16, 70, 64);
    // Remapping before the next audio block affects only future messages.
    channels.channel[1] = &b;
    midi_input_send(&channels, 0, MidiTypeController, 0, 71, 127);
    assert_double_equal(b.cc[71], 0);
    control_queue_drain();
    assert_double_equal(a.cc[70], 0);
    assert_double_equal(b.cc[70], 32. / 127);
    assert_double_equal(b.cc[71], 1);
    assert_double_equal(a.pads[60].gate, 1);
    assert_double_equal(b.pads[72].gate, 1);
    midi_input_release(&a);
    control_queue_drain();
    assert_double_equal(a.pads[60].gate, 0);
    assert_double_equal(b.pads[72].gate, 1);
    control_queue_stop();
}

static void test_full_queue_releases(void)
{
    Midi targets[MIDI_CHANNEL_COUNT] = {0};
    MidiChannels channels = {0};
    control_queue_start();
    for (int i = 0; i < MIDI_CHANNEL_COUNT; i++)
    {
        channels.channel[i + 1] = &targets[i];
        midi_input_send(&channels, 0, MidiTypeNoteOn, i, 60, 127);
    }
    control_queue_drain();
    for (size_t i = 0; i < CONTROL_QUEUE_CAPACITY; i++)
    {
        keyboard_input_send(NULL, 0, 'x');
    }
    for (int i = 0; i < MIDI_CHANNEL_COUNT; i++)
    {
        assert_double_equal(targets[i].pads[60].gate, 1);
        for (int j = 0; j < 32; j++)
        {
            midi_input_send(&channels, 0, MidiTypeNoteOff, i, 60, 0);
        }
    }
    control_queue_drain();
    for (int i = 0; i < MIDI_CHANNEL_COUNT; i++)
    {
        assert_double_equal(targets[i].pads[60].gate, 0);
    }
    control_queue_stop();
}

void test_midi_input(void)
{
    test_midi_destinations();
    test_full_queue_releases();
    assert_long_equal(event_list_size(), 0);
}
