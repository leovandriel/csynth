#include "../../../src/event/control_queue.h"
#include "../../../src/func/control/controls.h"
#include "../../util/test.h"

static void test_replay_events(void)
{
    // Both keys at 500 ms must be applied before sampling that frame.
    char recording[] = "97 250\n97 500\n98 500\n98 750\n";
    FILE *file = fmemopen_(recording, sizeof(recording), "r");
    assert_not_null(file);
    Keys keys = {0};
    Func *notes = add(toggle(&keys, 'a'), mul_(2, toggle(&keys, 'b')));
    Gen *gen = gen_create(replay_create_file(&keys, file, _(.25), notes));
    assert_long_equal(fclose_(file), 0);
    for (int pass = 0; pass < 2; pass++)
    {
        assert_double_equal(gen_eval(gen, NULL), 0);
        assert_double_equal(gen_eval(gen, NULL), 1);
        assert_double_equal(gen_eval(gen, NULL), 2);
        assert_double_equal(gen_eval(gen, NULL), 0);
        assert_double_equal(gen_eval(gen, NULL), 0);
        gen_reset(gen);
    }
    assert_double_equal(keys.presses['a'], 4);
    assert_double_equal(keys.presses['b'], 4);
    gen_free(gen);
    func_free();
}

void test_replay(void)
{
    test_replay_events();
    Keys keys = {0};
    // Deliver both notes before typing samples the chord, even with live input.
    char chord[] = "122 0\n120 250\n122 250\n";
    FILE *file = fmemopen_(chord, sizeof(chord), "r");
    assert_not_null(file);
    Func *age = add_(1, sum(_(1)));
    Gen *gen = gen_create(replay_create_file(&keys, file, _(.25), typing(&keys, age)));
    assert_long_equal(fclose_(file), 0);
    control_queue_start();
    for (int pass = 0; pass < 2; pass++)
    {
        assert_double_equal(gen_eval(gen, NULL), 1);
        assert_double_equal(gen_eval(gen, NULL), 2);
        assert_double_equal(gen_eval(gen, NULL), 4);
        gen_reset(gen);
    }
    control_queue_drain();
    assert_double_equal(keys.presses['z'], 4);
    assert_double_equal(keys.presses['x'], 2);
    control_queue_stop();
    gen_free(gen);
    func_free();
}
