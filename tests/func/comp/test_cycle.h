#include "../../../src/func/comp/comps.h"
#include "../../../src/func/control/trigger.h"
#include "../../../src/func/effect/effects.h"
#include "../../util/test.h"

void test_cycle(void)
{
    Eval eval = {0};
    eval.params[EvalParamTempoTick] = .125;
    Gen *loop = gen_create(loop_(.25, cycle(_(1), _(2), _(3))));
    for (int i = 0; i < 14; i++)
    {
        assert_double_equal(gen_eval(loop, &eval), 1 + (i / 2) % 3);
    }
    gen_free(loop);

    // Each strike starts its selected input from the beginning.
    Gen *key = gen_create(trigger_create('a', cycle(sum(_(1)), sum(_(2)))));
    assert_double_equal(gen_eval(key, NULL), 0);
    for (int i = 0; i < 4; i++)
    {
        control_event_broadcast_keyboard(0, 'a');
        assert_double_equal(gen_eval(key, NULL), 0);
        assert_double_equal(gen_eval(key, NULL), 1 + i % 2);
    }
    gen_free(key);
    event_free();

    // Outer resets also reach the inactive branch. It must not skip notes.
    Gen *nested = gen_create(cycle(cycle(_(1), _(2)), _(3)));
    double expected[] = {1, 3, 2, 3, 1};
    for (size_t i = 0; i < ARRAY_SIZE(expected); i++)
    {
        assert_double_equal(gen_eval(nested, NULL), expected[i]);
        gen_reset(nested);
    }
    gen_free(nested);

    // Steps are sampled once per played note, and affect the following note.
    Gen *walk = gen_create(cycle_by(pick(sum(_(1)), _(0), _(-1), _(2)), _(1), _(2), _(3)));
    double path[] = {1, 1, 3, 2, 2, 1, 3};
    for (size_t i = 0; i < ARRAY_SIZE(path); i++)
    {
        gen_reset(walk);
        assert_double_equal(gen_eval(walk, NULL), path[i]);
        assert_double_equal(gen_eval(walk, NULL), path[i]);
        gen_reset(walk);
    }
    gen_free(walk);

    Gen *empty = gen_create(cycle());
    assert_double_equal(gen_eval(empty, NULL), 0);
    gen_free(empty);

    logger_set_level(LoggerLevelMute);
    assert_null(gen_create(cycle_by(NULL, _(1))));
    assert_null(gen_create(cycle(_(1), NULL)));
    func_free();
}
