#include "../../../../src/func/bank/strings/guitar.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

// Both spellings of a voice must match, and the variation must sound different.
static void check_voices(int rate, Func *voice, Func *shorthand, Func *variation)
{
    Func *notes[] = {voice, shorthand, variation};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(notes));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(notes)];
    bool first = false, second = false, distinct = false;
    for (int i = 0; i < rate / 10; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[0], frame[1]);
        first |= frame[0] != 0;
        second |= frame[2] != 0;
        distinct |= frame[0] != frame[2];
    }
    assert(first && second && distinct);
    sampler_free(sampler);
}

static void test_guitar_rate(int rate)
{
    Func *pitch = _(220);
    check_voices(rate, guitar_soft(pitch, _(.5)), guitar_soft_(pitch, .5), guitar_pick(pitch));

    Func *root = _(110);
    check_voices(rate, guitar_power_chord(root, _(1.5), _(.5)),
                 guitar_power_chord_(root, 1.5, .5), guitar_power_chord_(root, 1.497, .5));
    func_free();
}

void test_guitar(void)
{
    test_sample_rates(test_guitar_rate);
}
