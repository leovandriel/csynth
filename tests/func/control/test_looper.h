#include "../../../src/func/control/looper.h"
#include "../../../src/func/gen/field.h"
#include "../../../src/func/op/ops.h"
#include "../../util/test.h"

void test_looper(void)
{
    double gate = 0;
    Gen *loop = gen_create(looper_create(field(&gate), _(.25), sum(_(1))));
    assert_double_equal(gen_eval(loop, NULL), 0);
    gate = 1;
    // The live source was already playing. The take starts at position 1.
    assert_double_equal(gen_eval(loop, NULL), 1);
    assert_double_equal(gen_eval(loop, NULL), 2);
    gate = 0;
    double expected[] = {0, 0, 1, 2, 0, 0, 1};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(loop, NULL), expected[i]);
    }
    gate = .5;
    assert_double_equal(gen_eval(loop, NULL), 10);
    gate = 0;
    for (int i = 0; i < 3; i++)
    {
        assert_double_equal(gen_eval(loop, NULL), 0);
    }
    assert_double_equal(gen_eval(loop, NULL), 10);
    gen_reset(loop);
    for (int i = 0; i < 4; i++)
    {
        assert_double_equal(gen_eval(loop, NULL), 0);
    }
    gen_free(loop);
    Gen *empty = gen_create(looper_create(_(1), _(-.1), _(1)));
    assert_double_equal(gen_eval(empty, NULL), 0);
    gen_free(empty);
    func_free();
}
