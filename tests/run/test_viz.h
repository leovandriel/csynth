#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include <fcntl.h>
#include <stdlib.h>

#include "../../src/func/comp/seq.h"
#include "../../src/func/control/keys.h"
#include "../../src/func/monitor/observe.h"
#include "../../src/func/op/ops.h"
#include "../../src/func/time/times.h"
#include "../../src/io/sampler.h"
#include "../../src/run/terminal_run.h"
#include "../../src/run/viz.h"
#include "../util/test.h"

static void test_viz_close(RunLoop loop, RunLoop interrupt, int master)
{
    Viz *view = loop.context;
    SDL_Event tab = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_TAB}};
    SDL_Event close_event = {.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_CLOSE}};
    assert_long_equal(SDL_PushEvent(&close_event), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_null(view->display.window);
    // Closing the last window can also queue SDL_QUIT. Keep servicing the
    // application without touching the discarded renderer or changing tabs.
    SDL_Event quit = {.type = SDL_QUIT};
    assert_long_equal(SDL_PushEvent(&quit), 1);
    assert_long_equal(SDL_PushEvent(&tab), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_long_equal(view->display.active, 0);
    SDL_Event ctrl_c = {.key = {.type = SDL_KEYDOWN, .keysym = {.sym = SDLK_c, .mod = KMOD_CTRL}}};
    assert_long_equal(SDL_PushEvent(&ctrl_c), 1);
    assert_long_equal(loop.tick(view).run, csBreak);
    assert_long_equal(interrupt.tick(NULL).run, csContinue);
    assert_long_equal(raise(SIGINT), 0);
    assert_long_equal(interrupt.tick(NULL).run, csBreak);
    interrupt.free(NULL);

    assert_long_equal(write(master, "\033[A", 3), 3);
    assert_long_equal(loop.tick(view).run, csContinue);
    struct termios term;
    // Some terminals deliver Ctrl+C as a byte when ISIG is off.
    assert_long_equal(tcgetattr(STDIN_FILENO, &term), 0);
    term.c_lflag &= ~ISIG;
    assert_long_equal(tcsetattr(STDIN_FILENO, TCSANOW, &term), 0);
    assert_long_equal(write(master, "\003", 1), 1);
    assert_long_equal(loop.tick(view).run, csBreak);
    assert_long_equal(write(master, "\033", 1), 1);
    assert_long_equal(loop.tick(view).run, csBreak);
    run_loop_free(1, &loop, 1);
    assert_long_equal(SDL_WasInit(SDL_INIT_VIDEO), 0);
    assert_long_equal(tcgetattr(STDIN_FILENO, &term), 0);
    assert(term.c_lflag & ICANON);
    assert(term.c_lflag & ECHO);
}

static void test_viz_controls(void)
{
    Keys keys = {0};
    double level = .25;
    Sampler *sampler = sampler_create(48000, ARGS_FUNC(mute(&keys, 'm', field(&level))));
    RunLoop loop = viz_keys(&keys, row(slider("level", &level), button("mute", 'm')));
    Viz *run = loop.context;
    VizRender *view = &run->display;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(view->items[0].panel.control.position, .25);
    assert_null(view->items[0].signal);
    assert_null(view->items[1].signal);
    control_queue_start();

    SDL_Rect track = viz_render_control_rect(view, &view->items[0]);
    SDL_Rect mute_box = viz_render_control_rect(view, &view->items[1]);
    SDL_Event click = {.button = {.type = SDL_MOUSEBUTTONDOWN, .button = SDL_BUTTON_LEFT, .x = mute_box.x + 4, .y = mute_box.y + 4}};
    SDL_Event up = {.button = {.type = SDL_MOUSEBUTTONUP, .button = SDL_BUTTON_LEFT}};
    SDL_PushEvent(&click);
    SDL_PushEvent(&up);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(keys.presses['m'], 0);
    sample_t sample;
    control_queue_drain();
    sampler_sample(sampler, 1, &sample);
    assert_double_equal(keys.presses['m'], 1);
    assert_long_equal(sample, 0);

    // Drag past the end and back. A motion after release must have no effect.
    click.button.x = track.x;
    SDL_Event move = {.motion = {.type = SDL_MOUSEMOTION, .x = track.x + track.w + 5}};
    SDL_PushEvent(&click);
    SDL_PushEvent(&move);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(level, .25);
    control_queue_drain();
    sampler_sample(sampler, 1, &sample);
    assert_double_equal(level, 1);
    assert_long_equal(sample, 0);
    move.motion.x = track.x + track.w / 2;
    SDL_PushEvent(&move);
    SDL_PushEvent(&up);
    move.motion.x = track.x;
    SDL_PushEvent(&move);
    SDL_Event press = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_m}};
    SDL_PushEvent(&press);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_drain();
    sampler_sample(sampler, 1, &sample);
    assert_double_equal(level, .5);
    assert_double_equal(keys.presses['m'], 2);
    assert_long_equal(sample, sampler_quantize(.5));

    control_queue_stop();
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();
}

