#include "../../../src/func/gen/field.h"
#include "../../util/test.h"

void test_field(void)
{
    double value = .25;
    Func *signal = field(&value);
    Gen *a = gen_create(signal);
    Gen *b = gen_create(signal);
    assert_double_equal(gen_eval(a, NULL), .25);
    value = -.75;
    gen_reset(a);
    assert_double_equal(gen_eval(a, NULL), -.75);
    assert_double_equal(gen_eval(b, NULL), -.75);
    gen_free(a);
    gen_free(b);
    logger_set_level(LoggerLevelMute);
    assert_null(field(NULL));
    func_free();
}
