#include "../../src/run/sleep_run.h"
#include "../../src/run/time_run.h"
#include "../util/test.h"

static csRunOrError test_run_error(CS_UNUSED void *context)
{
    return (csRunOrError){.error = csErrorSome};
}

static csError test_run_fail_init(CS_UNUSED void *context)
{
    return csErrorInit;
}

static void test_run_free(void *context)
{
    (*(int *)context)++;
}

void test_run(void)
{
    RunLoop timed[] = {time_run(.001), sleep_run(.001)};
    assert_long_equal(run_loop_run(ARRAY_ARGS(timed)), csErrorNone);

    RunLoop failed[] = {{.tick = test_run_error}};
    assert_long_equal(run_loop_run(ARRAY_ARGS(failed)), csErrorSome);

    int freed = 0;
    RunLoop partial[] = {
        {.free = test_run_free, .context = &freed},
        {.init = test_run_fail_init, .free = test_run_free, .context = &freed},
        sleep_run(.001),
    };
    logger_set_level(LoggerLevelMute);
    assert_long_equal(run_loop_run(ARRAY_ARGS(partial)), csErrorInit);
    assert_long_equal(freed, 1);
}
