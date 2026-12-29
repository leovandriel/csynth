#include "../../../src/func/gen/field.h"
#include "../../../src/func/time/times.h"
#include "../../util/test.h"

void test_restart(void)
{
    double hit = 0;
    Func *age = add_(1, sum(_(1)));
    Gen *gen = gen_create(restart(field(&hit), age));
    assert_double_equal(gen_eval(gen, NULL), 0);
    hit = .25;
    assert_double_equal(gen_eval(gen, NULL), 1);
    assert_double_equal(gen_eval(gen, NULL), 1);
    hit = -1;
    assert_double_equal(gen_eval(gen, NULL), 2);
    hit = 0;
    assert_double_equal(gen_eval(gen, NULL), 3);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, NULL), 0);
    gen_free(gen);

    // A sampled counter advances once per hit, including consecutive hits.
    gen = gen_create(restart(field(&hit), sample(age)));
    assert_double_equal(gen_eval(gen, NULL), 0);
    hit = 1;
    assert_double_equal(gen_eval(gen, NULL), 1);
    assert_double_equal(gen_eval(gen, NULL), 2);
    hit = 0;
    assert_double_equal(gen_eval(gen, NULL), 2);
    gen_free(gen);
    func_free();
}
