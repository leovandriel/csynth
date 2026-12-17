#include "../../../../src/func/bank/percussion/percussion.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_percussion_rate(int rate)
{
    // Every drum should have a clear attack and fade to silence within a second.
    Func *drums[] = {bdrum(), kick_soft(), snare(), snare_tight(), snare_crisp(), snare_deep(), hihat()};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(drums));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(drums)];
    int peak[ARRAY_SIZE(drums)] = {0};
    for (int i = 0; i < rate; i++)
    {
        sampler_sample(sampler, 1, frame);
        for (size_t j = 0; j < ARRAY_SIZE(drums); j++)
        {
            int level = abs(frame[j]);
            if (i < rate / 100 && level > peak[j])
            {
                peak[j] = level;
            }
            if (i >= rate * .99)
            {
                assert_long_equal(level, 0);
            }
        }
    }
    for (size_t i = 0; i < ARRAY_SIZE(peak); i++)
    {
        assert(peak[i] > 100);
    }
    sampler_free(sampler);
    func_free();
}

void test_percussion(void)
{
    test_sample_rates(test_percussion_rate);
}
