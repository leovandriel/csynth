#include "../../src/event/control_event.h"
#include "../util/test.h"

static ControlEvent test_control_received;

static void test_control_capture(ControlEvent *event, __U void *context)
{
    test_control_received = *event;
}

void test_control_event(void)
{
    ControlEventContext listener = {.handle_event = test_control_capture};
    assert_long_equal(control_event_add(&listener), csErrorNone);
    assert_long_equal(control_event_count(), 1);
    control_event_broadcast_keyboard(.25, 'z');
    assert_double_equal(test_control_received.time, .25);
    assert_long_equal(test_control_received.key.type, ControlEventTypeKeyboard);
    assert_long_equal(test_control_received.key.keyboard, 'z');

    control_event_broadcast_midi(.5, MidiTypeNoteOn, 2, 60, 90);
    ControlEventKey note = test_control_received.key;
    assert_long_equal(note.midi.data2, 90);
    control_event_broadcast_midi(.75, MidiTypeNoteOn, 2, 60, 0);
    assert_long_equal(test_control_received.key.midi.type, MidiTypeNoteOff);
    assert(control_event_key_equal(note, test_control_received.key));
    control_event_broadcast_midi(1, MidiTypeNoteOn, 3, 60, 90);
    assert(!control_event_key_equal(note, test_control_received.key));

    assert_long_equal(control_event_remove(&listener), csErrorNone);
    assert_long_equal(control_event_count(), 0);
    control_event_broadcast_keyboard(2, 'x');
    assert_double_equal(test_control_received.time, 1);
}
