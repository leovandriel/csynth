#include "../../src/event/keyboard_input.h"
#include "../util/test.h"

void test_keyboard_input(void)
{
    Keys keys = {0};
    keyboard_input_send(&keys, 0, KEYBOARD_EVENT_UP);
    keyboard_input_send(&keys, 0, -1);
    keyboard_input_send(&keys, 0, 'q');
    control_queue_start();
    keyboard_input_send(&keys, 0, 'q');
    assert_double_equal(keys.presses['q'], 1);
    control_queue_drain();
    assert_double_equal(keys.presses['q'], 2);
    assert_long_equal(control_event_count(), 0);
    control_queue_stop();
}
