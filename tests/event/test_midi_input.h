#include <pthread.h>

#include "../../src/event/keyboard_input.h"
#include "../../src/event/midi_input.h"
#include "../../src/func/control/key.h"
#include "../../src/func/control/keys.h"
#include "../../src/func/control/midi_keyboard.h"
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
    Keys keys = {0};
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
        keyboard_input_send(&keys, 0, 'x');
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

static void test_input_overflow(void)
{
    Keys keys = {0};
    Midi m = {0};
    MidiChannels channels = {.channel = {[1] = &m}};
    Gen *key = gen_create(key_create(&m, 60, const_(1)));
    Gen *keyboard = gen_create(midi_keyboard_create(&m, 2, const_(1)));
    control_queue_start();
    for (int i = 0; i < 3; i++)
    {
        midi_input_send(&channels, 0, MidiTypeNoteOn, 0, 60, 64);
        control_queue_drain();
        assert_double_equal(gen_eval(key, NULL), 64. / 127);
        assert_double_equal(gen_eval(keyboard, NULL), 64. / 127);

        // Fill the ring, then release using both MIDI encodings.
        for (size_t j = 0; j < CONTROL_QUEUE_CAPACITY; j++)
        {
            keyboard_input_send(&keys, .1, 'x');
        }
        midi_input_send(&channels, .2, i == 0 ? MidiTypeNoteOff : MidiTypeNoteOn, 0, 60, 0);
        midi_input_send(&channels, .3, MidiTypeNoteOn, 0, 60, 64);
        control_queue_drain();
        assert_double_equal(gen_eval(key, NULL), 0);
        assert_double_equal(gen_eval(keyboard, NULL), 0);
    }
    control_queue_stop();
    gen_free(key);
    gen_free(keyboard);
    func_free();
}

typedef struct
{
    Keys keys;
    MidiChannels channels;
} TestInputs;

static void *test_input_producer(void *context)
{
    TestInputs *inputs = context;
    for (int i = 0; i < 10000; i++)
    {
        keyboard_input_send(&inputs->keys, i, 'x');
        midi_input_send(&inputs->channels, i, MidiTypeNoteOn, 0, 60, 64);
        midi_input_send(&inputs->channels, i, MidiTypeNoteOff, 0, 60, 0);
    }
    return NULL;
}

static void test_concurrent_input(void)
{
    Midi m = {0};
    TestInputs inputs = {.channels.channel = {[1] = &m}};
    Gen *selector = gen_create(pick(presses(&inputs.keys, 'x'), _(1), _(2)));
    Gen *keyboard = gen_create(midi_keyboard_create(&m, 2, const_(1)));
    pthread_t producer;
    control_queue_start();
    assert_long_equal(pthread_create(&producer, NULL, test_input_producer, &inputs), 0);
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

void test_midi_input(void)
{
    test_midi_destinations();
    test_full_queue_releases();
    test_input_overflow();
    test_concurrent_input();
    assert_long_equal(control_event_count(), 0);
}
