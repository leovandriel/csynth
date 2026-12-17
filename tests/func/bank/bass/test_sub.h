#include "../../../../src/func/bank/bass/bass.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_sub_rate(int rate)
{
    Func *frequency = _(44);
    Func *pitch = add(frequency, decay_from_env_(.021, 112, 0));
    Func *pure = smooth_(0, .001, decay_(.76, sine(pitch)));
    Func *color = mul_(.72, step_env_(.05));
    Func *notes[] = {pure, bass_sub_color_(frequency, 0), bass_sub(frequency),
                     bass_sub_color(frequency, color)};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(notes));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(notes)];
    bool distinct = false;
    for (int i = 0; i < rate / 10; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], frame[1]);
        distinct |= frame[1] != frame[2];
        // Changing the color mid-note preserves the pitch and oscillator phase.
        if (i < rate / 20)
        {
            assert_long_equal(frame[3], frame[1]);
        }
        if (i > rate * .06)
        {
            assert_long_equal(frame[3], frame[2]);
        }
    }
    assert(distinct);
    sampler_free(sampler);
    func_free();
}

void test_sub(void)
{
    test_sample_rates(test_sub_rate);
}
