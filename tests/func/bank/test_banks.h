#include "../../../src/func/bank/banks.h"
#include "../../util/test.h"

void test_banks(void)
{
    // Each drum should have a clear attack and decay to silence within a second.
    Func *drums[] = {bdrum(), snare(), hihat()};
    Sampler *sampler = sampler_create(44100, ARRAY_ARGS(drums));
    assert_not_null(sampler);
    sample_t block[441 * 3];
    int peak[3] = {0};
    for (int i = 0; i < 100; i++)
    {
        sampler_sample(sampler, 441, block);
        for (size_t j = 0; j < ARRAY_SIZE(block); j++)
        {
            int level = abs(block[j]);
            if (i == 0 && level > peak[j % 3])
            {
                peak[j % 3] = level;
            }
            if (i == 99)
            {
                assert_long_equal(level, 0);
            }
        }
    }
    for (size_t i = 0; i < ARRAY_SIZE(peak); i++)
    {
        assert(peak[i] > 100);
    }
    sampler_free(sampler);
    func_free();
}
