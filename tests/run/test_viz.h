#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include <fcntl.h>
#include <stdlib.h>

#include "../../src/func/comp/seq.h"
#include "../../src/func/control/keys.h"
#include "../../src/func/monitor/fps.h"
#include "../../src/func/op/ops.h"
#include "../../src/func/time/times.h"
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
    assert(!atomic_load(&monitor_global.active));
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
    RunLoop loop = viz_keys(&keys, row(slider("level", &level), button("mute", 'm')), scope(viz_mix()));
    Viz *run = loop.context;
    VizRender *view = &run->display;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(view->items[0].panel.slider.position, .25);
    assert_null(view->items[0].window);
    assert_null(view->items[1].window);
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
    player_callback(NULL, &sample, 1, NULL, 0, sampler);
    assert_double_equal(keys.presses['m'], 1);
    assert_long_equal(sample, 0);

    // Drag past the end and back. A motion after release must have no effect.
    click.button.x = track.x;
    SDL_Event move = {.motion = {.type = SDL_MOUSEMOTION, .x = track.x + track.w + 5}};
    SDL_PushEvent(&click);
    SDL_PushEvent(&move);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(level, .25);
    player_callback(NULL, &sample, 1, NULL, 0, sampler);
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
    player_callback(NULL, &sample, 1, NULL, 0, sampler);
    assert_double_equal(level, .5);
    assert_double_equal(keys.presses['m'], 2);
    assert_long_equal(sample, sampler_quantize(.5));

    control_queue_stop();
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();
}

static void test_viz_attack(void)
{
    // Label inside share to observe the single source feeding both channels.
    func kick = label("kick", _(-.5));
    func shared = share(kick);
    assert_not_null(shared);
    // An unrelated sampler and unused duplicate name must not affect live lookup.
    Sampler *offline = sampler_create(48000, ARGS_FUNC(shared, label("kick", _(1))));
    assert_not_null(offline);
    Sampler *sampler = trace_buffer_sampler(48000, ARGS_FUNC(shared, mul_(.5, shared)));
    assert_not_null(sampler);
    RunLoop loop = viz(row(plot(kick), attack("kick")));
    Viz *view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    assert_null(view->display.items[0].signal->next);
    assert_ptr_equal(view->display.items[0].signal, view->display.items[1].signal);
    assert_long_equal(view->display.items[0].color, view->display.items[1].color);
    assert_null(view->display.items[1].window);
    assert(view->display.items[0].attack == &view->display.items[1]);
    sample_t samples[2 * 2400];
    player_callback(NULL, samples, 2400, NULL, 0, sampler);
    assert_long_equal(samples[0], sampler_quantize(-.5));
    assert_long_equal(samples[1], sampler_quantize(-.25));
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(fabs(view->display.items[1].age - .05) < 1e-12);
    assert_double_equal(view->display.items[1].peak, .5);
    assert_double_equal(view->display.items[1].history[PANEL_COLUMNS - 1].low, -.5);
    assert_double_equal(view->display.items[0].history[0].low, -.5);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    sampler_free(offline);
    func_free();
}

static void test_viz_tabs(void)
{
    func signal = label("tone", _(.25));
    Sampler *sampler = trace_buffer_sampler(48000, ARGS_FUNC(signal));
    RunLoop loop = viz_time(2, tab("overview", plot(signal), scope(signal)),
                            tab_time("detail", 1, row(spectrum(signal), plot(signal))),
                            tab("mix", scope(viz_mix()), plot(viz_mix())));
    Viz *run = loop.context;
    VizRender *view = &run->display;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_long_equal(view->page_count, 3);
    assert_long_equal(view->active, 0);
    assert_ptr_equal(view->items[1].window, view->items[2].window);
    assert_long_equal(view->items[0].color, view->items[2].color);
    assert_long_equal(view->pages[1].first, 2);
    assert_long_equal(view->pages[1].end, 4);
    assert_double_equal(view->items[2].box.right, .5);
    assert_double_equal(view->items[4].box.bottom, .5);
    assert_double_equal(view->pages[2].seconds, 2);
    sample_t samples[1000];
    player_callback(NULL, samples, 1000, NULL, 0, sampler);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_long_equal(view->pages[0].used, 8);
    assert_long_equal(view->pages[1].used, 16);
    assert_long_equal(view->items[1].window->offset, 1000);
    assert_double_equal(view->items[3].history[0].high, .25);
    assert_double_equal(view->items[5].history[0].high, samples[0] / 32768.0);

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
    assert_long_equal(view->pages[1].used, 16);
    run_loop_free(1, &loop, 1);

    logger_set_level(LoggerLevelMute);
    RunLoop invalid[] = {viz(tab("a", plot(signal)), plot(signal)),
                         viz(row(tab("nested", plot(signal)))),
                         viz(tab("", plot(signal))),
                         viz(tab_time("bad", -1, plot(signal))),
                         viz(button("no keys", 'm')),
                         viz(slider("missing", NULL)),
                         viz(slider("range", &(double){2})),
                         viz(tab("empty"))};
    for (size_t i = 0; i < ARRAY_SIZE(invalid); i++)
    {
        assert_long_equal(invalid[i].init(invalid[i].context), csErrorInvalidArgument);
        run_loop_free(1, &invalid[i], 0);
    }
    logger_set_level(LOGGER_LEVEL_DEFAULT);
    sampler_free(sampler);
    func_free();
}

