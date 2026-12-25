#include "../../../src/func/gen/gens.h"
#include "../../../src/func/gen/notes.h"
#include "../../util/test.h"

static void test_seeded_generators(void)
{
    Func *signals[] = {rand_seed_create(42), gauss_seed_create(42), pink_seed_create(42),
                       crack_seed_create(42, ONE), karplus_strong_seed_create(42, _(.2), _(.1))};
    Func *others[] = {rand_seed_create(43), gauss_seed_create(43), pink_seed_create(43),
                      crack_seed_create(43, ONE), karplus_strong_seed_create(43, _(.2), _(.1))};
    for (size_t i = 0; i < ARRAY_SIZE(signals); i++)
    {
        Gen *a = gen_create(signals[i]);
        Gen *b = gen_create(signals[i]);
        Gen *other = gen_create(others[i]);
        bool different = false;
        for (int j = 0; j < 32; j++)
        {
            double sample = gen_eval(a, NULL);
            assert(sample == gen_eval(b, NULL));
            different |= sample != gen_eval(other, NULL);
        }
        assert(different);
        gen_reset(a);
        gen_reset(b);
        assert(gen_eval(a, NULL) == gen_eval(b, NULL));
        gen_free(a);
        gen_free(b);
        gen_free(other);
    }
}

void test_gens(void)
{
    test_seeded_generators();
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
