#include "../../../src/func/filter/chorus.h"
#include "../../../src/func/gen/const.h"
#include "../../../src/func/gen/impulse.h"
#include "../../util/test.h"

void test_chorus(void)
{
    // A four-sample buffer puts the unmodulated tap two samples behind.
    for (int modulation = -1; modulation <= 1; modulation++)
    {
        Gen *gen = gen_create(chorus_create(_(.125), _(modulation), _(.5), _(.125), impulse_create()));
        // Reset while the impulse is still in the delay line.
        assert_double_equal(gen_eval(gen, NULL), .5);
        gen_reset(gen);
        for (int i = 0; i < 10; i++)
        {
            double expected = i == 0 || i == 2 + modulation ? .5 : 0;
            assert_double_equal(gen_eval(gen, NULL), expected);
        }
        gen_free(gen);
    }
    // Taps at -1 and 5 wrap to 3 and 1 in the same four-sample buffer.
    for (int direction = -1; direction <= 1; direction += 2)
    {
        Gen *gen = gen_create(chorus_create(_(.125), _(direction), _(.5), _(.375), impulse_create()));
        for (int i = 0; i <= 4; i++)
        {
            assert_double_equal(gen_eval(gen, NULL), i == 0 || i == 2 - direction ? .5 : 0);
        }
        gen_free(gen);
    }
    Gen *empty = gen_create(chorus_create(_(0), _(1), _(.5), _(.1), _(.25)));
    assert_double_equal(gen_eval(empty, NULL), .25);
    gen_free(empty);
    func_free();
}
