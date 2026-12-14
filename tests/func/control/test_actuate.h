#include "../../../src/func/control/actuate.h"
#include "../../../src/func/control/mute.h"
#include "../../../src/func/gen/const.h"
#include "../../util/test.h"

void test_actuate(void)
{
    Gen *gate = gen_create(mute_create('m', false, const_(1)));
    Gen *press = gen_create(actuate_create('m'));
    Eval eval = {0};
    assert_double_equal(gen_eval(gate, &eval), 1);
    assert_double_equal(gen_eval(press, &eval), 0);
    assert_double_equal(gen_eval(gate, &eval), 0);
    gen_eval(press, &eval);
    assert_double_equal(gen_eval(gate, &eval), 0);
    gen_reset(press);
    gen_eval(press, &eval);
    assert_double_equal(gen_eval(gate, &eval), 1);
    gen_free(press);
    gen_free(gate);
    func_free();
}
