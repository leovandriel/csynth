#include "../../../src/func/bank/piano.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

void test_piano(void)
{
    Func *pitch = _(330);
    Func *notes[] = {piano_electric_touch_(pitch, .4), piano_electric(pitch),
                     piano_electric_touch_(pitch, 1), piano_electric_touch_(pitch, 0),
                     piano_electric_touch(pitch, _(.4)), piano_electric_touch_(pitch, .7)};
    Sampler *sampler = sampler_create(44100, ARRAY_ARGS(notes));
    assert_not_null(sampler);
    double energy[3] = {0}, change[3] = {0};
    sample_t frame[ARRAY_SIZE(notes)], last[3] = {0};
    for (int i = 0; i < 4410; i++)
    {
        sampler_sample(sampler, 1, frame);
        assert_long_equal(frame[3], 0);
        assert_long_equal(frame[0], frame[4]);
        assert_long_equal(frame[1], frame[5]);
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
