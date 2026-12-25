#include "../../../../src/func/bank/percussion/percussion.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_hihat_rate(int rate)
{
    Func *hits[] = {hihat_closed_touch_(0), hihat_closed(), hihat_open(), hihat_open_touch_(.35)};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(hits));
    sample_t frame[ARRAY_SIZE(hits)];
    double attack[ARRAY_SIZE(hits)] = {0}, tail[ARRAY_SIZE(hits)] = {0};
    for (int i = 0; i < rate / 2; i++)
    {
        sampler_sample(sampler, 1, frame);
        for (size_t j = 0; j < ARRAY_SIZE(hits); j++)
        {
            double power = (double)frame[j] * frame[j];
            if (i < rate / 100)
            {
                attack[j] += power;
            }
            if (i > rate / 10)
            {
                tail[j] += power;
            }
        }
    }
    assert(attack[0] == 0 && tail[0] == 0);
    assert(attack[1] > 0 && attack[2] > attack[3] && attack[3] > 0);
    assert(tail[2] > 100 * tail[1]);
    sampler_free(sampler);
    func_free();
}

void test_hihat(void)
{
    test_sample_rates(test_hihat_rate);
}
