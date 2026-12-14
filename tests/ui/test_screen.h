#include "../../src/ui/screen.h"
#include "../util/test.h"

void test_screen(void)
{
    // Invalid dimensions must fail before SDL opens a window.
    RenderPipe pipe = {.width = 20};
    ScreenContext context = {.pipe = &pipe};
    assert_long_equal(screen_init(&context), csErrorInvalidArgument);
    pipe.height = 1;
    pipe.width = SIZE_MAX;
    assert_long_equal(screen_init(&context), csErrorInvalidArgument);
    assert_null(pipe.context);
}
