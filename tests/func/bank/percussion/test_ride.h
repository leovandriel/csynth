#include "../../../../src/func/bank/percussion/percussion.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_ride_rate(int rate)
{
    Sampler *sampler = sampler_create(rate, ARGS_FUNC(ride_touch_(0), ride(), ride_touch_(.35)));
    double attack = 0, wash = 0;
    for (int i = 0; i < rate / 2; i++)
    {
        sample_t frame[3];
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], 0);
        assert(abs(frame[1] - 2 * frame[2]) <= 1);
        if (i < rate / 10)
        {
            attack += fabs((double)frame[1]);
        }
        if (i >= 4 * rate / 10)
        {
            wash += fabs((double)frame[1]);
        }
    }
    assert(attack > wash && wash > 0);
    sampler_free(sampler);
    func_free();
}

void test_ride(void)
{
    test_sample_rates(test_ride_rate);
}
