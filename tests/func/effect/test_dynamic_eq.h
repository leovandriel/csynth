#include "../../../src/func/effect/dynamic_eq.h"
#include "../../../src/func/gen/field.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

static void test_dynamic_eq_tone(size_t rate, double hz, double amplitude, double expected_db)
{
    Func *tone = mul_(amplitude, sine_(hz));
    Func *wet = dynamic_eq_(1000, 1.3, -20, 4, tone);
    Sampler *s = sampler_create(rate, ARGS_FUNC(tone, wet));
    assert_not_null(s);
    double dry = 0, processed = 0;
    for (size_t i = 0; i < rate; i++)
    {
        sampler_next(s);
        double x = s->channels[0]->value, y = s->channels[1]->value;
        if (!expected_db)
        {
            assert_double_equal(x, y);
        }
        if (i >= rate / 2)
        {
            dry += x * x;
            processed += y * y;
        }
    }
    if (expected_db)
    {
        assert(fabs(10 * log10(processed / dry) - expected_db) < .01);
    }
    sampler_free(s);
}

void test_dynamic_eq(void)
{
    test_dynamic_eq_tone(44100, 1000, 0, 0);
    test_dynamic_eq_tone(44100, 1000, .05, 0);
    test_dynamic_eq_tone(44100, 100, .7, 0);
    // With 0.2 peak the sine's mean power is twice the threshold of 0.01.
    test_dynamic_eq_tone(48000, 1000, .2, -.85 * 10 * log10(2));
    test_dynamic_eq_tone(44100, 1000, .7, -4);

    // A zero-depth EQ preserves the pitch of each voice.
    Func *dry = sine_(440);
    Func *wet = dynamic_eq_(1000, 1.3, -20, 0, dry);
    Sampler *voices = sampler_create(48000, ARGS_FUNC(pitch_(2, dry), pitch_(2, wet), dry, wet));
    assert_not_null(voices);
    for (size_t i = 0; i < 1000; i++)
    {
        sampler_next(voices);
        assert_double_equal(voices->channels[0]->value, voices->channels[1]->value);
        assert_double_equal(voices->channels[2]->value, voices->channels[3]->value);
    }
    sampler_free(voices);

    // The right side alone is below threshold. With linked detection,
    // both channels follow a mono signal of the same mean power.
    double amplitude = 0;
    Func *tone = mul(field(&amplitude), sine_(1000));
    Func *pair[] = {tone, mul_(-.1, tone)};
    dynamic_eq_stereo_(1000, 1.3, -20, 4, pair);
    double scale = sqrt((1 + .1 * .1) / 2);
    Func *mono = dynamic_eq_(1000, 1.3, -20, 4, mul_(scale, tone));
    Sampler *s = sampler_create(48000, ARGS_FUNC(mono, pair[0], pair[1], tone));
    assert_not_null(s);
    for (size_t i = 0; i < 48000; i++)
    {
        // A sustained note, then a quiet tail long enough for release.
        amplitude = i < 12000 ? .28 : .03;
        sampler_next(s);
        double left = s->channels[1]->value, right = s->channels[2]->value;
        assert(fabs(right + .1 * left) < 1e-12);
        assert(fabs(s->channels[0]->value - scale * left) < 1e-12);
        if (i >= 45600)
        {
            assert(fabs(left - s->channels[3]->value) < 1e-5);
        }
    }
    sampler_free(s);
    func_free();
}
