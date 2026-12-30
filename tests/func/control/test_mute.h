#include "../../../src/func/control/mute.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/saw.h"
#include "../../util/test.h"

void test_mute(void)
{
    Gen *gen = gen_create(mute_create(1, 0, saw_create(const_create(0.1))));
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 0.2000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 0.4000000000000000);
    control_event_broadcast_keyboard(0.0, 1);
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    control_event_broadcast_keyboard(0.0, 1);
    assert_double_equal(gen_eval(gen, NULL), -0.8000000000000000);
    assert_double_equal(gen_eval(gen, NULL), -0.6000000000000001);
    assert_double_equal(gen_eval(gen, NULL), -0.4000000000000001);
    gen_free(gen);
    // Removing the older listener rewires the newer one. A reset must
    // restore its initial mute state without restoring the stale link.
    Func *tone = mute_create(2, true, const_create(1));
    Gen *older = gen_create(tone);
    Gen *newer = gen_create(tone);
    control_event_broadcast_keyboard(1, 2);
    assert_double_equal(gen_eval(older, NULL), 1);
    assert_double_equal(gen_eval(newer, NULL), 1);
    gen_free(older);
    gen_reset(newer);
    assert_double_equal(gen_eval(newer, NULL), 0);
    assert_long_equal(control_event_count(), 1);
    control_event_broadcast_keyboard(2, 2);
    assert_double_equal(gen_eval(newer, NULL), 1);
    gen_free(newer);
    func_free();
    assert_long_equal(control_event_count(), 0);
}