static void test_viz_dials(void)
{
    double level = .25, wheel = 0;
    RunLoop loop = viz(row(dial("level", &level), bend_wheel(&wheel)));
    Viz *run = loop.context;
    VizRender *view = &run->display;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_start();

    // A dial that is too small to draw must not accept a drag either.
    int height = view->height;
    view->height = 72;
    viz_render_click(view, view->width / 4, 24);
    assert_null(view->pressed);
    view->height = height;

    SDL_Event click = {.button = {.type = SDL_MOUSEBUTTONDOWN, .button = SDL_BUTTON_LEFT, .x = view->width / 4, .y = 100}};
    SDL_Event move = {.motion = {.type = SDL_MOUSEMOTION, .x = click.button.x + 30, .y = 70}};
    SDL_Event up = {.button = {.type = SDL_MOUSEBUTTONUP, .button = SDL_BUTTON_LEFT}};
    SDL_PushEvent(&click);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_drain();
    assert_double_equal(level, .25);
    SDL_PushEvent(&move);
    SDL_PushEvent(&up);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(level, .25);
    control_queue_drain();
    assert_double_equal(level, .65);

    click.button.x = view->width * 3 / 4;
    for (int i = 0; i < 2; i++)
    {
        move.motion.y = click.button.y + (i ? 75 : -75);
        SDL_PushEvent(&click);
        SDL_PushEvent(&move);
        assert_long_equal(loop.tick(run).run, csContinue);
        control_queue_drain();
        assert_double_equal(wheel, i ? -1 : 1);
        SDL_Event lost = {.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_FOCUS_LOST}};
        SDL_PushEvent(i ? &lost : &up);
        assert_long_equal(loop.tick(run).run, csContinue);
        control_queue_drain();
        assert_double_equal(wheel, 0);
    }
    control_queue_stop();
    run_loop_free(1, &loop, 1);
}

