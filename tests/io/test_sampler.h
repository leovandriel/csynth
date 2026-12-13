#include "../../src/func/gen/const.h"
#include "../../src/func/gen/saw.h"
#include "../../src/io/sampler.h"
#include "../util/test.h"

void test_sampler(void)
{
    assert_long_equal(sampler_quantize(0), 0);
    assert_long_equal(sampler_quantize(1), 16384);
    assert_long_equal(sampler_quantize(3), INT16_MAX);
    assert_long_equal(sampler_quantize(-3), INT16_MIN);

    Func *inputs[] = {
        saw_create(const_create(0.1)),
        saw_create(const_create(0.2)),
    };
    Sampler *sampler = sampler_create(10, 2, inputs);
    sample_t buffer[8] = {0};
    sampler_sample(sampler, 4, buffer);
    assert_long_equal(buffer[0], 0);
    assert_long_equal(buffer[1], 0);
    assert_long_equal(buffer[2], 3276);
    assert_long_equal(buffer[3], 6553);
    assert_long_equal(buffer[4], 6553);
    assert_long_equal(buffer[5], 13107);
    assert_long_equal(buffer[6], 9830);
    assert_long_equal(buffer[7], -13107);

    // Splitting the same audio into uneven blocks must not restart either channel.
    Sampler *split = sampler_create(10, 2, inputs);
    sample_t chunks[9] = {0};
    chunks[8] = 123;
    sampler_sample(split, 1, chunks);
    sampler_sample(split, 0, chunks + 2);
    sampler_sample(split, 3, chunks + 2);
    for (size_t i = 0; i < ARRAY_SIZE(buffer); i++)
    {
        assert_long_equal(chunks[i], buffer[i]);
    }
    assert_long_equal(chunks[8], 123);
    assert_double_equal(split->eval.wall_time, .4);
    sampler_free(split);
    sampler_free(sampler);
    func_free();
}
