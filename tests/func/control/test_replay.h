#include "../../../src/func/control/controls.h"
#include "../../util/test.h"

void test_replay(void)
{
    // Both keys at 500 ms must be applied before sampling that frame.
    char recording[] = "97 250\n97 500\n98 500\n98 750\n";
    FILE *file = fmemopen_(recording, sizeof(recording), "r");
    assert_not_null(file);
    Func *notes = add(unmute('a', _(1)), unmute('b', _(2)));
    Gen *gen = gen_create(replay_create_file(file, _(.25), notes));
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
    gen_free(gen);
    func_free();
}
