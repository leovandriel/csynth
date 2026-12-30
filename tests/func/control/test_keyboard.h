#include "../../../src/func/control/keyboard.h"
#include "../../../src/func/control/trigger.h"
#include "../../../src/func/gen/param.h"
#include "../../util/test.h"

void test_keyboard(void)
{
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = .125;
    Gen *keys = gen_create(keyboard_create(12, trigger_create, param_create(EvalParamPitchTick)));
    control_event_broadcast_keyboard(0, 'q');
    assert_double_equal(gen_eval(keys, &eval), 0);
    control_event_broadcast_keyboard(0, 'z');
    assert_double_equal(gen_eval(keys, &eval), .125);
    // The comma key is one octave above z. Both voices should sound.
    control_event_broadcast_keyboard(0, ',');
    assert_double_equal(gen_eval(keys, &eval), .125 + .25);
    assert_double_equal(eval.params[EvalParamPitchTick], .125);
    gen_reset(keys);
    assert_double_equal(gen_eval(keys, &eval), 0);
    gen_free(keys);
    assert_long_equal(control_event_count(), 0);
    func_free();
}