static void test_viz_gauge(void)
{
    Func *gain = label("gain", _(.75));
    Func *f = label("tone", gain);
    Sampler *sampler = trace_buffer_sampler(48000, ARGS_FUNC(f));
    assert_not_null(sampler);
    RunLoop loop = viz(gauge_(gain, 0, 1), row(gauge(f), plot(f)));
    Viz *run = loop.context;
    assert_long_equal(loop.init(run), csErrorNone);
    PanelView *items = run->display.items;
    assert_null(items[0].signal->samples);
    assert_null(items[0].window);
    assert_ptr_equal(items[1].signal, items[2].signal);
    assert_not_null(items[1].signal->samples);
    sample_t samples[512];
    player_callback(NULL, samples, 512, NULL, 0, sampler);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert_double_equal(atomic_load(&items[0].signal->latest), .75);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();
}

static void test_viz_diagnostics(void)
{
    Func *f = fps_create("cost", label("signal", _(.5)));
    Sampler *sampler = trace_buffer_sampler(44100, ARGS_FUNC(f));
    RunLoop loop = viz();
    Viz *run = loop.context;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_long_equal(run->display.count, 1);
    assert_string_equal(run->display.items[0].panel.source.name, "signal");
    run_loop_free(1, &loop, 1);

    loop = viz(gauge("cost"));
    run = loop.context;
    assert_long_equal(loop.init(run), csErrorNone);
    assert_ptr_equal(run->display.items[0].signal, trace_buffer_list->instances);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();
}

static void test_viz_keys(void)
{
    atomic_uchar down[128] = {0};
    RunLoop loop = viz(piano_keys(down), scope(viz_mix()));
    Viz *run = loop.context;
    assert_long_equal(loop.init(run), csErrorNone);
    PanelView *items = run->display.items;
    assert(items[0].panel.notes == down);
    assert_null(items[0].window);
    assert_null(items[0].history);
    assert_not_null(items[1].window);
    atomic_store(&down[61], 90);
    viz_render_push(&run->display, 0, (MonitorFrame){.tick = 1. / 44100});
    viz_render_draw(&run->display);
    run_loop_free(1, &loop, 1);
}

