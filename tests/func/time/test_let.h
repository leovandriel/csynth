#include "../../../src/func/effect/effects.h"
#include "../../../src/func/gen/wrap.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

static double let_count(double value, void *context)
{
    size_t *reads = context;
    (*reads)++;
    return value;
}

void test_let(void)
{
    // Later bindings and nested expressions reuse the same sample.
    size_t reads = 0;
    Func *x = wrap(let_count, sum(_(1)), &reads);
    Func *y = add_(1, x);
    Func *z = mul(x, y);
    Gen *gen = gen_create(let(x, y, let(z, add(x, y, z, z))));
    assert_not_null(gen);
    for (int i = 0; i < 8; i++)
    {
        assert_double_equal(gen_eval(gen, NULL), i + i + 1 + 2 * i * (i + 1));
        assert_long_equal(reads, i + 1);
    }
    gen_reset(gen);
    assert_double_equal(gen_eval(gen, NULL), 1);
    gen_free(gen);

    // A skip advances the whole expression several times in one frame.
    // A delayed instance waits to start. Neither affects the other.
    reads = 0;
    Func *pair = let(x, add(x, x));
    Sampler *s = sampler_create(8, ARGS_FUNC(skip_(.25, pair), delay_(.25, pair)));
    assert_not_null(s);
    for (int i = 0; i < 4; i++)
    {
        sampler_next(s);
        assert_double_equal(s->channels[0]->value, 2 * (i + 2));
        assert_double_equal(s->channels[1]->value, i < 2 ? 0 : 2 * (i - 2));
    }
    assert_long_equal(reads, 8);
    sampler_free(s);

    // An outer loop restarts the input. An inner loop only resets its readers.
    s = sampler_create(8, ARGS_FUNC(loop_(.25, pair), let(x, loop_(.25, add(x, x)))));
    assert_not_null(s);
    for (int i = 0; i < 6; i++)
    {
        sampler_next(s);
        assert_double_equal(s->channels[0]->value, 2 * (i % 2));
        assert_double_equal(s->channels[1]->value, 2 * i);
    }
    sampler_free(s);

    // Pitch outside let changes its input. Pitch inside reads a fixed value.
    Func *time = timer(EvalParamPitchTick);
    Func *both = let(time, add(time, pitch_(3, time)));
    s = sampler_create(8, ARGS_FUNC(both, pitch_(2, both)));
    assert_not_null(s);
    sampler_next(s);
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, .25);
    assert_double_equal(s->channels[1]->value, .5);
    sampler_free(s);

    // A share first encountered inside a pitched local expression must
    // still build its input at the sampler root. Both use the same Func.
    Func *clock = share(time);
    Func *voice = let(time, add(time, clock));
    s = sampler_create(8, ARGS_FUNC(pitch_(2, voice), clock, pitch_(.5, voice), share(voice)));
    assert_not_null(s);
    sampler_next(s);
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, .375);
    assert_double_equal(s->channels[1]->value, .125);
    assert_double_equal(s->channels[2]->value, .1875);
    assert_double_equal(s->channels[3]->value, .25);
    gen_reset(s->channels[0]->gen);
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, .25);
    assert_double_equal(s->channels[1]->value, .25);
    assert_double_equal(s->channels[2]->value, .375);
    assert_double_equal(s->channels[3]->value, .5);
    sampler_free(s);

    // The FFT block binds its own ramp and reads two samples at once.
    // The enclosing let and the sampler source each read one per frame.
    reads = 0;
    Func *ramp = wrap(let_count, sum(_(.125)), &reads);
    Func *live = share(ramp);
    Func *future = convolve_fft(2, impulse_create(), let(ramp, add(ramp, ramp)));
    s = sampler_create(8, ARGS_FUNC(let(ramp, add(ramp, live, future)), live));
    assert_not_null(s);
    sampler_next(s);
    assert_long_equal(reads, 4);
    sampler_next(s);
    assert_long_equal(reads, 6);
    assert_double_equal(s->channels[0]->value, .5);
    assert_double_equal(s->channels[1]->value, .125);
    sampler_free(s);

    // Local resets cannot restart a shared producer, even when that
    // producer has local values of its own.
    Func *bus = share(let(ramp, add(ramp, ramp)));
    Func *mix = let(bus, add(bus, bus));
    s = sampler_create(8, ARGS_FUNC(mix, bus, mix));
    assert_not_null(s);
    for (int i = 0; i < 4; i++)
    {
        sampler_next(s);
        assert_double_equal(s->channels[0]->value, .5 * i);
        assert_double_equal(s->channels[1]->value, .25 * i);
        assert_double_equal(s->channels[2]->value, .5 * i);
        gen_reset(s->channels[0]->gen);
    }
    sampler_free(s);

    logger_set_level(LoggerLevelMute);
    assert_null(let(x));
    assert_null(gen_create(let(x, NULL)));
    func_free();
}
