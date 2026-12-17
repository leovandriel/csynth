#include "../../../../src/func/bank/piano/electric.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_electric_rate(int rate)
{
    Func *pitch = _(330);
    Func *notes[] = {electric_create(pitch, _(.4)), electric_create(pitch, _(.7)),
                     electric_create(pitch, _(1)), electric_create(pitch, _(0))};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(notes));
    assert_not_null(sampler);
    double energy[3] = {0}, change[3] = {0};
    sample_t frame[ARRAY_SIZE(notes)], last[3] = {0};
    for (int i = 0; i < rate / 10; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[3], 0);
        for (size_t j = 0; j < 3; j++)
        {
            double delta = frame[j] - last[j];
            energy[j] += (double)frame[j] * frame[j];
            change[j] += delta * delta;
            last[j] = frame[j];
        }
    }
    assert(energy[0] > 0 && energy[0] < energy[1] && energy[1] < energy[2]);
    // A brighter attack has more rapid changes even after matching levels.
    assert(change[2] / energy[2] > change[0] / energy[0]);
    sampler_free(sampler);
    func_free();
}

void test_electric(void)
{
    test_sample_rates(test_electric_rate);
}
