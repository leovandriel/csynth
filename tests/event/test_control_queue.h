#include "../../src/event/keyboard_input.h"
#include "../util/test.h"

static ControlEvent received[4];
static size_t received_count;

static void capture_input(ControlEvent *event, __U void *context)
{
    assert(received_count < sizeof(received) / sizeof(*received));
    received[received_count++] = *event;
}

void test_control_queue(void)
{
    Keys a = {0}, b = {0};
    ControlEventContext listener = {.handle_event = capture_input};
    assert_long_equal(control_event_add(&listener), csErrorNone);
    keyboard_input_send(&a, 0, 'a');
    assert_double_equal(a.presses['a'], 1);
    assert_long_equal(received_count, 1);

    control_queue_start();
    keyboard_input_send(&a, .25, 'b');
    keyboard_input_send(&b, .5, 'b');
    assert_double_equal(a.presses['b'], 0);
    assert_double_equal(b.presses['b'], 0);
    assert_long_equal(received_count, 1);
    control_queue_drain();
    assert_long_equal(received_count, 3);
    assert_long_equal(received[1].key.keyboard, 'b');
    assert_double_equal(received[1].time, .25);
    assert_double_equal(a.presses['b'], 1);
    assert_double_equal(b.presses['b'], 1);
    assert_double_equal(b.presses['a'], 0);
    assert_double_equal(received[2].time, .5);

    // Replay and actuate already run in the generator tree.
    control_event_broadcast_keyboard(.75, 'c');
    assert_long_equal(received_count, 4);
    keyboard_input_send(&b, 1, 'd');
    control_queue_stop();
    control_queue_start();
    control_queue_drain();
    assert_long_equal(received_count, 4);
    control_queue_stop();
    assert_double_equal(b.presses['d'], 0);
    assert_long_equal(control_event_remove(&listener), csErrorNone);
}
