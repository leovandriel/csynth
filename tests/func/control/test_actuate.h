#include "../../../src/event/control_queue.h"
#include "../../../src/func/control/controls.h"
#include "../../util/test.h"

void test_actuate(void)
{
    Keys keys = {0}, other = {0};
    Func *age = add_(1, sum(_(1)));
    Gen *drum = gen_create(tap(&keys, 'm', age));
    Gen *silent = gen_create(tap(&other, 'm', age));
    Gen *gate = gen_create(mute(&keys, 'm', ONE));
    Gen *press = gen_create(actuate(&keys, 'm'));
    Eval eval = {0};
    control_queue_start();
    assert_double_equal(gen_eval(drum, &eval), 0);
    assert_double_equal(gen_eval(gate, &eval), 1);
    assert_double_equal(gen_eval(press, &eval), 0);
    assert_double_equal(gen_eval(drum, &eval), 1);
    assert_double_equal(gen_eval(silent, &eval), 0);
    assert_double_equal(gen_eval(gate, &eval), 0);
    gen_eval(press, &eval);
    assert_double_equal(gen_eval(drum, &eval), 2);
    assert_double_equal(gen_eval(gate, &eval), 0);
    gen_reset(press);
    gen_eval(press, &eval);
    assert_double_equal(gen_eval(drum, &eval), 1);
    assert_double_equal(gen_eval(gate, &eval), 1);
    control_queue_drain();
    assert_double_equal(keys.presses['m'], 2);
    control_queue_stop();
    gen_free(press);
    gen_free(gate);
    gen_free(silent);
    gen_free(drum);
    func_free();
}
