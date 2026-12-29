#include "../../../src/func/gen/field.h"
#include "../../../src/func/time/changed.h"
#include "../../util/test.h"

void test_changed(void)
{
    double value = 0;
    Func *change = changed(field(&value));
    Gen *a = gen_create(change);
    Gen *b = gen_create(change);
    assert_double_equal(gen_eval(a, NULL), 0);
    value = 1;
    assert_double_equal(gen_eval(a, NULL), 1);
    assert_double_equal(gen_eval(a, NULL), 0);
    assert_double_equal(gen_eval(b, NULL), 1);
    value = -1;
    assert_double_equal(gen_eval(a, NULL), 1);
    gen_reset(a);
    assert_double_equal(gen_eval(a, NULL), 1);
    value = 0;
    assert_double_equal(gen_eval(a, NULL), 1);
    assert_double_equal(gen_eval(a, NULL), 0);
    gen_free(a);
    gen_free(b);
    func_free();
}