static void test_viz_piano(void)
{
    Keys keys = {0};
    const char *map = "zsxdcvgbhnjmq2w3er5t6y7ui";
    RunLoop loop = viz_keys(&keys, keybed(map));
    Viz *run = loop.context;
    VizRender *view = &run->display;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_start();

    SDL_Rect box = viz_render_control_rect(view, view->items);
    // Both octaves share the C-sharp seam pattern. The last white key is C6.
    assert_long_equal(viz_render_piano_hit(box, map, box.x + box.w / 2, box.y + box.h - 5), 'q');
    assert_long_equal(viz_render_piano_hit(box, map, box.x + 8 * box.w / 15, box.y + 5), '2');
    assert_long_equal(viz_render_piano_hit(box, map, box.x + box.w - 1, box.y + 5), 'i');
    assert_long_equal(viz_render_piano_hit(box, map, box.x + box.w, box.y + 5), 0);
    SDL_Event press = {.key = {.type = SDL_KEYDOWN, .keysym.sym = 'z'}};
    SDL_Event release = {.key = {.type = SDL_KEYUP, .keysym.sym = 'z'}};
    SDL_Event click = {.button = {.type = SDL_MOUSEBUTTONDOWN, .button = SDL_BUTTON_LEFT, .x = box.x + box.w / 30, .y = box.y + box.h - 5}};
    SDL_Event move = {.motion = {.type = SDL_MOUSEMOTION, .x = box.x + box.w / 15, .y = box.y + 5}};
    SDL_Event up = {.button = {.type = SDL_MOUSEBUTTONUP, .button = SDL_BUTTON_LEFT}};

    // A tap within one audio block still counts.
    SDL_PushEvent(&press);
    SDL_PushEvent(&release);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(keys.presses['z'], 0);
    control_queue_drain();
    assert_double_equal(keys.presses['z'], 1);
    assert_double_equal(keys.down['z'], 0);

    // Hold C with both inputs, slide the mouse to C sharp, then release it.
    SDL_PushEvent(&press);
    press.key.repeat = 1;
    SDL_PushEvent(&press);
    SDL_PushEvent(&click);
    SDL_PushEvent(&move);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_drain();
    assert_double_equal(keys.presses['z'], 2);
    assert_double_equal(keys.down['z'], 1);
    assert_double_equal(keys.down['s'], 1);
    SDL_PushEvent(&up);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_drain();
    assert_double_equal(keys.down['s'], 0);
    assert_double_equal(keys.down['z'], 1);

    // Z, Q and I can sound together when all three presses reach SDL.
    press.key.repeat = 0;
    press.key.keysym.sym = 'q';
    SDL_PushEvent(&press);
    press.key.keysym.sym = 'i';
    SDL_PushEvent(&press);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_drain();
    assert(keys.down['z'] && keys.down['q'] && keys.down['i']);

    SDL_Event lost = {.window = {.type = SDL_WINDOWEVENT, .event = SDL_WINDOWEVENT_FOCUS_LOST}};
    SDL_PushEvent(&lost);
    assert_long_equal(loop.tick(run).run, csContinue);
    control_queue_drain();
    assert(!keys.down['z'] && !keys.down['q'] && !keys.down['i']);
    control_queue_stop();
    run_loop_free(1, &loop, 1);
}

static void test_viz_attack(void)
{
    Trace kick = {0};
    func shared = share(observe(&kick, _(-.5)));
    Sampler *sampler = sampler_create(48000, ARGS_FUNC(shared, mul_(.5, shared)));
    assert_not_null(sampler);
    RunLoop loop = viz(row(plot(&kick, "kick"), attack(&kick, "hit")));
    Viz *view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    assert_ptr_equal(view->display.items[0].signal, view->display.items[1].signal);
    assert_null(view->display.signals->next);
    assert_null(view->display.items[1].signal->window);
    assert_not_null(view->display.signals->attack);
    sample_t samples[2 * 2400];
    sampler_sample(sampler, 2400, samples);
    assert_long_equal(samples[0], sampler_quantize(-.5));
    assert_long_equal(samples[1], sampler_quantize(-.25));
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(fabs(view->display.signals->start - 1. / 48000) < 1e-12);
    assert_double_equal(view->display.signals->peak, .5);
    assert_double_equal(view->display.signals->attack[PANEL_COLUMNS - 1].low, -.5);
    assert_double_equal(view->display.items[0].history[0].low, -.5);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();
}

static void test_viz_draw_mix(VizRender *view, const PanelView *plot)
{
    assert_long_equal(view->active, 2);
    assert(SDL_RenderIsClipEnabled(view->renderer));
    assert_double_equal(plot->history[0].high, .125);
}

