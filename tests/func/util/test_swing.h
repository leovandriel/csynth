#include "../../../src/func/comp/comps.h"
#include "../../../src/func/effect/effects.h"
#include "../../../src/func/gen/impulse.h"
#include "../../../src/func/util/swing.h"
#include "../../util/test.h"

void test_swing(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = .125;
    eval.params[EvalParamPitchTick] = .25;
    eval.params[EvalParamSustainTick] = .5;

    // Four samples per beat. Only the second hit moves, from sample 2 to 3.
    func hits = loop_(.5, pattern_("..", .25, 0, impulse_create()));
    Gen *straight = gen_create(swing_(.5, .5, hits));
    Gen *swung = gen_create(swing_(.5, .75, hits));
    for (int i = 0; i < 35; i++)
    {
        assert_double_equal(gen_eval(straight, &eval), i % 2 == 0);
        assert_double_equal(gen_eval(swung, &eval), i % 4 == 0 || i % 4 == 3);
        assert_double_equal(eval.params[EvalParamTempoTick], .125);
    }
    gen_reset(swung);
    assert_double_equal(gen_eval(swung, &eval), 1);
    assert_double_equal(gen_eval(swung, &eval), 0);
    gen_free(straight);
    gen_free(swung);

    // A sample can straddle the offbeat or the end of a beat.
    eval.params[EvalParamTempoTick] = .375;
    Gen *clock = gen_create(swing_(1, .625, timer(EvalParamTempoTick)));
    double expected[] = {0, .3, 2.0 / 3, 1.1, 1.4, 11.0 / 6, 2.2};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(clock, &eval), expected[i]);
    }
    gen_reset(clock);
    assert_double_equal(gen_eval(clock, &eval), 0);
    assert_double_equal(gen_eval(clock, &eval), .3);
    gen_free(clock);

    func clocks = add(param(EvalParamPitchTick), param(EvalParamSustainTick));
    Gen *sound = gen_create(swing_(1, .6, clocks));
    assert_double_equal(gen_eval(sound, &eval), .75);
    gen_free(sound);

    logger_set_level(LoggerLevelMute);
    assert_null(swing_(0, .5, hits));
    assert_null(swing_(1, 0, hits));
    assert_null(swing_(1, 1, hits));
    assert_null(swing_(1, NAN, hits));
    assert_null(swing_(1, .5, NULL));
    func_free();
}
