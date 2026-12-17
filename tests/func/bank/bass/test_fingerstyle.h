#include "../../../../src/func/bank/bass/bass.h"
#include "../../../../src/io/sampler.h"
#include "../../../util/test.h"

static void test_fingerstyle_rate(int rate)
{
    Func *pitch = _(110);
    Func *position = add_(.34, mul_(-.21, step_env_(.05)));
    Func *notes[] = {bass_fingerstyle(pitch), bass_fingerstyle_at_(pitch, .7, .13),
                     bass_fingerstyle_at(pitch, _(.7), position), bass_fingerstyle_at_(pitch, 0, .34)};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(notes));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(notes)];
    bool audible = false, distinct = false;
    for (int i = 0; i < rate / 10; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[3], 0);
        audible |= frame[0] != 0;
        distinct |= frame[0] != frame[1];
        // Moving the pluck changes the harmonic weights without restarting the note.
        if (i < rate / 20)
        {
            assert_long_equal(frame[2], frame[0]);
        }
        if (i > rate * .06)
        {
            assert_long_equal(frame[2], frame[1]);
        }
    }
    assert(audible && distinct);
    sampler_free(sampler);
    func_free();
}

void test_fingerstyle(void)
{
    test_sample_rates(test_fingerstyle_rate);
}
