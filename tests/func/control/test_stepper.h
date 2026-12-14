#include "../../../src/func/control/stepper.h"
#include "../../util/test.h"

void test_stepper(void)
{
    Gen *step = gen_create(stepper_create('s', 10, 3, 8, 12, false));
    control_event_broadcast_keyboard(0, KEYBOARD_EVENT_UP);
    assert_double_equal(gen_eval(step, NULL), 10);
    control_event_broadcast_keyboard(0, 's');
    control_event_broadcast_keyboard(0, KEYBOARD_EVENT_UP);
    assert_double_equal(gen_eval(step, NULL), 12);
    control_event_broadcast_keyboard(0, KEYBOARD_EVENT_DOWN);
    assert_double_equal(gen_eval(step, NULL), 9);
    control_event_broadcast_keyboard(0, KEYBOARD_EVENT_DOWN);
    assert_double_equal(gen_eval(step, NULL), 8);
    control_event_broadcast_keyboard(0, 'x');
    control_event_broadcast_keyboard(0, KEYBOARD_EVENT_UP);
    assert_double_equal(gen_eval(step, NULL), 8);
    gen_free(step);

    Gen *relative = gen_create(stepper_create('s', 100, .5, 0, 200, true));
    control_event_broadcast_keyboard(0, 's');
    control_event_broadcast_keyboard(0, KEYBOARD_EVENT_UP);
    assert_double_equal(gen_eval(relative, NULL), 150);
    control_event_broadcast_keyboard(0, KEYBOARD_EVENT_DOWN);
    assert_double_equal(gen_eval(relative, NULL), 100);
    gen_free(relative);
    func_free();
}
