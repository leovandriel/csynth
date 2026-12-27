#include "../../../src/func/gen/const.h"
#include "../../../src/func/monitor/dump.h"
#include "../../../src/func/op/sum.h"
#include "../../util/test.h"

void test_dump(void)
{
    Gen *gen = gen_create(dump_create(0, 1, sum_create(const_(.25))));
    DumpContext *state = gen->context;
    assert_double_equal(gen_eval(gen, NULL), 0);
    assert_double_equal(gen_eval(gen, NULL), .25);
    assert_double_equal(gen_eval(gen, NULL), .5);
    assert_long_equal(state->index, 3);
    assert_long_equal(state->zero0, 1);
    assert_long_equal(state->dir, '/');
    gen_reset(gen);
    assert_long_equal(state->index, 0);
    assert_long_equal(state->zero0, -1);
    gen_free(gen);
    gen = gen_create(dump_seconds(0, .1, const_(1)));
    state = gen->context;
    Eval eval = {.wall_tick = 1.0 / 48000};
    assert_double_equal(gen_eval(gen, &eval), 1);
    assert_long_equal(state->step, 4800);
    gen_reset(gen);
    eval.wall_tick = 1.0 / 44100;
    assert_double_equal(gen_eval(gen, &eval), 1);
    assert_long_equal(state->step, 4410);
    gen_free(gen);
    func_free();
}
