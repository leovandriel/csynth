#include "../../src/event/keyboard_input.h"
#include "../util/test.h"

void test_keyboard_input(void)
{
    Keys keys = {0};
    assert(!keyboard_input_send(&keys, 128));
    assert(!keyboard_input_send(&keys, -1));
    keyboard_input_send(&keys, 'q');
    control_queue_start();
    keyboard_input_send(&keys, 'q');
    assert_double_equal(keys.presses['q'], 1);
    control_queue_drain();
    assert_double_equal(keys.presses['q'], 2);
    control_queue_stop();
}
