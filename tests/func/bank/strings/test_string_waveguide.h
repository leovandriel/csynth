#include "../../../../src/func/bank/strings/string_waveguide.h"
#include "../../../../src/func/gen/const.h"
#include "../../../util/test.h"

void test_string_waveguide(void)
{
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
        {
            early += x * x;
        }
        if (i >= 43000)
        {
            late += x * x;
        }
    }
    assert(early > late && late > 0);
    gen_reset(a);
    for (int i = 0; i < 512; i++)
    {
        assert_double_equal(gen_eval(a, &eval), gen_eval(b, &eval));
    }
    gen_free(a);
    gen_free(b);
    func_free();
}
