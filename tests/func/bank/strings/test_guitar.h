#include "../../../../src/func/bank/strings/guitar.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_guitar_rate(int rate)
{
    Func *pitch = _(220);
    Func *notes[] = {guitar_soft_(pitch, .5), guitar_soft(pitch, _(.5)), guitar_pick(pitch)};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(notes));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(notes)];
    bool soft = false, picked = false, distinct = false;
    for (int i = 0; i < rate / 10; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], frame[1]);
        soft |= frame[0] != 0;
        picked |= frame[2] != 0;
        distinct |= frame[0] != frame[2];
    }
    assert(soft && picked && distinct);
    sampler_free(sampler);
    func_free();
}

void test_guitar(void)
{
    test_sample_rates(test_guitar_rate);
}
