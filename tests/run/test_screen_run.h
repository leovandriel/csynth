#include "../../src/run/screen_run.h"
#include "../util/test.h"

void test_screen_run(void)
{
    RenderPipe pipe = {0};
    RunLoop loop = screen_run(&pipe);
    ScreenContext *screen = loop.context;
    assert_ptr_equal(screen->pipe, &pipe);
    assert_long_equal(loop.init(screen), csErrorInvalidArgument);
    run_loop_free(1, &loop, 0);
}
