#include "../../../../src/func/bank/piano/piano.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_piano_rate(int rate)
{
    Func *pitch = _(330);
    Func *notes[] = {piano_electric_touch_(pitch, .4), piano_electric_touch(pitch, _(.4)),
                     piano_electric(pitch), piano_electric_touch_(pitch, .7)};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(notes));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(notes)];
    for (int i = 0; i < rate / 10; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], frame[1]);
        assert_long_equal(frame[2], frame[3]);
    }
    sampler_free(sampler);
    func_free();
}

void test_piano(void)
{
    test_sample_rates(test_piano_rate);
}
