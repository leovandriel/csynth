#include "../../../../src/func/bank/percussion/percussion.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_kick_soft_rate(int rate)
{
    Func *hits[] = {kick_soft_touch_(0), kick_soft_touch_(.4), kick_soft(),
                    kick_soft_touch_(1), kick_soft_touch(_(.7))};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(hits));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(hits)];
    double energy[3] = {0};
    for (int i = 0; i < rate; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], 0);
        assert_long_equal(frame[2], frame[4]);
        for (size_t j = 0; j < 3; j++)
        {
            double sample = frame[j + 1];
            energy[j] += sample * sample;
            if (i > rate * .99)
            {
                assert_long_equal(frame[j + 1], 0);
            }
        }
    }
    assert(energy[0] > 0 && energy[0] < energy[1] && energy[1] < energy[2]);
    sampler_free(sampler);
    func_free();
}

void test_kick_soft(void)
{
    test_sample_rates(test_kick_soft_rate);
}
