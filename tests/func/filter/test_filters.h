#include "../../../src/func/filter/filters.h"
#include "../../util/test.h"

void test_filters(void)
{
    // A low-pass should preserve DC and a high-pass should reject it.
    Func *channels[] = {lpf_(1000, ONE), hpf_(1000, ONE), lowpass_(1000, .7, ONE), highpass_(1000, .7, ONE)};
    Sampler *sampler = sampler_create(44100, ARRAY_ARGS(channels));
    assert_not_null(sampler);
    sample_t buffer[256 * 4];
    sampler_sample(sampler, 256, buffer);
    for (size_t i = 240; i < 256; i++)
    {
        assert(abs(buffer[4 * i] - sampler_quantize(1)) <= 1);
        assert_long_equal(buffer[4 * i + 1], 0);
        assert(abs(buffer[4 * i + 2] - sampler_quantize(1)) <= 1);
        assert_long_equal(buffer[4 * i + 3], 0);
    }
    sampler_free(sampler);
    func_free();
}