static void test_viz_terminal(int master, bool window_first)
{
    Keys window = {0}, terminal = {0};
    RunLoop view = viz_keys(&window);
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

    // A failed video startup must leave the monitor available for a retry.
    SDL_setenv("SDL_VIDEODRIVER", "missing", 1);
    logger_set_level(LoggerLevelMute);
    RunLoop missing = viz();
    assert_long_equal(missing.init(missing.context), csErrorDisplay);
    assert(!atomic_load(&monitor_global.active));
    run_loop_free(1, &missing, 0);
    logger_set_level(LOGGER_LEVEL_DEFAULT);

    // Exercise the actual SDL event loop without a display or sound card.
    SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
    SDL_setenv("SDL_RENDER_DRIVER", "software", 1);
    RunLoop interrupt = interrupt_run();
    assert_long_equal(interrupt.init(NULL), csErrorNone);
    RunLoop loop = viz();
    Viz *view = loop.context;
    assert_not_null(view);
    assert_long_equal(loop.init(view), csErrorNone);
    // No labels: one layout with a stereo scope and a spectrogram.
    sample_t samples[2 * PANEL_WINDOW];
    for (int i = 0; i < PANEL_WINDOW; i++)
    {
        samples[2 * i] = (sample_t)(16000 * sin(2 * PI * i / 32));
        samples[2 * i + 1] = (sample_t)-samples[2 * i];
    }
    monitor_write(samples, PANEL_WINDOW, 2);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_long_equal(view->display.page_count, 1);
    assert_long_equal(view->display.count, 2);
    assert_long_equal(view->display.items[0].panel.kind, PanelScope);
    assert_long_equal(view->display.items[1].panel.kind, PanelSpectrogram);
    PanelWindow *mix = view->display.items[0].window;
    assert_ptr_equal(mix, view->display.items[1].window);
    assert_double_equal(mix[0].samples[8], 16000.0 / 32768);
    assert_double_equal(mix[1].samples[8], -16000.0 / 32768);
    assert(mix->bins[PANEL_WINDOW / 32] > .1);
    assert(view->display.pages[0].used > 0);

    test_viz_close(loop, interrupt, master);
    test_viz_terminal(master, true);
    test_viz_terminal(master, false);
    test_viz_controls();
    test_viz_attack();
    test_viz_tabs();
    test_viz_gauge();
    test_viz_keys();
    test_viz_diagnostics();

    // label() can be nested. Both observe the samples the player computed.
    func signal = label("out", label("in", _(.25)));
    Sampler *sampler = trace_buffer_sampler(SAMPLE_RATE, ARGS_FUNC(signal));
    assert_not_null(sampler);
    Keys keys = {0};
    loop = viz_keys(&keys);
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    assert_long_equal(view->display.page_count, 1);
    SDL_Event press = {.key = {.type = SDL_KEYDOWN, .keysym.sym = SDLK_q}};
    control_queue_start();
    assert_long_equal(write(master, "z", 1), 1);
    assert_long_equal(SDL_PushEvent(&press), 1);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_double_equal(keys.presses['q'], 0);
    player_callback(NULL, samples, PANEL_WINDOW, NULL, 0, sampler);
    assert_double_equal(keys.presses['q'], 1);
    assert_double_equal(keys.presses['z'], 1);
    control_queue_stop();
    assert_long_equal(samples[0], sampler_quantize(.25));
    assert_long_equal(view->display.count, 2);
    assert(!strcmp(view->display.items[0].panel.source.name, "in"));
    assert(!strcmp(view->display.items[1].panel.source.name, "out"));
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

    // Four views share one capture and one analysis window.
    signal = label("bass", label("unused", _(2.5)));
    sampler = trace_buffer_sampler(48000, ARGS_FUNC(signal));
    loop = viz_time(2, plot_(signal, 0, 5), row(scope(signal), spectrum_("bass", 600)), spectrogram_(signal, 600));
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    assert_long_equal(view->display.count, 4);
    assert_long_equal(view->display.bands, 1);
    assert_long_equal(view->display.items[1].panel.kind, PanelScope);
    assert_long_equal(view->display.items[2].panel.kind, PanelSpectrum);
    assert_long_equal(view->display.items[3].panel.kind, PanelSpectrogram);
    assert_ptr_equal(view->display.items[0].signal, view->display.items[1].signal);
    assert_ptr_equal(view->display.items[1].window, view->display.items[2].window);
    assert_ptr_equal(view->display.items[1].window, view->display.items[3].window);
    assert_null(trace_buffer_list->next->instances->samples);
    player_callback(NULL, samples, 1000, NULL, 0, sampler);
    assert_long_equal(sampler->eval.gen_count, 3000);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_long_equal(view->display.pages[0].used, 8);
    assert_double_equal(view->display.items[1].window->samples[0], 2.5);
    assert_long_equal(view->display.items[1].window->offset, 1000);
    assert(view->display.items[1].window->current);
    assert_double_equal(view->display.tick, 1.0 / 48000);
    assert_long_equal(panel_y(view->display.items[0].panel, 2.5, 101), 50);
    run_loop_free(1, &loop, 1);
    player_callback(NULL, samples, 1000, NULL, 0, sampler);
    assert_long_equal(sampler->eval.gen_count, 6000);

    // At maximum zoom, advance a column per sample without an FFT per sample.
    loop = viz_time(.0001, spectrogram(signal));
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    player_callback(NULL, samples, 2, NULL, 0, sampler);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_double_equal(view->display.pages[0].seconds, PANEL_COLUMNS / 48000.0);
    assert_long_equal(view->display.pages[0].used, 2);
    assert_long_equal(view->display.pages[0].spectrum_age, 1);
    assert(!view->display.items[0].window->current);
    player_callback(NULL, samples, PANEL_WINDOW / 64 - 1, NULL, 0, sampler);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(view->display.items[0].window->current);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();

    // The first channel starts later. Its default plot stays empty while
    // the second channel is playing, even after resizing the nested layout.
    signal = label("voice", _(.75));
    func delayed = seq_abs_create(ARGS_FUNC(_(.001), _(1), signal));
    sampler = trace_buffer_sampler(48000, ARGS_FUNC(delayed, signal));
    loop = viz(row(column(plot(signal), plot(instance(signal, 1))), spectrogram(instance("voice", 1))));
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    assert_long_equal(view->display.count, 3);
    assert_ptr_equal(view->display.items[0].signal->next, view->display.items[1].signal);
    assert_ptr_equal(view->display.items[1].signal, view->display.items[2].signal);
    player_callback(NULL, samples, 800, NULL, 0, sampler);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert(!view->display.items[0].history[0].present);
    assert_double_equal(view->display.items[1].history[0].high, .75);
    int used = view->display.pages[0].used;
    assert(used > 0);
    SDL_SetWindowSize(view->display.window, 511, 625);
    // Some renderers apply the resize on the next present.
    for (int i = 0; i < 5 && view->display.width != 511; i++)
    {
        assert_long_equal(loop.tick(view).run, csContinue);
    }
    assert_long_equal(view->display.width, 511);
    assert_long_equal(view->display.height, 625);
    assert_long_equal(view->display.pages[0].used, used);
    assert_double_equal(view->display.items[1].history[0].high, .75);
    SDL_Rect a = viz_render_rect(view->display.items[0].box, 511, 601);
    SDL_Rect b = viz_render_rect(view->display.items[1].box, 511, 601);
    SDL_Rect c = viz_render_rect(view->display.items[2].box, 511, 601);
    assert_long_equal(a.h, b.y);
    assert_long_equal(b.y + b.h, c.h);
    assert_long_equal(b.w, c.x);
    assert_long_equal(c.x + c.w, 511);
    player_callback(NULL, samples, 800, NULL, 0, sampler);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_double_equal(view->display.items[0].history[view->display.pages[0].used - 1].high, .75);
    run_loop_free(1, &loop, 1);

    // A standalone scope and spectrum need no scrolling textures. Switching
    // the selected instance must also switch the analysis window.
    loop = viz(row(scope(instance("voice", 1)), spectrum(signal)));
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    assert_null(view->display.traces);
    assert(view->display.items[0].window != view->display.items[1].window);
    player_callback(NULL, samples, 800, NULL, 0, sampler);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_long_equal(view->display.items[0].window->offset, 800);
    assert_long_equal(view->display.items[1].window->offset, 800);
    assert_long_equal(panel_spectrum(&view->display.items[1], view->display.tick), PANEL_WINDOW / 2);
    run_loop_free(1, &loop, 1);

    logger_set_level(LoggerLevelMute);
    loop = viz(spectrum_(signal, -1));
    assert_long_equal(loop.init(loop.context), csErrorInvalidArgument);
    run_loop_free(1, &loop, 0);
    loop = viz(plot(instance(signal, 2)));
    assert_long_equal(loop.init(loop.context), csErrorNotFound);
    run_loop_free(1, &loop, 0);
    loop = viz(plot(delayed));
    assert_long_equal(loop.init(loop.context), csErrorNotFound);
    run_loop_free(1, &loop, 0);
    sampler_free(sampler);
    func_free();
    loop = viz(plot("missing"));
    assert_long_equal(loop.init(loop.context), csErrorNotFound);
    run_loop_free(1, &loop, 0);
    // A direct reference also works when the display name is ambiguous.
    signal = label("dup", _(.5));
    func other = label("dup", _(.25));
    func sequence = seq_abs_create(ARGS_FUNC(_(.001), _(0), signal, _(.1), signal));
    sampler = trace_buffer_sampler(48000, ARGS_FUNC(sequence, other));
    loop = viz(plot("dup"));
    assert_long_equal(loop.init(loop.context), csErrorInvalidArgument);
    run_loop_free(1, &loop, 0);
    logger_set_level(LOGGER_LEVEL_DEFAULT);
    loop = viz(plot(signal), plot(instance(signal, 1)), plot(other));
    view = loop.context;
    assert_long_equal(loop.init(view), csErrorNone);
    player_callback(NULL, samples, 800, NULL, 0, sampler);
    assert_long_equal(loop.tick(view).run, csContinue);
    assert_double_equal(view->display.items[0].history[0].high, .5);
    assert(!view->display.items[0].history[1].present);
    assert_double_equal(view->display.items[1].history[1].high, .5);
    assert_double_equal(view->display.items[2].history[1].high, .25);
    run_loop_free(1, &loop, 1);
    sampler_free(sampler);
    func_free();
    close(master);
}
