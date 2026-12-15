#include "../../../src/func/comp/comps.h"
#include "../../../src/func/effect/convolve_direct.h"
#include "../../../src/func/gen/impulse.h"
#include "../../../src/func/op/sum.h"
#include "../../util/test.h"

void test_convolve_direct(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = 1;

    // Two copies overlap, then the delayed copy rings out on its own.
    // The fourth response sample lies beyond the capture window.
    Func *response = seq_fix_(1, _(1), _(0), _(-.5), _(99));
    Func *input = seq_fix_(1, _(2), _(3), _(4), _(5));
    Gen *gen = gen_create(convolve_direct_create(3, response, input));
    double expected[] = {2, 3, 3, 3.5, -2, -2.5, 0, 0};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(gen, &eval), expected[i]);
    }
    gen_free(gen);

    // An impulse reproduces the response. A reset can select a new one,
    // and must discard the first one's tail even in mid-capture.
    Func *responses = cycle(_(1), seq_fix_(1, _(0), _(2), _(3)));
    gen = gen_create(convolve_direct_create(3, responses, impulse_create()));
    assert_double_equal(gen_eval(gen, &eval), 1);
    assert_double_equal(gen_eval(gen, &eval), 1);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, &eval), 0);
    assert_double_equal(gen_eval(gen, &eval), 2);
    assert_double_equal(gen_eval(gen, &eval), 3);
    assert_double_equal(gen_eval(gen, &eval), 0);
    gen_free(gen);

    // A single unit tap passes each input sample exactly once.
    gen = gen_create(convolve_direct_create(1, impulse_create(), sum(_(1))));
    for (int i = 0; i < 8; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), i);
    }
    gen_free(gen);

    logger_set_level(LoggerLevelMute);
    assert_null(convolve_direct_create(0, response, input));
    assert_null(convolve_direct_create(SIZE_MAX, response, input));
    assert_null(convolve_direct_create(1, NULL, input));
    assert_null(convolve_direct_create(1, response, NULL));
    func_free();
}
