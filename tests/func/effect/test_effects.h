#include "../../../src/func/effect/effects.h"
#include "../../../src/func/gen/impulse.h"
#include "../../util/test.h"

static void test_convolve_duration(void)
{
    // An impulse reproduces exactly the captured part of the response.
    Func *response = const_(1);
    Func *input = impulse_create();
    Func *effects[] = {
        convolve_direct_seconds(.01, response, input),
        convolve_seconds(.01, response, input),
        convolve_fft_seconds(.01, response, input),
    };
    size_t rates[] = {44100, 48000};
    for (size_t r = 0; r < ARRAY_SIZE(rates); r++)
    {
        Sampler *sampler = sampler_create(rates[r], ARRAY_ARGS(effects));
        assert_not_null(sampler);
        // Reuse, grow and shrink the buffers. A stopped clock recovers on reset.
        double speeds[] = {1, 1.5, .5, 2, 0, 1};
        for (size_t n = 0; n < ARRAY_SIZE(speeds); n++)
        {
            double speed = speeds[n];
            size_t length = speed ? (size_t)round(.01 * (double)rates[r] / speed) : 0;
            for (size_t k = 0; k < ARRAY_SIZE(effects); k++)
            {
                Gen *gen = sampler->channels[k]->gen;
                gen_reset(gen);
                for (size_t i = 0; i < length + 2; i++)
                {
                    // A pitch change after the first sample must leave the window alone.
                    sampler->eval.params[EvalParamPitchTick] = (i ? 3 : speed) * sampler->eval.wall_tick;
                    double expected = i < length ? 1 : 0;
                    assert_double_range(gen_eval(gen, &sampler->eval), expected - 1e-10, expected + 1e-10);
                }
            }
        }
        sampler_free(sampler);
    }
    logger_set_level(LoggerLevelMute);
    assert_null(convolve_seconds(0, response, input));
    assert_null(convolve_direct_seconds(-1, response, input));
    assert_null(convolve_fft_seconds(NAN, response, input));
    func_free();
}

void test_effects(void)
{
    test_convolve_duration();
    Func *empty[] = {unison_create(0, ONE), unison_(0, .1, ONE), octaves_(0, .1, ONE)};
    for (size_t i = 0; i < ARRAY_SIZE(empty); i++)
    {
        Gen *silent = gen_create(empty[i]);
        assert_double_equal(gen_eval(silent, NULL), 0);
        gen_free(silent);
    }

    // Detune choices belong to each voice. Other random draws cannot affect them.
    Func *voices = unison_seed(7, 3, _(.1), param(EvalParamPitchTick));
    Gen *a = gen_create(voices);
    Gen *b = gen_create(voices);
    Eval clock = {0};
    clock.params[EvalParamPitchTick] = 1;
    for (int i = 0; i < 8; i++)
    {
        double sample = gen_eval(a, &clock);
        random_uniform(&random_global);
        assert_double_equal(gen_eval(b, &clock), sample);
        assert(sample > 1 && sample < 1.1);
        gen_reset(a);
        gen_reset(b);
    }
    gen_free(a);
    gen_free(b);
    // A delayed impulse followed by echoes every two samples.
    Eval eval = {.compute_flag = true};
    eval.params[EvalParamTempoTick] = .125;
    eval.params[EvalParamSustainTick] = .25;
    Gen *gen = gen_create(reverb_(.5, .5, delay_(.25, impulse_create())));
    double expected[] = {0, 0, 1, 0, .5, 0, .25, 0, .125};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(gen, &eval), expected[i]);
    }
    gen_free(gen);

    // The first audible sample is the one at the requested offset.
    gen = gen_create(skip_(.25, timer(EvalParamTempoTick)));
    assert_double_equal(gen_eval(gen, &eval), .25);
    assert_double_equal(gen_eval(gen, &eval), .375);
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, &eval), .25);
    gen_free(gen);

    gen = gen_create(delay_(-.2, timer(EvalParamTempoTick)));
    assert_double_equal(gen_eval(gen, &eval), .25);
    gen_free(gen);

    Func *immediate[] = {delay_(0, impulse_create()), delay(ZERO, impulse_create()), skip_(0, impulse_create()), skip(ZERO, impulse_create())};
    for (size_t i = 0; i < ARRAY_SIZE(immediate); i++)
    {
        gen = gen_create(immediate[i]);
        assert_double_equal(gen_eval(gen, &eval), 1);
        assert_double_equal(gen_eval(gen, &eval), 0);
        gen_reset(gen);
        assert_double_equal(gen_eval(gen, &eval), 1);
        gen_free(gen);
    }

    gen = gen_create(delay_(.01, impulse_create()));
    eval.params[EvalParamTempoTick] = 0;
    assert_double_equal(gen_eval(gen, &eval), 0);
    eval.params[EvalParamTempoTick] = .125;
    assert_double_equal(gen_eval(gen, &eval), 0);
    assert_double_equal(gen_eval(gen, &eval), 1);
    gen_free(gen);

    // Nonzero delays retain the timing of the original tick * inv(duration).
    eval.params[EvalParamTempoTick] = 1.0 / 44100;
    Func *duration = _(5.0 / 44100);
    Gen *reference = gen_create(delay_create(dvd(param(EvalParamTempoTick), duration), impulse_create()));
    gen = gen_create(delay(duration, impulse_create()));
    for (int i = 0; i < 8; i++)
    {
        assert_double_equal(gen_eval(gen, &eval), gen_eval(reference, &eval));
    }
    gen_free(gen);
    gen_free(reference);
    eval.params[EvalParamTempoTick] = .125;

    // Starting between coefficient updates must still advance the oscillator.
    eval.compute_flag = false;
    eval.params[EvalParamPitchTick] = .125;
    gen = gen_create(skip_(.25, sine_(1)));
    assert_double_equal(gen_eval(gen, &eval), 1);
    assert(!eval.compute_flag);
    gen_free(gen);
    func_free();
}
