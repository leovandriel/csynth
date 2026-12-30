#include "../../../src/func/comp/comps.h"
#include "../../../src/func/control/selector.h"
#include "../../../src/func/filter/filters.h"
#include "../../util/test.h"

void test_pick(void)
{
    // Each input advances only while selected.
    Gen *alternate = gen_create(pick(sum(ONE), sum(ONE), sum(_(10))));
    double values[] = {0, 0, 1, 10, 2, 20};
    for (size_t i = 0; i < ARRAY_SIZE(values); i++)
    {
        assert_double_equal(gen_eval(alternate, NULL), values[i]);
    }
    gen_reset(alternate);
    assert_double_equal(gen_eval(alternate, NULL), 0);
    gen_free(alternate);

    Eval eval = {0};
    Gen *notes = gen_create(pick(param(EvalParamPitchTick), _(1), _(2), _(3)));
    double indices[] = {1.9, 3, 7, -.1, -4, INFINITY, NAN};
    double expected[] = {2, 1, 2, 3, 3, 0, 0};
    for (size_t i = 0; i < ARRAY_SIZE(indices); i++)
    {
        eval.params[EvalParamPitchTick] = indices[i];
        assert_double_equal(gen_eval(notes, &eval), expected[i]);
    }
    gen_free(notes);

    // A held keyboard note keeps its instrument until the next strike.
    Gen *note = gen_create(pick(sample(selector_create(' ', ARGS_FUNC(ZERO, ONE))), _(1), _(2)));
    assert_double_equal(gen_eval(note, NULL), 1);
    control_event_broadcast_keyboard(0, ' ');
    assert_double_equal(gen_eval(note, NULL), 1);
    gen_reset(note);
    assert_double_equal(gen_eval(note, NULL), 2);
    gen_free(note);
    assert_long_equal(control_event_count(), 0);

    Gen *empty = gen_create(pick(ONE));
    assert_double_equal(gen_eval(empty, NULL), 0);
    gen_free(empty);

    logger_set_level(LoggerLevelMute);
    assert_null(pick_create(ONE, 1, NULL));
    assert_null(gen_create(pick(NULL, ONE)));
    assert_null(gen_create(pick(ONE, ZERO, NULL)));
    assert_null(gen_create(add(ONE, roll(0))));
    func_free();
}
