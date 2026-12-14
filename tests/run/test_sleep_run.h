#include "../util/test.h"

// Capture the delay without depending on the OS scheduler.
#define CSYNTH_TIME_H
static double delay;
static void time_sleep(double duration)
{
    delay = duration;
}

#include "../../src/run/sleep_run.h"

void test_sleep_run(void)
{
    RunLoop loop = sleep_run(.125);
    assert_long_equal(loop.tick(loop.context).run, csContinue);
    assert_double_equal(delay, .125);
    run_loop_free(1, &loop, 1);
}
