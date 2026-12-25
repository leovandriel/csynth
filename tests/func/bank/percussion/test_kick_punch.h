#include "../../../../src/func/bank/percussion/percussion.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_punch_rate(int rate)
{
    Func *hits[] = {kick_punch_touch_(0), kick_punch_touch_(.35), kick_punch(), kick_punch_touch_(1)};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(hits));
    sample_t frame[ARRAY_SIZE(hits)];
    double energy[ARRAY_SIZE(hits)] = {0};
    for (int i = 0; i < rate / 3; i++)
    {
        sampler_sample(sampler, 1, frame);
        for (size_t j = 0; j < ARRAY_SIZE(hits); j++)
        {
            energy[j] += (double)frame[j] * frame[j];
            if (i >= rate / 4)
            {
                assert_long_equal(frame[j], 0);
            }
        }
    }
    assert(energy[0] == 0 && energy[1] > 0 && energy[1] < energy[2] && energy[2] < energy[3]);
    sampler_free(sampler);
    func_free();
}

void test_kick_punch(void)
{
    test_sample_rates(test_punch_rate);
}
