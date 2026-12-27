#include "../../../../../src/func/bank/percussion/snare/snare.h"
#include "../../../../../src/io/sampler.h"
#include "../../../../util/test.h"

static double test_snare_tail(int rate, Func *drum, Func *(*touch)(Func *), Func *(*fixed)(double))
{
    Func *hits[] = {fixed(0), fixed(.4), drum, fixed(1), touch(_(.7))};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(hits));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(hits)];
    double energy[3] = {0}, tail[3] = {0};
    for (int i = 0; i < rate / 4; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], 0);
        assert_long_equal(frame[2], frame[4]);
        for (size_t j = 0; j < 3; j++)
        {
            double sample = frame[j + 1];
            energy[j] += sample * sample;
            if (i >= rate / 10)
            {
                tail[j] += sample * sample;
            }
        }
    }
    assert(energy[0] > 0 && energy[0] < energy[1] && energy[1] < energy[2]);
    sampler_free(sampler);
    return tail[1] / energy[1];
}

static void test_snare_rate(int rate)
{
    // Compare how much of each hit remains after the first 100 ms.
    double tight = test_snare_tail(rate, snare_tight(), snare_tight_touch, snare_tight_touch_);
    double crisp = test_snare_tail(rate, snare_crisp(), snare_crisp_touch, snare_crisp_touch_);
    double deep = test_snare_tail(rate, snare_deep(), snare_deep_touch, snare_deep_touch_);
    double palm = test_snare_tail(rate, snare_palm(), snare_palm_touch, snare_palm_touch_);
    assert(tight < crisp && crisp < deep);
    assert(palm > 0 && palm < deep);
    func_free();
}

void test_snare(void)
{
    test_sample_rates(test_snare_rate);
}
