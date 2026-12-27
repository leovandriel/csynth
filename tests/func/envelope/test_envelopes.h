#include "../../../src/func/envelope/envelopes.h"
#include "../../util/test.h"

void test_envelopes(void)
{
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = .125;
    Gen *slide = gen_create(glide_(.125, .625, _(8), _(0)));
    double pitches[] = {8, 8, 6.75, 4, 1.25, 0, 0};
    for (size_t i = 0; i < ARRAY_SIZE(pitches); i++)
    {
        assert_double_equal(gen_eval(slide, &eval), pitches[i]);
    }
    gen_free(slide);

    Gen *faded = gen_create(fade_out_(.625, .25, fade_in_(.25, _(.5))));
    double gains[] = {0, .25, .5, .5, .25, 0, 0};
    for (size_t i = 0; i < ARRAY_SIZE(gains); i++)
    {
        assert_double_equal(gen_eval(faded, &eval), gains[i]);
    }
    gen_reset(faded);
    assert_double_equal(gen_eval(faded, &eval), 0);
    gen_free(faded);

    Gen *cut = gen_create(fade_out_(.125, 0, ONE));
    assert_double_equal(gen_eval(cut, &eval), 1);
    assert_double_equal(gen_eval(cut, &eval), 0);
    gen_free(cut);

    Gen *gate = gen_create(rect_(.25, .5, _(.75)));
    double expected[] = {0, 0, .75, .75, .75, 0};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(gate, &eval), expected[i]);
    }
    gen_free(gate);

    Gen *note = gen_create(adsr_(.25, .25, .5, .25, 1, _(.5)));
    double levels[] = {0, .25, .5, .375, .25, .25, .25, .125, 0, 0};
    for (size_t i = 0; i < ARRAY_SIZE(levels); i++)
    {
        assert_double_equal(gen_eval(note, &eval), levels[i]);
    }
    gen_reset(note);
    assert_double_equal(gen_eval(note, &eval), 0);
    assert_double_equal(gen_eval(note, &eval), .25);
    gen_free(note);
    func_free();
}