static void test_viz_tabs(void)
{
    Trace tone = {0}, mix = {0};
    VizPanel custom = plot(&mix, "mix");
    custom.draw = test_viz_draw_mix;
    VizPanel magnitude = spectrum(&tone, "tone");
    magnitude.color = 0xffb39fff;
    RunLoop loop = viz_time(2, tab("overview", plot(&tone, "tone"), scope(&tone, "tone")),
                            tab_time("detail", 1, row(magnitude, plot(&tone, "tone"))),
                            tab("mix", scope(&mix, "mix"), custom));
    Viz *run = loop.context;
    VizRender *view = &run->display;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_long_equal(view->page_count, 3);
    assert_long_equal(view->active, 0);
    assert_ptr_equal(view->items[1].signal->window, view->items[2].signal->window);
    assert_ptr_equal(view->items[0].signal, view->items[2].signal);
    assert_long_equal(view->items[2].panel.color, magnitude.color);
    assert_long_equal(view->items[1].panel.color, view->items[1].signal->color);
    assert(view->items[1].panel.color != magnitude.color);
    assert_long_equal(view->pages[1].first, 2);
    assert_long_equal(view->pages[1].end, 4);
    assert_double_equal(view->items[2].box.right, .5);
    assert_double_equal(view->items[4].box.bottom, .5);
    assert_double_equal(view->pages[2].seconds, 2);
    for (int i = 1; i <= 1000; i++)
    {
        trace_write(&tone, i / 48000., .25);
        trace_write(&mix, i / 48000., .125);
    }
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_long_equal(view->items[0].column, 8);
    assert_long_equal(view->items[3].column, 16);
    assert_long_equal(view->items[5].column, 8);
    assert_double_equal(view->items[5].history[0].high, .125);
    assert_ptr_equal(view->items[4].signal, view->items[5].signal);

    SDL_Event next = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_TAB}};
    for (int i = 1; i <= 3; i++)
    {
        assert_long_equal(SDL_PushEvent(&next), 1);
        assert_long_equal(loop.tick(run).run, csContinue);
        assert_long_equal(view->active, i % 3);
    }
    next.key.keysym.mod = KMOD_SHIFT;
    assert_long_equal(SDL_PushEvent(&next), 1);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_long_equal(view->active, 2);
    next.key.repeat = 1;
    assert_long_equal(SDL_PushEvent(&next), 1);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_long_equal(view->active, 2);
    SDL_Event click = {.button = {.type = SDL_MOUSEBUTTONDOWN, .button = SDL_BUTTON_LEFT, .x = 125, .y = 16}};
    assert_long_equal(SDL_PushEvent(&click), 1);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_long_equal(view->active, 1);
    click.button.x = 5;
    click.button.y = VIZ_TAB_HEIGHT;
    assert_long_equal(SDL_PushEvent(&click), 1);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_long_equal(view->active, 1);
    assert_long_equal(view->items[3].column, 16);
    run_loop_free(1, &loop, 1);

    logger_set_level(LoggerLevelMute);
    RunLoop invalid[] = {viz(tab("a", plot(&tone, "tone")), plot(&tone, "tone")),
                         viz(row(tab("nested", plot(&tone, "tone")))),
                         viz(tab("", plot(&tone, "tone"))),
                         viz(tab_time("bad", -1, plot(&tone, "tone"))),
                         viz(button("no keys", 'm')),
                         viz(keybed("z")),
                         viz_keys(&(Keys){0}, keybed("")),
                         viz_keys(&(Keys){0}, keybed("\xff")),
                         viz(slider("missing", NULL)),
                         viz(slider("range", &(double){2})),
                         viz(dial("missing", NULL)),
                         viz(bend_wheel(&(double){1})),
                         viz(tab("empty")), viz(), viz(plot(NULL, "x")), viz(plot(&tone, NULL)),
                         viz(spectrum_(&tone, "x", -1)), viz(plot_(&tone, "x", 1, 1))};
    for (size_t i = 0; i < ARRAY_SIZE(invalid); i++)
    {
        assert_long_equal(invalid[i].init(invalid[i].context), csErrorInvalidArgument);
        run_loop_free(1, &invalid[i], 0);
    }
    logger_set_level(LOGGER_LEVEL_DEFAULT);
}

