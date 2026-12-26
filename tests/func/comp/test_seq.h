#include "../../../src/func/comp/comps.h"
#include "../../../src/func/comp/seq.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/impulse.h"
#include "../../util/test.h"

void test_seq_abs(void)
{
    Gen *gen = gen_create(seq_abs_create(ARGS_FUNC(const_create(0.1), const_create(0.0), const_create(1), const_create(0.2), const_create(-1), const_create(0.5), const_create(0))));
    assert_double_equal(gen_eval(gen, NULL), 1.0);
    assert_double_equal(gen_eval(gen, NULL), 1.0);
    assert_double_equal(gen_eval(gen, NULL), -1.0);
    assert_double_equal(gen_eval(gen, NULL), -1.0);
    assert_double_equal(gen_eval(gen, NULL), -1.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    gen_free(gen);
}

void test_seq_rel(void)
{
    Gen *gen = gen_create(seq_rel_create(ARGS_FUNC(const_create(0.1), const_create(1), const_create(0.2), const_create(-1), const_create(0.3))));
    assert_double_equal(gen_eval(gen, NULL), 1.0);
    assert_double_equal(gen_eval(gen, NULL), 1.0);
    assert_double_equal(gen_eval(gen, NULL), -1.0);
    assert_double_equal(gen_eval(gen, NULL), -1.0);
    assert_double_equal(gen_eval(gen, NULL), -1.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    assert_double_equal(gen_eval(gen, NULL), 0.0);
    gen_free(gen);
}

void test_seq_seq(void)
{
    // Equality with the threshold breaks the quiet interval.
    Func *first = seq_fix_create(ARGS_FUNC(_(1), _(.1), _(-.2), _(-.1), _(.1)));
    Gen *quiet = gen_create(seq_silence_create(.2, ARGS_FUNC(_(.5), first, _(1))));
    double expected[] = {.1, -.2, -.1, .1, 1};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(quiet, NULL), expected[i]);
    }
    gen_free(quiet);

    Gen *gen = gen_create(seq_seq_create(ARGS_FUNC(impulse_create(), impulse_create())));
    assert_double_equal(gen_eval(gen, NULL), 1.0000000000000000);
    for (size_t i = 0; i < 10; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    }
    assert_double_equal(gen_eval(gen, NULL), 1.0000000000000000);
    for (size_t i = 0; i < 10; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    }
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    gen_free(gen);
}

void test_seq_fix(void)
{
    Gen *gen = gen_create(seq_fix_create(ARGS_FUNC(const_create(0.5), const_create(1), const_create(-1))));
    assert_double_equal(gen_eval(gen, NULL), 1.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 1.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), -1.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), -1.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    assert_double_equal(gen_eval(gen, NULL), 0.0000000000000000);
    gen_free(gen);
}

void test_seq(void)
{
    Func *empty[] = {seq_abs(), seq_rel(), seq_fix_(.1), seq_seq(), seq_seq_create(0, NULL)};
    for (size_t i = 0; i < ARRAY_SIZE(empty); i++)
    {
        Gen *gen = gen_create(empty[i]);
        assert_double_equal(gen_eval(gen, NULL), 0);
        gen_free(gen);
    }

    Gen *reverse = gen_create(seq_fix_create(ARGS_FUNC(_(-2), _(1), _(2))));
    assert_double_equal(gen_eval(reverse, NULL), 1);
    assert_double_equal(gen_eval(reverse, NULL), 0);
    gen_free(reverse);

    logger_set_level(LoggerLevelMute);
    assert_null(seq_abs(_(0)));
    assert_null(seq_rel(_(1)));
    assert_null(seq_fix_create(0, NULL));
    test_seq_abs();
    test_seq_rel();
    test_seq_seq();
    test_seq_fix();
    func_free();
}
