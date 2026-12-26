#include "../../../src/func/effect/reverb.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/saw.h"
#include "../../util/test.h"

void test_reverb(void)
{
    Gen *gen = gen_create(reverb_create(const_create(0.2), const_create(0.5), saw_create(const_create(0.1))));
    assert_double_equal(gen_eval(gen, NULL), 0.00);
    assert_double_equal(gen_eval(gen, NULL), 0.20);
    assert_double_equal(gen_eval(gen, NULL), 0.40);
    assert_double_equal(gen_eval(gen, NULL), 0.60);
    assert_double_equal(gen_eval(gen, NULL), 0.80);
    assert_double_equal(gen_eval(gen, NULL), 1.00);
    assert_double_equal(gen_eval(gen, NULL), -0.70);
    assert_double_equal(gen_eval(gen, NULL), -0.40);
    assert_double_equal(gen_eval(gen, NULL), -0.10);
    assert_double_equal(gen_eval(gen, NULL), 0.20);
    assert_double_equal(gen_eval(gen, NULL), 0.50);
    assert_double_equal(gen_eval(gen, NULL), -0.15);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, NULL), 0);
    assert_double_equal(gen_eval(gen, NULL), .2);
    gen_free(gen);
    Gen *empty = gen_create(reverb_create(_(-.1), _(.5), _(.25)));
    assert_double_equal(gen_eval(empty, NULL), .25);
    gen_free(empty);
    func_free();
}
