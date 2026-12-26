#include "../../src/func/gen/const.h"
#include "../../src/func/gen/saw.h"
#include "../../src/io/sampler.h"
#include "../util/test.h"

void test_sampler(void)
{
    assert_long_equal(sampler_quantize(NAN), 0);
    assert_long_equal(sampler_quantize(INFINITY), 0);
    assert_long_equal(sampler_quantize(-INFINITY), 0);
    assert_long_equal(sampler_quantize(0), 0);
    assert_long_equal(sampler_quantize(1), INT16_MAX);
    // Every signed PCM value should survive a trip through a signal.
    for (int i = INT16_MIN; i <= INT16_MAX; i++)
    {
        assert_long_equal(sampler_quantize((double)i / 0x8000), i);
    }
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
    assert_long_equal(buffer[2], 6553);
    assert_long_equal(buffer[3], 13107);
    assert_long_equal(buffer[4], 13107);
    assert_long_equal(buffer[5], 26214);
    assert_long_equal(buffer[6], 19660);
    assert_long_equal(buffer[7], -26214);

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
