#include "../../../../src/func/bank/bass/bass.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_reese_rate(int rate)
{
    Func *voices[] = {bass_reese_(_(110), 180), bass_reese(_(110), _(1400))};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(voices));
    // Start between compute ticks so a saw wraps just before the first filter update.
    int wrap = (int)(rate / (2 * 110 * 1.013)) + 1;
    double brightness[2] = {0}, last[2] = {0};
    for (int i = 0; i < rate / 2; i++)
    {
        sampler_eval_next(&sampler->eval);
        if (i <= wrap + 1)
        {
            sampler->eval.compute_flag = i == wrap + 1;
        }
        for (size_t j = 0; j < ARRAY_SIZE(voices); j++)
        {
            double sample = gen_eval(sampler->channels[j]->gen, &sampler->eval);
            assert_double_range(sample, -2, 2);
            double change = sample - last[j];
            brightness[j] += change * change;
            last[j] = sample;
        }
    }
    assert(brightness[0] > 0 && brightness[1] > brightness[0]);
    sampler_free(sampler);
    func_free();
}

void test_reese(void)
{
    test_sample_rates(test_reese_rate);
}
