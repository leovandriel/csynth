#include "../../../../src/func/bank/strings/electric_string.h"
#include "../../../util/test.h"

static void test_electric_string_rate(int rate)
{
    // Change pitch between compute ticks. Keep the phase of the ringing string.
    double tick = 1.0 / rate;
    Func *pitch = add_(220, mul_(110, step_env_(6.5 * tick)));
    Func *note = partials_at(pitch, ELECTRIC_STRING_PARTIALS, electric_string_shape, _(.2), _(.15));
    Gen *gen = gen_create(note);
    Eval eval = {0};
    eval.params[EvalParamPitchTick] = tick;
    eval.params[EvalParamSustainTick] = tick * .5;
    for (int pass = 0; pass < 2; pass++)
    {
        double cycles = 0;
        for (int i = 0; i < 16; i++)
        {
            double frequency = i < 7 ? 220 : 330;
            double age = i * tick * .5;
            // Tuning follows accumulated pitch. Only damping follows sustain.
            double expected = 0;
            for (int n = 1; n <= 12; n++)
            {
                double weight = sin(n * PI * .2) * sin(n * PI * .15) / pow(n, 1.10);
                double angle = (2 * PI * n + .00012 * n * n * n) * cycles;
                expected += weight * exp(-age * (.51 + .054 * n * n)) * cos(angle);
            }
            assert_double_range(gen_eval(gen, &eval), expected - 1e-12, expected + 1e-12);
            cycles += frequency * tick;
        }
        gen_reset(gen);
    }
    gen_free(gen);
    func_free();
}

void test_electric_string(void)
{
    test_sample_rates(test_electric_string_rate);
    // A pluck at the midpoint leaves the even harmonics silent.
    Partial parts[ELECTRIC_STRING_PARTIALS];
    electric_string_shape(ARRAY_ARGS(parts), ARGS_TYPE(double, .5, .25));
    assert(fabs(parts[0].gain - sin(PI * .25)) < 1e-12);
    assert_double_equal(parts[1].gain, 0);
}
