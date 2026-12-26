#include "../../../src/func/comp/comps.h"
#include "../../util/test.h"

void test_choose(void)
{
    Func *notes = choose_seed(42, _(1), _(2), _(3));
    Gen *left = gen_create(notes);
    assert_not_null(left);
    Gen *right = gen_create(notes);
    assert_not_null(right);
    Gen *other = gen_create(choose(_(1), _(2), _(3)));
    assert_not_null(other);
    Gen *zero = gen_create(choose_seed(0, _(1), _(2), _(3)));
    assert_not_null(zero);
    bool different = false;
    bool seen[3] = {false};

    Random draws = random_create(42);
    // A reset before the first sample must not skip a draw.
    gen_reset(right);
    for (int i = 0; i < 32; i++)
    {
        double note = gen_eval(left, NULL);
        assert_double_equal(note, 1 + floor(3 * random_uniform(&draws)));
        assert(note == 1 || note == 2 || note == 3);
        seen[(size_t)note - 1] = true;
        assert_double_equal(gen_eval(left, NULL), note);
        gen_reset(left);
        assert_double_equal(gen_eval(right, NULL), note);
        gen_reset(right);
        gen_reset(right);

        double alternate = gen_eval(other, NULL);
        assert_double_equal(gen_eval(zero, NULL), alternate);
        different |= alternate != note;
        gen_reset(other);
        gen_reset(zero);
    }
    assert(seen[0] && seen[1] && seen[2]);
    assert(different);
    gen_free(left);
    gen_free(right);
    gen_free(other);
    gen_free(zero);

    // Hold the generator, not a sample of its output.
    Gen *single = gen_create(choose(sum(_(.25))));
    assert_not_null(single);
    assert_double_equal(gen_eval(single, NULL), 0);
    assert_double_equal(gen_eval(single, NULL), .25);
    gen_reset(single);
    assert_double_equal(gen_eval(single, NULL), 0);
    gen_free(single);

    Gen *empty = gen_create(choose());
    assert_double_equal(gen_eval(empty, NULL), 0);
    gen_free(empty);

    logger_set_level(LoggerLevelMute);
    assert_null(gen_create(choose(NULL, _(1))));
    func_free();
}
