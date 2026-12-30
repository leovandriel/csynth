#include "../../../src/func/control/selector.h"
#include "../../../src/func/gen/const.h"
#include "../../util/test.h"

void test_selector(void)
{
    Gen *empty = gen_create(selector_create(' ', 0, NULL));
    assert_double_equal(gen_eval(empty, NULL), 0);
    assert_long_equal(control_event_count(), 0);
    gen_free(empty);

    Gen *gen = gen_create(selector_create(' ', ARGS_FUNC(const_(220), const_(440), const_(880))));
    control_event_broadcast_keyboard(0, 'x');
    assert_double_equal(gen_eval(gen, NULL), 220);
    control_event_broadcast_keyboard(0, ' ');
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, NULL), 440);
    control_event_broadcast_keyboard(0, ' ');
    assert_double_equal(gen_eval(gen, NULL), 880);
    control_event_broadcast_keyboard(0, ' ');
    assert_double_equal(gen_eval(gen, NULL), 220);
    gen_free(gen);
    func_free();
}
