#include "../../../src/func/comp/comps.h"
#include "../../../src/func/effect/effects.h"
#include "../../../src/func/gen/impulse.h"
#include "../../../src/func/gen/wrap.h"
#include "../../util/test.h"

static double count_sample(double sample, void *context)
{
    size_t *count = context;
    (*count)++;
    return sample;
}

void test_convolve_fft(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = 1;

    // The last input in the first block rings into the next block.
    Func *input = seq_fix_(1, _(0), _(0), _(0), _(1), _(2));
    Func *response = seq_fix_(1, _(1), _(.5), _(-.25), _(99));
    Gen *gen = gen_create(convolve_fft(3, response, input));
    double expected[] = {0, 0, 0, 1, 2.5, .75, -.5, 0, 0};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_range(gen_eval(gen, &eval), expected[i] - 1e-12, expected[i] + 1e-12);
    }
    gen_free(gen);

    // A reset mid-block discards the pending tail and captures the new response.
    gen = gen_create(convolve_fft(4, cycle(_(1), _(0)), _(1)));
    assert_double_equal(gen_eval(gen, NULL), 1);
    gen_reset(gen);
    for (size_t i = 0; i < 8; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), 0);
    }
    gen_free(gen);

    // Lookahead advances the modulated oscillator's clock, leaving the caller's intact.
    Func *tone = sine(add_(220, mul_(30, sine_(4))));
    Func *room = uniform_create();
    Func *reference = convolve_direct(17, room, tone);
    Func *offline = convolve_fft_create(17, 64, room, tone);
    Sampler *sampler = sampler_create(8000, ARGS_FUNC(reference, offline));
    for (size_t i = 0; i < 1000; i++)
    {
        double time = sampler->eval.wall_time + sampler->eval.wall_tick;
        sampler_next(sampler);
        double sample = sampler->channels[0]->value;
        assert_double_range(sampler->channels[1]->value, sample - 1e-10, sample + 1e-10);
        assert_double_equal(sampler->eval.wall_time, time);
    }
    sampler_free(sampler);

    // A recorder inside the input sees the whole final block.
    size_t inputs = 0, outputs = 0;
    Func *source = wrap_create(count_sample, _(1), &inputs);
    Func *effect = convolve_fft(5, impulse_create(), source);
    gen = gen_create(wrap_create(count_sample, effect, &outputs));
    for (size_t i = 0; i < 10; i++)
    {
        gen_eval(gen, NULL);
    }
    assert_long_equal(inputs, 16);
    assert_long_equal(outputs, 10);
    gen_free(gen);

    // Only the offline version needs future input. Its output can be shared.
    Func *live = share(sum(_(.125)));
    Func *filtered = convolve(2, impulse_create(), live);
    Func *rendered = share(convolve_fft(2, impulse_create(), sum(_(.125))));
    sampler = sampler_create(8, ARGS_FUNC(filtered, rendered));
    sample_t frames[8];
    sampler_sample(sampler, 4, frames);
    for (int i = 0; i < 4; i++)
    {
        assert_long_equal(frames[2 * i], i * 4096);
        assert_long_equal(frames[2 * i + 1], frames[2 * i]);
    }
    sampler_free(sampler);

    logger_set_level(LoggerLevelMute);
    assert_null(sampler_create(8, ARGS_FUNC(live, convolve_fft(2, response, mul_(.5, live)))));
    assert_null(sampler_create(8, ARGS_FUNC(convolve_fft_seconds(.25, live, input))));
    // The read-ahead boundary applies to the entire function, including its tick.
    assert_null(sampler_create(8, ARGS_FUNC(convolve_fft_tick_create(share(_(.25)), response, input))));
    assert_null(convolve_fft(0, response, input));
    assert_null(convolve_fft(SIZE_MAX, response, input));
    assert_null(convolve_fft_create(5, 4, response, input));
    assert_null(convolve_fft_create(3, 6, response, input));
    assert_null(convolve_fft(1, NULL, input));
    assert_null(convolve_fft(1, response, NULL));
    func_free();
}