static void test_viz_timing(void)
{
    // The same name on two traces is fine. A plot and gauge share one reader.
    Trace a = {0}, b = {0};
    RunLoop loop = viz_time(3, plot(&a, "voice"), plot(&b, "voice"), gauge_(&a, "gain", 0, 1));
    Viz *run = loop.context;
    assert_long_equal(loop.init(run), csErrorNone);
    PanelView *items = run->display.items;
    assert_ptr_equal(items[2].signal, items[0].signal);
    assert_null(items[0].signal->window);
    assert(isnan(items[0].signal->latest));
    trace_write(&a, 1. / 256, .1);
    trace_write(&a, 1. / 256, .9);
    trace_write(&b, 3. / 256, 1);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(items[0].history[1].low, .1);
    assert_double_equal(items[0].history[1].high, .9);
    assert_double_equal(items[2].signal->latest, .9);
    assert(!items[0].history[2].present && !items[0].history[3].present);
    assert_long_equal(items[0].column, 3);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_long_equal(items[0].column, 3);
    trace_write(&a, 2. / 256, .25);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(items[0].history[2].low, .25);
    trace_write(&a, 1e6, .5);
    assert_long_equal(loop.tick(run).run, csContinue);
    for (int i = 0; i < PANEL_COLUMNS; i++)
    {
        assert(!items[1].history[i].present);
        assert(items[0].history[i].present == (i == (int)(items[0].column % PANEL_COLUMNS)));
    }
    run_loop_free(1, &loop, 1);
}

static void test_viz_keys(void)
{
    atomic_uchar down[128] = {0};
    RunLoop loop = viz(piano_keys(down));
    Viz *run = loop.context;
    assert_long_equal(loop.init(run), csErrorNone);
    PanelView *items = run->display.items;
    assert(items[0].panel.notes == down);
    assert_null(items[0].signal);
    assert_null(items[0].history);
    atomic_store(&down[61], 90);
    viz_render_draw(&run->display);
    run_loop_free(1, &loop, 1);
}

