#include "../../src/run/time_run.h"
#include "../util/test.h"

void test_time_run(void)
{
    RunLoop loop = time_run(60);
    TimerRun *timer = loop.context;
    assert_long_equal(loop.init(timer), csErrorNone);
    assert_long_equal(loop.tick(timer).run, csContinue);
    timer->start -= 120;
    assert_long_equal(loop.tick(timer).run, csBreak);
    timer->duration = 0;
    assert_long_equal(loop.tick(timer).run, csContinue);
    run_loop_free(1, &loop, 1);
}
