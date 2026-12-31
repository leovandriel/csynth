#include "../../src/run/interrupt_run.h"
#include "../util/test.h"

static volatile sig_atomic_t test_interrupt_called;

static void test_interrupt_handler(CS_UNUSED int signal)
{
    test_interrupt_called = 1;
}

void test_interrupt_run(void)
{
    struct sigaction original;
    struct sigaction action = {.sa_handler = test_interrupt_handler};
    sigemptyset(&action.sa_mask);
    assert_long_equal(sigaction(SIGINT, &action, &original), 0);

    // A terminal loop and a player can both request interrupt handling.
    RunLoop first = interrupt_run();
    RunLoop second = interrupt_run();
    assert_long_equal(first.init(NULL), csErrorNone);
    assert_long_equal(second.init(NULL), csErrorNone);
    assert_long_equal(first.tick(NULL).run, csContinue);
    first.free(NULL);
    raise(SIGINT);
    assert_long_equal(second.tick(NULL).run, csBreak);
    assert_long_equal(test_interrupt_called, 0);
    second.free(NULL);

    raise(SIGINT);
    assert_long_equal(test_interrupt_called, 1);
    assert_long_equal(first.init(NULL), csErrorNone);
    assert_long_equal(first.tick(NULL).run, csContinue);
    first.free(NULL);
    assert_long_equal(sigaction(SIGINT, &original, NULL), 0);
}
