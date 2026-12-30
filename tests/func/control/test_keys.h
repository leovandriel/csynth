#include "../../../src/func/control/keys.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

void test_keys(void)
{
    Keys keys = {0}, other = {0};
    Func *age = add_(1, sum(_(1)));
    Func *hit = tap(&keys, 'q', age);
    // At 8 Hz the delayed reader first sees the press on frame 3.
    Func *late = delay_(.25, hit);
    Func *row = typing(&keys, param(EvalParamPitchTick));
    Sampler *s = sampler_create(8, ARGS_FUNC(hit, late, tap(&other, 'q', age), row));
    assert_not_null(s);
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, 0);
    keys.presses['q']++;
    keys.presses['z']++;
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, 1);
    assert_double_equal(s->channels[3]->value, .125);
    keys.presses[',']++;
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, 2);
    assert_double_equal(s->channels[1]->value, 1);
    assert_double_equal(s->channels[3]->value, .375);
    keys.presses['q']++;
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, 1);
    assert_double_equal(s->channels[1]->value, 1);
    assert_double_equal(s->channels[2]->value, 0);
    // Reset silences this reader without replaying the last press.
    gen_reset(s->channels[0]->gen);
    sampler_next(s);
    assert_double_equal(s->channels[0]->value, 0);
    assert_double_equal(s->channels[1]->value, 2);
    sampler_free(s);
    // Muting keeps time. Pausing a branch leaves it at the same sample.
    Gen *gain = gen_create(mute(&keys, 'm', sum(_(1))));
    Gen *paused = gen_create(pick(presses(&keys, 'm'), sum(_(1)), _(0)));
    assert_double_equal(gen_eval(gain, NULL), 0);
    assert_double_equal(gen_eval(paused, NULL), 0);
    keyboard_state_press(&keys, 'm');
    assert_double_equal(gen_eval(gain, NULL), 0);
    assert_double_equal(gen_eval(paused, NULL), 0);
    keyboard_state_press(&keys, 'm');
    assert_double_equal(gen_eval(gain, NULL), 2);
    assert_double_equal(gen_eval(paused, NULL), 1);
    gen_free(gain);
    gen_free(paused);
    logger_set_level(LoggerLevelMute);
    assert_null(presses(&keys, 128));
    assert_null(presses(NULL, 'q'));
    func_free();
}
