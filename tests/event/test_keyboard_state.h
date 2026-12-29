#include "../../src/event/keyboard_state.h"
#include "../util/test.h"

void test_keyboard_state(void)
{
    Keys keys = {0};
    keyboard_state_press(&keys, 127);
    keyboard_state_press(&keys, 127);
    keyboard_state_press(&keys, 128);
    keyboard_state_press(&keys, -1);
    assert_double_equal(keys.presses[127], 2);
}
