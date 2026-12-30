#include "../../src/run/terminal_run.h"
#include "../util/test.h"

static int received_key;

static void handle_key(ControlEvent *event, __U void *context)
{
    received_key = event->key.keyboard;
}

void test_terminal_run(void)
{
    ControlEventContext listener = {.handle_event = handle_key};
    assert_long_equal(control_event_add(&listener), csErrorNone);
    Keys keys = {0};
    RunLoop loop = terminal_run_with(&keys, 'q');
    // Feed one byte at a time, without changing the user's terminal mode.
    assert_long_equal(ungetc('a', stdin), 'a');
    assert_long_equal(loop.tick(loop.context).run, csContinue);
    assert_long_equal(received_key, 'a');
    assert_double_equal(keys.presses['a'], 1);
    assert_long_equal(ungetc('q', stdin), 'q');
    assert_long_equal(loop.tick(loop.context).run, csBreak);
    assert_long_equal(received_key, 'a');
    run_loop_free(1, &loop, 0);
    assert_long_equal(control_event_remove(&listener), csErrorNone);
    assert_long_equal(control_event_count(), 0);
}
