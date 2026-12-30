#include "../../src/event/keyboard_input.h"
#include "../util/test.h"

void test_control_queue(void)
{
    Keys a = {0}, b = {0};
    keyboard_input_send(&a, 'a');
    assert_double_equal(a.presses['a'], 1);

    control_queue_start();
    keyboard_input_send(&a, 'b');
    keyboard_input_send(&b, 'b');
    assert_double_equal(a.presses['b'], 0);
    assert_double_equal(b.presses['b'], 0);
    control_queue_drain();
    assert_double_equal(a.presses['b'], 1);
    assert_double_equal(b.presses['b'], 1);
    assert_double_equal(b.presses['a'], 0);

    keyboard_input_send(&b, 'd');
    control_queue_stop();
    control_queue_start();
    control_queue_drain();
    control_queue_stop();
    assert_double_equal(b.presses['d'], 0);
}
