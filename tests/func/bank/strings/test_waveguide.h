#include "../../../../src/func/bank/strings/waveguide.h"
#include "../../../util/test.h"

void test_waveguide(void)
{
    // Moving the pickup to either end silences the output while the string rings on.
    StringWaveguide ringing = {0};
    string_waveguide_excite(&ringing, .16, 1);
    StringWaveguide muted = ringing;
    for (int i = 0; i < 350; i++)
    {
        string_waveguide_next(&ringing, 440, .01, .2);
        assert_double_equal(string_waveguide_next(&muted, 440, .01, i < 175 ? 0 : 1), 0);
    }
    for (int i = 0; i < 100; i++)
    {
        assert_double_equal(string_waveguide_next(&muted, 440, .01, .2), string_waveguide_next(&ringing, 440, .01, .2));
    }

    Func *voice = string_waveguide(_(440), .16, _(.08));
    Gen *a = gen_create(voice), *b = gen_create(voice);
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1. / 44000;
    double early = 0, late = 0;
    for (int i = 0; i < 44000; i++)
    {
        double x = gen_eval(a, &eval);
        assert(isfinite(x));
        if (i < 1000)
            early += x * x;
        if (i >= 43000)
            late += x * x;
    }
    assert(early > late && late > 0);
    gen_reset(a);
    for (int i = 0; i < 512; i++)
        assert_double_equal(gen_eval(a, &eval), gen_eval(b, &eval));
    gen_free(a);
    gen_free(b);
    func_free();
}
