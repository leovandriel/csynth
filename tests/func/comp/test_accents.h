#include "../../../src/func/comp/comps.h"
#include "../../../src/func/time/times.h"
#include "../../util/test.h"

static Func *strike(Func *touch)
{
    return add(mul(touch, touch), sum(_(1)));
}

void test_accents(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = .125;
    Gen *gen = gen_create(tempo_(2, accents_(" 3 9", .5, strike)));
    // Two samples per step. A rest leaves the counter running until the next hit.
    double expected[] = {0, 0, 1. / 9, 1 + 1. / 9, 2 + 1. / 9, 3 + 1. / 9, 1, 2};
    for (int pass = 0; pass < 2; pass++)
    {
        for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
        {
            assert_double_equal(gen_eval(gen, &eval), expected[i]);
        }
        gen_reset(gen);
    }
    gen_free(gen);
    Gen *rest = gen_create(accents_("   ", .5, strike));
    assert_double_equal(gen_eval(rest, &eval), 0);
    gen_free(rest);

    logger_set_level(LoggerLevelMute);
    assert_null(accents_("0", .5, strike));
    assert_null(accents_("x", .5, strike));
    assert_null(accents_("1", .5, NULL));
    assert_null(accents_create(NULL, _(1), strike));
    func_free();
}
