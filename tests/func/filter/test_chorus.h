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
    func_free();
}
