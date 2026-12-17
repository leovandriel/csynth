#include "../../../src/func/bank/banks.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

static void test_banks_rate(int rate)
{
    // All families are playable through the bank header alone.
    Func *pitch = _(110);
    Func *voices[] = {bass_sub(pitch), piano_electric(pitch), kick_soft(), room(false)};
    Sampler *sampler = sampler_create(rate, ARRAY_ARGS(voices));
    assert_not_null(sampler);
    sample_t frame[ARRAY_SIZE(voices)];
    bool audible[ARRAY_SIZE(voices)] = {false};
    for (int i = 0; i < rate / 10; i++)
    {
        sampler_sample(sampler, 1, frame);
        for (size_t j = 0; j < ARRAY_SIZE(voices); j++)
        {
            audible[j] |= frame[j] != 0;
        }
    }
    for (size_t i = 0; i < ARRAY_SIZE(voices); i++)
    {
        assert(audible[i]);
    }
    sampler_free(sampler);
    func_free();
}

void test_banks(void)
{
    test_sample_rates(test_banks_rate);
}
