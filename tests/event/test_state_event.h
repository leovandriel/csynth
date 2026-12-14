#include "../../src/event/state_event.h"
#include "../../src/func/control/mute.h"
#include "../../src/func/gen/const.h"
#include "../util/test.h"

static int test_state_calls;

static void test_state_capture(StateEvent *event, __U void *context)
{
    assert_long_equal(event->key_type, StateEventKeyTypeControl);
    const ControlEventKey *key = event->key;
    assert_long_equal(key->keyboard, 'm');
    assert_long_equal(event->value_type, StateEventValueTypeBoolInv);
    assert_double_equal(event->time, test_state_calls == 0 ? 0 : .5);
    assert_long_equal(*(const bool *)event->value, test_state_calls != 0);
    test_state_calls++;
}

void test_state_event(void)
{
    StateEventContext listener = {.handle_event = test_state_capture};
    assert_long_equal(state_event_add(&listener), csErrorNone);
    Gen *gen = gen_create(mute_create('m', false, const_create(1)));
    assert_long_equal(test_state_calls, 1);
    control_event_broadcast_keyboard(.25, 'x');
    control_event_broadcast_keyboard(.5, 'm');
    assert_long_equal(test_state_calls, 2);
    assert_long_equal(state_event_remove(&listener), csErrorNone);
    control_event_broadcast_keyboard(.75, 'm');
    assert_long_equal(test_state_calls, 2);
    gen_free(gen);
    func_free();
}