static void test_viz_terminal(int master, bool window_first)
{
    Keys window = {0}, terminal = {0};
    RunLoop view = viz_keys(&window, button("play", 'x'));
    RunLoop reader = computer(&terminal);
    RunLoop loops[] = {window_first ? view : reader, window_first ? reader : view};
    for (int i = 0; i < 2; i++)
    {
        assert_long_equal(loops[i].init(loops[i].context), csErrorNone);
    }
    struct termios term;
    assert_long_equal(tcgetattr(STDIN_FILENO, &term), 0);
    assert(!(term.c_lflag & (ICANON | ECHO)));
    assert_long_equal(term.c_cc[VMIN], 0);
    assert_long_equal(term.c_cc[VTIME], 0);
    assert_long_equal(reader.tick(reader.context).run, csContinue);
    // Poll the window first: the explicit reader must still own stdin.
    assert_long_equal(write(master, "z", 1), 1);
    SDL_Event press = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_x}};
    assert_long_equal(SDL_PushEvent(&press), 1);
    assert_long_equal(view.tick(view.context).run, csContinue);
    assert_long_equal(reader.tick(reader.context).run, csContinue);
    assert_double_equal(window.presses['x'], 1);
    assert_double_equal(window.presses['z'], 0);
    assert_double_equal(terminal.presses['z'], 1);
    assert_double_equal(terminal.presses['x'], 0);
    assert_long_equal(write(master, "\033", 1), 1);
    assert_long_equal(reader.tick(reader.context).run, csBreak);
    run_loop_free(2, loops, 2);
    assert_long_equal(tcgetattr(STDIN_FILENO, &term), 0);
    assert(term.c_lflag & ICANON);
    assert(term.c_lflag & ECHO);
}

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

    // A failed video startup must allow a retry.
    SDL_setenv("SDL_VIDEODRIVER", "missing", 1);
    logger_set_level(LoggerLevelMute);
    Trace tone = {0};
    RunLoop missing = viz(plot(&tone, "tone"));
    assert_long_equal(missing.init(missing.context), csErrorDisplay);
    run_loop_free(1, &missing, 0);
    logger_set_level(LOGGER_LEVEL_DEFAULT);

    // Exercise the actual SDL event loop without a display or sound card.
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_RENDER_DRIVER", "software", 1);
    RunLoop interrupt = interrupt_run();
    assert_long_equal(interrupt.init(NULL), csErrorNone);
    RunLoop loop = viz(scope(&tone, "tone"), spectrogram(&tone, "tone"));
    Viz *view = loop.context;
    assert_not_null(view);
    assert_long_equal(loop.init(view), csErrorNone);
    for (int i = 0; i < PANEL_WINDOW; i++)
    {
        trace_write(&tone, i / 48000., .5 * sin(2 * PI * i / 32));
    }
    assert_long_equal(loop.tick(view).run, csContinue);
    PanelView *items = view->display.items;
    assert_ptr_equal(items[0].signal->window, items[1].signal->window);
    assert_double_equal(items[0].signal->window->samples[8], .5);
    assert(items[0].signal->window->bins[PANEL_WINDOW / 32] > .1);
    assert_double_equal(items[0].signal->tick, 1. / 48000);
    assert(items[1].column > 0);

    test_viz_close(loop, interrupt, master);
    test_viz_terminal(master, true);
    test_viz_terminal(master, false);
    test_viz_controls();
    test_viz_dials();
    test_viz_piano();
    test_viz_attack();
    test_viz_tabs();
    test_viz_timing();
    test_viz_keys();

    // Nested observations follow the same sampler, without a player.
    Trace in = {0}, out = {0};
    func signal = observe(&out, observe(&in, _(.25)));
    Sampler *sampler = sampler_create(44100, ARGS_FUNC(signal));
    assert_not_null(sampler);
    Keys keys = {0};
    loop = viz_keys(&keys, plot(&in, "in"), plot(&out, "out"));
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    SDL_Event press = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_q}};
    control_queue_start();
    assert_long_equal(write(master, "z", 1), 1);
    assert_long_equal(SDL_PushEvent(&press), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_double_equal(keys.presses['q'], 0);
    sample_t samples[PANEL_WINDOW];
    control_queue_drain();
    sampler_sample(sampler, PANEL_WINDOW, samples);
    assert_double_equal(keys.presses['q'], 1);
    assert_double_equal(keys.presses['z'], 1);
    control_queue_stop();
    assert_long_equal(samples[0], sampler_quantize(.25));
    assert_long_equal(view->display.count, 2);
    assert(!strcmp(view->display.items[0].panel.name, "in"));
    assert(!strcmp(view->display.items[1].panel.name, "out"));
    assert_long_equal(loop.tick(view).run, csContinue);
    SDL_Event next = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_TAB}};
    assert_long_equal(SDL_PushEvent(&next), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_long_equal(view->display.active, 0);
    SDL_Event escape = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_ESCAPE}};
    assert_long_equal(SDL_PushEvent(&escape), 1);
    assert_long_equal(loop.tick(loop.context).run, csBreak);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();

    // The first voice starts later. Resizing preserves both histories.
    Trace first = {0}, second = {0};
    func delayed = seq_abs_create(ARGS_FUNC(_(.001), _(1), observe(&first, _(.75))));
    sampler = sampler_create(48000, ARGS_FUNC(delayed, observe(&second, _(.75))));
    loop = viz(row(column(plot(&first, "first"), plot(&second, "second")), spectrogram(&second, "second")));
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    items = view->display.items;
    assert_ptr_equal(items[1].signal, items[2].signal);
    sampler_sample(sampler, 800, samples);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(!items[0].history[0].present);
    assert_double_equal(items[1].history[0].high, .75);
    uint64_t used = items[1].column;
    assert(used > 0);
    SDL_SetWindowSize(view->display.window, 511, 625);
    // Some renderers apply the resize on the next present.
    for (int i = 0; i < 5 && view->display.width != 511; i++)
    {
        assert_long_equal(loop.tick(view).run, csContinue);
    }
    assert_long_equal(view->display.width, 511);
    assert_long_equal(view->display.height, 625);
    assert_long_equal(items[1].column, used);
    assert_double_equal(view->display.items[1].history[0].high, .75);
    SDL_Rect a = viz_render_rect(view->display.items[0].box, 511, 601);
    SDL_Rect b = viz_render_rect(view->display.items[1].box, 511, 601);
    SDL_Rect c = viz_render_rect(view->display.items[2].box, 511, 601);
    assert_long_equal(a.h, b.y);
    assert_long_equal(b.y + b.h, c.h);
    assert_long_equal(b.w, c.x);
    assert_long_equal(c.x + c.w, 511);
    sampler_sample(sampler, 800, samples);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_double_equal(items[0].history[items[0].column].high, .75);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();
    close(master);
}
