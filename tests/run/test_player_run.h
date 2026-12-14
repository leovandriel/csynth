#include "../../src/func/gen/const.h"
#include "../../src/run/player_run.h"
#include "../util/test.h"

void test_player_run(void)
{
    Func *left = const_(-1), *right = const_(1);
    RunLoop loop = player_run(left, right);
    PlayerRun *run = loop.context;
    assert_long_equal(run->sample_rate, SAMPLE_RATE);
    assert_long_equal(run->count, 2);
    assert_ptr_equal(run->channels[0], left);
    assert_ptr_equal(run->channels[1], right);
    run_loop_free(1, &loop, 0);
    func_free();
}
