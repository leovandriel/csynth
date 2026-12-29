#include "../../../src/func/control/controls.h"
#include "../../util/test.h"

static void test_knob_rate(int rate)
{
    // Change pitch during a full turn without changing the 20 ms response.
    Midi m = {0};
    Eval eval = {.wall_tick = 1.0 / rate};
    Gen *knob = gen_create(knob_(&m, 70, 0, 1));
    Gen *exponential = gen_create(knob_ex_(&m, 70, 1, 2));
    m.cc[70] = 1;
    int frames = rate / 50;
    for (int i = 1; i <= frames; i++)
    {
        eval.params[EvalParamPitchTick] = eval.wall_tick * (i <= frames / 2 ? .25 : 8);
        double fraction = (double)i / frames;
        assert(fabs(gen_eval(knob, &eval) - fraction) < 1e-12);
        assert(fabs(gen_eval(exponential, &eval) - (1 + fraction)) < 1e-12);
    }
    assert_double_equal(gen_eval(knob, &eval), 1);
    assert_double_equal(gen_eval(exponential, &eval), 2);
    gen_free(exponential);
    gen_free(knob);
    func_free();
}

static void test_knob_time(void)
{
    Midi m = {0};
    Eval eval = {.wall_tick = .005};
    Gen *linear = gen_create(knob_time(&m, 70, _(100), _(500), .04));
    Gen *exponential = gen_create(knob_ex_time(&m, 70, _(100), _(1600), .04));
    Gen *descending = gen_create(knob_ex_time(&m, 70, _(1600), _(100), .04));
    Gen *direct = gen_create(knob_time(&m, 70, _(100), _(500), 0));
    Gen *direct_ex = gen_create(knob_ex_time(&m, 70, _(100), _(1600), -.1));
    m.cc[70] = 1;
    assert_double_equal(gen_eval(direct, &eval), 500);
    assert_double_equal(gen_eval(direct_ex, &eval), 1600);
    // Both mappings follow the ramp even when compute_flag stays false.
    for (int i = 1; i <= 4; i++)
    {
        assert_double_equal(gen_eval(linear, &eval), 100 + 50 * i);
        assert_double_equal(gen_eval(exponential, &eval), 100 + 187.5 * i);
        assert_double_equal(gen_eval(descending, &eval), 1600 - 187.5 * i);
    }
    m.cc[70] = 0;
    assert_double_equal(gen_eval(direct, &eval), 100);
    assert_double_equal(gen_eval(direct_ex, &eval), 100);
    for (int i = 3; i >= 0; i--)
    {
        assert_double_equal(gen_eval(linear, &eval), 100 + 50 * i);
        assert_double_equal(gen_eval(exponential, &eval), 100 + 187.5 * i);
        assert_double_equal(gen_eval(descending, &eval), 1600 - 187.5 * i);
    }
    gen_free(linear);
    gen_free(exponential);
    gen_free(descending);
    gen_free(direct);
    gen_free(direct_ex);
    func_free();
}

static void test_knob_ex_target(void)
{
    Midi m = {0};
    Eval eval = {.wall_tick = .005};
    Func *end = param(EvalParamPitchTick);
    Gen *knob = gen_create(knob_ex_time(&m, 70, ONE, end, .02));
    eval.params[EvalParamPitchTick] = 16;
    m.cc[70] = 64. / 127;
    // An intermediate controller value has an exponential target.
    double target = pow(16, 64.0 / 127);
    assert_double_equal(gen_eval(knob, &eval), target);
    eval.params[EvalParamPitchTick] = 256;
    assert_double_equal(gen_eval(knob, &eval), target);
    eval.compute_flag = true;
    assert_double_equal(gen_eval(knob, &eval), pow(256, 64.0 / 127));
    gen_free(knob);
    func_free();
}

static void test_layers(void)
{
    Midi m = {0};
    Eval eval = {.params = {[EvalParamPitchTick] = 1}};
    Func *pitch = param(EvalParamPitchTick);
    Gen *bass = gen_create(mono(&m, pitch));
    Gen *chord = gen_create(poly(&m, 2, pitch));
    // Three notes arrive in one block. Both readers choose independently.
    midi_state_note(&m, 60, 1);
    midi_state_note(&m, 72, .75);
    midi_state_note(&m, 84, .5);
    assert_double_equal(gen_eval(bass, &eval), 2);
    assert_double_equal(gen_eval(chord, &eval), 3.5);
    midi_state_note(&m, 84, 0);
    assert_double_equal(gen_eval(chord, &eval), 2.5);
    assert_double_equal(gen_eval(bass, &eval), 1.5);
    assert_double_equal(eval.params[EvalParamPitchTick], 1);
    gen_free(chord);
    gen_free(bass);
}

static Func *square_touch(Func *touch)
{
    return mul(touch, touch);
}

void test_controls(void)
{
    test_layers();
    test_knob_ex_target();
    test_sample_rates(test_knob_rate);
    test_knob_time();
    Eval eval = {.compute_flag = true};
    // The shorthands apply velocity once. A custom voice can choose a different curve.
    Midi m = {0};
    Gen *single = gen_create(key(&m, 60, ONE));
    Gen *keys = gen_create(notes(&m, ONE));
    Gen *custom = gen_create(notes_voice(&m, square_touch(velocity())));
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 60, 32});
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOn, 0, 64, 127});
    double soft = 32.0 / 127;
    assert_double_equal(gen_eval(single, &eval), soft);
    assert_double_equal(gen_eval(keys, &eval), soft + 1);
    assert_double_equal(gen_eval(custom, &eval), soft * soft + 1);
    midi_state_receive(&m, (MidiKey){MidiTypeNoteOff, 0, 60, 0});
    assert_double_equal(gen_eval(single, &eval), 0);
    assert_double_equal(gen_eval(custom, &eval), 1);
    // The freed slot gets a new velocity. Reset rebuilds both active notes.
    midi_state_note(&m, 67, .5);
    assert_double_equal(gen_eval(custom, &eval), 1.25);
    gen_reset(custom);
    assert_double_equal(gen_eval(custom, &eval), 1.25);
    midi_state_note(&m, 64, .25);
    assert_double_equal(gen_eval(custom, &eval), .3125);
    gen_free(single);
    gen_free(keys);
    gen_free(custom);
    func_free();
}
