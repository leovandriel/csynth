#include "../../../src/func/comp/comps.h"
#include "../../../src/func/effect/effects.h"
#include "../../../src/func/gen/impulse.h"
#include "../../../src/func/gen/uniform.h"
#include "../../util/test.h"

// Check every sample against the textbook sum, including wraparound,
// gaps between dense blocks, a partial last block and a reset mid-block.
void test_convolve_hybrid(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = 1;
    enum
    {
        block = 256,
        length = 5 * block + 17,
        frames = 3 * length
    };
    Func *response = seq_fix_(block, impulse_create(), _(0), uniform_create(),
                              impulse_create(), uniform_create(), _(-.25));
    Func *input = uniform_create();
    Gen *h = gen_create(response);
    Gen *x = gen_create(input);
    Gen *versions[] = {
        gen_create(convolve_direct(length, response, input)),
        gen_create(convolve(length, response, input)),
        gen_create(convolve_fft(length, response, input)),
        gen_create(convolve_hybrid_create(length, 64, response, input)),
        gen_create(convolve_hybrid_create(length, 128, response, input)),
        gen_create(convolve_hybrid_create(length, 512, response, input)),
    };
    double gains[length], samples[frames];
    for (size_t i = 0; i < length; i++)
    {
        gains[i] = gen_eval(h, &eval);
    }
    for (size_t k = 0; k < ARRAY_SIZE(versions); k++)
    {
        for (size_t i = 0; i < length - block; i++)
        {
            gen_eval(versions[k], &eval);
        }
        gen_reset(versions[k]);
    }
    for (size_t i = 0; i < frames; i++)
    {
        samples[i] = gen_eval(x, &eval);
        double expected = 0;
        for (size_t j = 0; j < length && j <= i; j++)
        {
            expected += gains[j] * samples[i - j];
        }
        for (size_t k = 0; k < ARRAY_SIZE(versions); k++)
        {
            assert_double_range(gen_eval(versions[k], &eval), expected - 1e-10, expected + 1e-10);
        }
    }
    for (size_t k = 0; k < ARRAY_SIZE(versions); k++)
    {
        gen_free(versions[k]);
    }
    gen_free(h);
    gen_free(x);

    // A short response can fit entirely in the first block.
    Gen *short_response = gen_create(convolve_hybrid_create(1, 4096, _(2), _(3)));
    assert_double_equal(gen_eval(short_response, NULL), 6);
    gen_free(short_response);

    logger_set_level(LoggerLevelMute);
    assert_null(convolve(0, response, input));
    assert_null(convolve(SIZE_MAX, response, input));
    assert_null(convolve(1, NULL, input));
    assert_null(convolve(1, response, NULL));
    assert_null(convolve_hybrid_create(64, 0, response, input));
    assert_null(convolve_hybrid_create(64, 7, response, input));
    assert_null(convolve_hybrid_create(64, SIZE_MAX / 2 + 1, response, input));
    func_free();
}
