#include "../../../src/func/gen/gens.h"
#include "../../util/test.h"

// No fundamental. Exercise even and odd harmonics, negative weights and gaps.
static const double weights[] = {0, .75, 0, 0, -.25, 0};
static size_t weight_calls;

static double test_harmonics_weight(size_t n)
{
    weight_calls++;
    assert_long_equal(n, weight_calls);
    assert(n <= ARRAY_SIZE(weights));
    return weights[n - 1];
}

void test_harmonics(void)
{
    weight_calls = 0;
    Func *sound = harmonics_(440, ARRAY_SIZE(weights), test_harmonics_weight);
    assert_long_equal(weight_calls, ARRAY_SIZE(weights));
    Gen *a = gen_create(sound);
    Gen *b = gen_create(sound);

    // Drop the fifth harmonic, then bring it back in phase.
    double ticks[] = {.04, .04, .11, .1, .25, .04, -.03};
    Eval eval = {0};
    double phase = 0;
    for (size_t i = 0; i < ARRAY_SIZE(ticks); i++)
    {
        double tick = ticks[i];
        eval.params[EvalParamPitchTick] = tick / 440;
        double angle = 2 * M_PI * phase;
        double expected = fabs(tick) < .25 ? .75 * sin(2 * angle) : 0;
        if (fabs(tick) < .1)
        {
            expected -= .25 * sin(5 * angle);
        }
        assert(fabs(gen_eval(a, &eval) - expected) < 1e-12);
        phase += tick;
    }
    gen_reset(a);
    for (int i = 0; i < 32; i++)
    {
        assert_double_equal(gen_eval(a, &eval), gen_eval(b, &eval));
    }
    gen_free(a);
    gen_free(b);

    Gen *empty = gen_create(harmonics_create(_(.1), 0, test_harmonics_weight));
    assert_double_equal(gen_eval(empty, NULL), 0);
    gen_free(empty);
    assert_long_equal(weight_calls, ARRAY_SIZE(weights));
    func_free();
}
