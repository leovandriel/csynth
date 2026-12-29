#include <pthread.h>

#include "../../src/event/keyboard_input.h"
#include "../../src/func/control/key.h"
#include "../../src/func/control/midi_keyboard.h"
#include "../../src/func/control/selector.h"
#include "../../src/func/gen/const.h"
#include "../util/test.h"

static ControlEvent received[4];
static size_t received_count;

static void capture_input(ControlEvent *event, __U void *context)
{
    assert(received_count < ARRAY_SIZE(received));
    received[received_count++] = *event;
    if (event->key.type == ControlEventTypeMidi)
    {
        // A handler sees the new value in the same block as the event.
        assert_double_equal(midi_state_get(MidiTypeController, 1, 70), 64.0 / 127);
    }
}

static void test_input_delivery(void)
{
    ControlEventContext listener = {.handle_event = capture_input};
    assert_long_equal(control_event_add(&listener), csErrorNone);
    keyboard_input_send(NULL, 0, 'a');
    assert_long_equal(received_count, 1);

    control_queue_start();
    keyboard_input_send(NULL, .25, 'b');
    control_input_midi(.5, MidiTypeController, 1, 70, 64);
    assert_long_equal(received_count, 1);
    assert_double_equal(midi_state_get(MidiTypeController, 1, 70), 0);
    control_queue_drain();
    assert_long_equal(received_count, 3);
    assert_long_equal(received[1].key.keyboard, 'b');
    assert_double_equal(received[1].time, .25);
    assert_long_equal(received[2].key.midi.type, MidiTypeController);
    assert_double_equal(received[2].time, .5);

    // Replay and actuate already run in the generator tree.
    control_event_broadcast_keyboard(.75, 'c');
    assert_long_equal(received_count, 4);
    keyboard_input_send(NULL, 1, 'd');
    control_queue_stop();
    control_queue_start();
    control_queue_drain();
    assert_long_equal(received_count, 4);
    assert_double_equal(midi_state_get(MidiTypeController, 1, 70), 0);
    control_queue_stop();
    assert_long_equal(control_event_remove(&listener), csErrorNone);
}

static void test_input_overflow(void)
{
    Gen *key = gen_create(key_create(1, 60, const_(1)));
    Gen *keyboard = gen_create(midi_keyboard_count(1, 12, 2, const_(1)));
    control_queue_start();
    for (int i = 0; i < 3; i++)
    {
        control_input_midi(0, MidiTypeNoteOn, 0, 60, 64);
        control_queue_drain();
        assert_double_equal(gen_eval(key, NULL), 1);
        assert_double_equal(gen_eval(keyboard, NULL), 1);

        // Fill the ring, then release using both MIDI encodings.
        for (size_t j = 0; j < CONTROL_QUEUE_CAPACITY; j++)
        {
            keyboard_input_send(NULL, .1, 'x');
        }
        control_input_midi(.2, i == 0 ? MidiTypeNoteOff : MidiTypeNoteOn, 0, 60, 0);
        control_input_midi(.3, MidiTypeNoteOn, 0, 60, 64);
        control_queue_drain();
        assert_double_equal(gen_eval(key, NULL), 0);
        assert_double_equal(gen_eval(keyboard, NULL), 0);
        assert_double_equal(midi_state_get(MidiTypeNoteOn, 0, 60), 0);
    }
    control_queue_stop();
    gen_free(key);
    gen_free(keyboard);
    func_free();
}

static void *test_input_producer(__U void *unused)
{
    for (int i = 0; i < 10000; i++)
    {
        keyboard_input_send(NULL, i, 'x');
        control_input_midi(i, MidiTypeNoteOn, 0, 60, 64);
        control_input_midi(i, MidiTypeNoteOff, 0, 60, 0);
    }
    return NULL;
}

static void test_concurrent_input(void)
{
    Gen *selector = gen_create(selector_create('x', ARGS_FUNC(_(1), _(2))));
    Gen *keyboard = gen_create(midi_keyboard_count(1, 12, 2, const_(1)));
    pthread_t producer;
    control_queue_start();
    assert_long_equal(pthread_create(&producer, NULL, test_input_producer, NULL), 0);
    for (int i = 0; i < 10000; i++)
    {
        control_queue_drain();
        assert_double_range(gen_eval(selector, NULL), 1, 2);
        assert_double_range(gen_eval(keyboard, NULL), 0, 1);
    }
    assert_long_equal(pthread_join(producer, NULL), 0);
    control_queue_drain();
    assert_double_equal(gen_eval(keyboard, NULL), 0);
    control_queue_stop();
    gen_free(keyboard);
    gen_free(selector);
    func_free();
}

void test_control_queue(void)
{
    test_input_delivery();
    test_input_overflow();
    test_concurrent_input();
    assert_long_equal(event_list_size(), 0);
}
