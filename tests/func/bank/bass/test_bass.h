#include "../../../../src/func/bank/bass/bass.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_bass_rate(int rate)
{
    Func *pitch = _(55);
    Func *notes[] = {bass_fingerstyle(pitch), bass_fingerstyle_at_(pitch, .7, .34),
                     bass_sub(pitch), bass_sub_color_(pitch, .72)};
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

void test_bass(void)
{
    test_sample_rates(test_bass_rate);
}
