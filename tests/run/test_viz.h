#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include <fcntl.h>
#include <stdlib.h>

#include "../../src/run/viz.h"
#include "../util/test.h"

void test_viz(void)
{
    // Give the loop its own terminal so it never reads the developer's keys.
    int master = posix_openpt(O_RDWR | O_NOCTTY);
    assert(master >= 0);
    assert_long_equal(grantpt(master), 0);
    assert_long_equal(unlockpt(master), 0);
    int slave = open(ptsname(master), O_RDWR | O_NOCTTY | O_CLOEXEC);
    assert(slave >= 0);
    assert_long_equal(dup2(slave, STDIN_FILENO), STDIN_FILENO);
    close(slave);

    // Exercise the actual SDL event loop without a display or sound card.
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_RENDER_DRIVER", "software", 1);
    RunLoop loop = viz();
    Viz *view = loop.context;
    assert_not_null(view);
    assert_long_equal(loop.init(view), csErrorNone);
    sample_t samples[2 * VIZ_WINDOW];
    for (int i = 0; i < VIZ_WINDOW; i++)
    {
        samples[2 * i] = (sample_t)(16000 * sin(2 * PI * i / 32));
        samples[2 * i + 1] = (sample_t)-samples[2 * i];
    }
    monitor_write(samples, VIZ_WINDOW, 2);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_long_equal(view->filled, VIZ_WINDOW / VIZ_HOP);
    assert_double_equal(view->samples[0][8], 16000.0 / 32768);
    assert_double_equal(view->samples[1][8], -16000.0 / 32768);

    SDL_Event tab = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_TAB}};
    assert_long_equal(SDL_PushEvent(&tab), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(view->scope);
    tab.key.repeat = 1;
    assert_long_equal(SDL_PushEvent(&tab), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(view->scope);
    tab.key.repeat = 0;
    assert_long_equal(SDL_PushEvent(&tab), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(!view->scope);

    SDL_Event close_event = {.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_CLOSE}};
    assert_long_equal(SDL_PushEvent(&close_event), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_null(view->window);
    assert_long_equal(write(master, "\033[A", 3), 3);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_long_equal(write(master, "\033", 1), 1);
    assert_long_equal(loop.tick(view).run, csBreak);
    run_loop_free(1, &loop, 1);
    struct termios term;
    assert_long_equal(tcgetattr(STDIN_FILENO, &term), 0);
    assert(term.c_lflag & ICANON);
    assert(term.c_lflag & ECHO);

    loop = viz();
    assert_long_equal(loop.init(loop.context), csErrorNone);
    SDL_Event escape = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_ESCAPE}};
    assert_long_equal(SDL_PushEvent(&escape), 1);
    assert_long_equal(loop.tick(loop.context).run, csBreak);
    run_loop_free(1, &loop, 1);
    close(master);
}
