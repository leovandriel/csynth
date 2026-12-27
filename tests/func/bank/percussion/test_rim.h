#include "../../../../src/func/bank/percussion/percussion.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_rim_rate(int rate)
{
    Sampler *sampler = sampler_create(rate, ARGS_FUNC(rim_touch_(0), rim(), rim_touch_(1)));
    int attack = 0;
    for (int i = 0; i < rate; i++)
    {
        sample_t frame[3];
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], 0);
        assert(fabs(frame[1] - .7 * frame[2]) <= 1);
        if (i < rate / 100 && abs(frame[1]) > attack)
        {
            attack = abs(frame[1]);
        }
        if (i >= rate * .9)
        {
            assert_long_equal(frame[2], 0);
        }
    }
    assert(attack > 100);
    sampler_free(sampler);

    // Tuning moves the resonances while the edge keeps the same noise.
    sampler = sampler_create(rate, ARGS_FUNC(rim_wood(_(436)), rim_wood_(436), rim_wood_(518)));
    bool distinct = false;
    for (int i = 0; i < rate / 10; i++)
    {
        sample_t frame[3];
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], frame[1]);
        distinct |= frame[0] != frame[2];
    }
    assert(distinct);
    sampler_free(sampler);
    func_free();
}

void test_rim(void)
{
    test_sample_rates(test_rim_rate);
}
