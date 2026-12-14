#include "../../../src/func/gen/gens.h"
#include "../../../src/func/gen/notes.h"
#include "../../util/test.h"

void test_gens(void)
{
    // Check the pitch in Hz after sampling, including across compute ticks.
    size_t rates[] = {44100, 48000};
    for (size_t i = 0; i < ARRAY_SIZE(rates); i++)
    {
        Sampler *sampler = sampler_create(rates[i], ARGS_FUNC(sine(A4)));
        assert_not_null(sampler);
        sample_t buffer[4800];
        sampler_sample(sampler, rates[i] / 10, buffer);
        for (size_t j = 0; j < rates[i] / 10; j++)
        {
            double expected = sin(2 * M_PI * 440 * (double)j / (double)rates[i]);
            assert(abs(buffer[j] - sampler_quantize(expected)) <= 1);
        }
        sampler_free(sampler);
    }
    func_free();
}
