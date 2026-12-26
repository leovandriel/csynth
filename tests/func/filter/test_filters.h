#include "../../../src/func/filter/filters.h"
#include "../../util/test.h"

void test_filters(void)
{
    // The burst uses the same noise and filter as a sustained band.
    Func *burst = damped_noise_band_(1400, .8, .012);
    Gen *hit = gen_create(burst);
    Gen *band = gen_create(noise_band_(1400, .8));
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamPitchTick] = 1.0 / 48000;
    for (int i = 0; i < 1024; i++)
    {
        double gain = exp(-i / (48000 * .012));
        double expected = gain * gen_eval(band, &eval);
        assert_double_range(gen_eval(hit, &eval), expected - 1e-12, expected + 1e-12);
    }
    gen_free(hit);
    gen_free(band);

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
