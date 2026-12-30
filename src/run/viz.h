#ifndef CSYNTH_VIZ_H
#define CSYNTH_VIZ_H

#ifdef __APPLE__
#include <dlfcn.h>
#include <objc/objc.h>
#endif

#include "../event/keyboard_input.h"
#include "../func/monitor/label.h"
#include "../ui/terminal.h"
#include "../ui/viz_render.h"
#include "./play.h"

// A reference identifies the label wrapper itself, even for duplicate
// display names. The selector runs once when constructing the view.
static inline VizSource viz_mix(void) { return (VizSource){.mix = true}; }
static inline VizSource viz_name(const char *name) { return (VizSource){.name = name}; }
static inline VizSource viz_reference(const Func *func) { return (VizSource){.func = func}; }
static inline VizSource viz_source(VizSource source) { return source; }
static inline VizSource viz_instance(VizSource source, size_t index)
{
    source.index = index;
    return source;
}

#define VIZ_SOURCE(x) _Generic((x), Func *: viz_reference, const Func *: viz_reference, VizSource: viz_source, default: viz_name)(x)
#define instance(x, i) viz_instance(VIZ_SOURCE(x), i)
#define plot_(x, lo, hi) ((VizPanel){.source = VIZ_SOURCE(x), .min = (lo), .max = (hi)})
#define gauge_(x, lo, hi) ((VizPanel){.source = VIZ_SOURCE(x), .kind = PanelGauge, .min = (lo), .max = (hi)})
#define gauge(x) gauge_(x, 0, 0)
#define plot(x) plot_(x, -1, 1)
#define attack(x) ((VizPanel){.source = VIZ_SOURCE(x), .kind = PanelAttack, .min = -1, .max = 1})
#define scope(x) ((VizPanel){.source = VIZ_SOURCE(x), .kind = PanelScope, .min = -1, .max = 1})
#define spectrum_(x, hz) ((VizPanel){.source = VIZ_SOURCE(x), .kind = PanelSpectrum, .max = (hz)})
#define spectrum(x) spectrum_(x, 0)
#define spectrogram_(x, hz) ((VizPanel){.source = VIZ_SOURCE(x), .max = (hz), .kind = PanelSpectrogram})
#define spectrogram(x) spectrogram_(x, 0)

/** Read the initial position before playback. During playback this slider
 * writes 0..1 to the caller's field on the audio thread. */
static inline VizPanel slider(const char *name, double *value)
{
    return (VizPanel){.kind = PanelSlider, .source.name = name, .slider = {value, value ? *value : 0}};
}

/** Send a press to the Keys passed to viz_keys. */
static inline VizPanel button(const char *name, int key)
{
    return (VizPanel){.kind = PanelButton, .source.name = name, .key = key};
}

// One velocity per key, from C-1 to G9. Keep the array alive during playback.
static inline VizPanel piano_keys(const atomic_uchar down[static 128])
{
    return (VizPanel){.kind = PanelKeys, .notes = down};
}

static inline VizPanel viz_group(bool horizontal, size_t count, const VizPanel *children)
{
    return (VizPanel){.horizontal = horizontal, .count = count, .children = children};
}

#define row(...) viz_group(true, ARGS_TYPE(VizPanel, __VA_ARGS__))
#define column(...) viz_group(false, ARGS_TYPE(VizPanel, __VA_ARGS__))

static inline VizPanel viz_tab(const char *title, double seconds, size_t count, const VizPanel *children)
{
    return (VizPanel){.title = title ? title : "", .seconds = seconds, .count = count, .children = children};
}

#define tab(name, ...) viz_tab(name, 0, ARGS_TYPE(VizPanel, __VA_ARGS__))
#define tab_time(name, seconds, ...) viz_tab(name, seconds, ARGS_TYPE(VizPanel, __VA_ARGS__))

typedef struct
{
    VizRender display;
    Keys *keys;
    Terminal terminal;
    double seconds;
    size_t requested;
    PanelLeaf panels[];
} Viz;

static void viz_destroy(VizRender *view)
{
    panel_free(view->items, view->count);
    viz_render_free(view);
}

static void viz_close(VizRender *view)
{
    if (view->window)
    {
        monitor_stop();
        viz_destroy(view);
    }
}

static void viz_free(void *context)
{
    Viz *view = context;
    viz_close(&view->display);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    terminal_close(&view->terminal);
}

// Resolve the default layout after the player has built the live generators.
static csError viz_bind(Viz *run)
{
    VizRender *view = &run->display;
    if (!isfinite(run->seconds) || run->seconds <= 0 || !view->page_count)
    {
        return error_type(csErrorInvalidArgument);
    }
    int labels = 0;
    if (!run->requested)
    {
        for (LabelTrack *t = trace_buffer_list; t; t = t->next)
        {
            labels += t->source && t->instances;
        }
    }
    view->count = run->requested ? (int)run->requested : (labels ? labels : 2);
    view->pages = calloc_(view->page_count, sizeof(VizPage));
    view->items = calloc_(view->count, sizeof(PanelView));
    if (!view->items || !view->pages)
    {
        return csErrorMemoryAlloc;
    }
    VizPage *page = view->pages;
    page->seconds = run->seconds;
    if (run->requested)
    {
        for (int i = 0; i < view->count; i++)
        {
            PanelLeaf leaf = run->panels[i];
            if (leaf.panel.title)
            {
                if (i)
                {
                    page->end = i;
                    page++;
                }
                page->first = i;
                page->title = leaf.panel.title;
                page->seconds = leaf.panel.seconds ? leaf.panel.seconds : run->seconds;
            }
            VizPanel p = leaf.panel;
            if (p.kind == PanelButton && (!p.source.name || !run->keys || (unsigned)p.key >= KEYBOARD_KEY_COUNT))
            {
                return error_type(csErrorInvalidArgument);
            }
            if (p.kind == PanelSlider && (!p.source.name || !p.slider.target || !(p.slider.position >= 0 && p.slider.position <= 1)))
            {
                return error_type(csErrorInvalidArgument);
            }
            view->items[i].panel = p;
            view->items[i].box = leaf.box;
        }
    }
    else
    {
        if (labels)
        {
            for (LabelTrack *t = trace_buffer_list; t; t = t->next)
            {
                if (t->source && t->instances)
                {
                    view->items[--labels].panel = plot(t->source);
                }
            }
        }
        else
        {
            view->items[0].panel = scope(viz_mix());
            view->items[1].panel = spectrogram(viz_mix());
        }
        for (int i = 0; i < view->count; i++)
        {
            view->items[i].box = (PanelBox){0, (double)i / view->count, 1, (double)(i + 1) / view->count};
        }
    }
    page->end = view->count;
    return panel_prepare(view->items, view->count, &view->bands);
}

static csError viz_init(void *context)
{
    Viz *run = context;
    VizRender *view = &run->display;
    if (atomic_load(&monitor_global.active))
    {
        return error_type_message(csErrorDisplay, "Monitor already in use");
    }
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0)
    {
        return error_type_message(csErrorDisplay, "%s", SDL_GetError());
    }
    csError error = viz_bind(run);
    if (!error)
    {
        error = viz_render_init(view);
    }
    if (error || !monitor_start())
    {
        viz_destroy(view);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return error ? error : error_type(csErrorDisplay);
    }
    return csErrorNone;
}

#ifdef __APPLE__
// Closing the last Cocoa window leaves the app active with no key window.
// Send [NSApp hide:nil] so the previous app (usually the terminal) gets
// Ctrl+C. Use the runtime already loaded by SDL, keeping the demo plain C.
static void viz_hide_app(void)
{
    id *app = dlsym(RTLD_DEFAULT, "NSApp");
    SEL (*register_selector)(const char *) = dlsym(RTLD_DEFAULT, "sel_registerName");
    void (*send_message)(id, SEL, id) = dlsym(RTLD_DEFAULT, "objc_msgSend");
    if (app && *app && register_selector && send_message)
    {
        send_message(*app, register_selector("hide:"), nil);
    }
}
#endif

static void viz_set_field(const ControlMessage *message)
{
    *(double *)message->target = message->value / 100.;
}

static void viz_drag(VizRender *view, int x)
{
    if (!view->pressed || view->pressed->panel.kind != PanelSlider)
    {
        return;
    }
    VizPanel *p = &view->pressed->panel;
    SDL_Rect box = viz_render_control_rect(view, view->pressed);
    if (!box.w)
    {
        return;
    }
    double position = (x * (double)view->scale - box.x) / (box.w - 1);
    uint8_t percent = (uint8_t)round(100 * math_clamp(position, 0, 1));
    ControlMessage message = {.target = p->slider.target, .apply = viz_set_field, .value = percent};
    if (percent / 100. != p->slider.position && control_queue_send(message, false))
    {
        p->slider.position = percent / 100.;
    }
}

static csRunOrError viz_tick(void *context)
{
    Viz *run = context;
    VizRender *view = &run->display;
    int terminal_key = terminal_poll(&run->terminal, EXIT_KEY);
    if (terminal_key < 0)
    {
        return (csRunOrError){.run = csBreak};
    }
    if (terminal_key > 0)
    {
        keyboard_input_send(run->keys, terminal_key);
    }
    // macOS needs the main event queue serviced even without a window.
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_QUIT || (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE))
        {
#ifdef __APPLE__
            if (view->window && SDL_GetKeyboardFocus() == view->window && !strcmp(SDL_GetCurrentVideoDriver(), "cocoa"))
            {
                viz_hide_app();
            }
#endif
            viz_close(view);
            continue;
        }
        if (view->window && event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
        {
            viz_render_click(view, event.button.x, event.button.y);
            if (view->pressed && view->pressed->panel.kind == PanelButton)
            {
                keyboard_input_send(run->keys, view->pressed->panel.key);
            }
            else
            {
                viz_drag(view, event.button.x);
            }
        }
        if (view->window && event.type == SDL_MOUSEMOTION)
        {
            viz_drag(view, event.motion.x);
        }
        if ((event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT) ||
            (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST))
        {
            view->pressed = NULL;
        }
        if (event.type == SDL_KEYDOWN)
        {
            SDL_Keysym key = event.key.keysym;
            if (key.sym == SDLK_ESCAPE || (key.sym == SDLK_c && (key.mod & KMOD_CTRL)))
            {
                return (csRunOrError){.run = csBreak};
            }
            if (key.sym == SDLK_TAB && view->page_count > 1)
            {
                if (view->window && !event.key.repeat)
                {
                    view->pressed = NULL;
                    int step = key.mod & KMOD_SHIFT ? view->page_count - 1 : 1;
                    view->active = (view->active + step) % view->page_count;
                }
            }
            else
            {
                keyboard_input_send(run->keys, key.sym);
            }
        }
    }

    if (!view->window)
    {
        return (csRunOrError){.run = csContinue};
    }
    MonitorBlock block = monitor_peek();
    for (size_t i = 0; i < block.count; i++)
    {
        size_t index = (block.start + i) % MONITOR_CAPACITY;
        viz_render_push(view, index, monitor_global.frames[index]);
    }
    monitor_release(block);
    viz_render_draw(view);
    return (csRunOrError){.run = csContinue};
}

// Consume compound literals immediately. A named page starts at its first leaf.
static size_t viz_layout(size_t count, const VizPanel *panels, PanelLeaf *out)
{
    PanelBox box = {0, 0, 1, 1};
    if (!panels[0].title)
    {
        return panel_layout(viz_group(false, count, panels), box, out);
    }
    size_t n = 0;
    for (size_t i = 0; i < count; i++)
    {
        VizPanel page = panels[i];
        if (!page.title || !*page.title || !page.count || !isfinite(page.seconds) || page.seconds < 0)
        {
            return 0;
        }
        VizPanel group = viz_group(false, page.count, page.children);
        size_t leaves = panel_layout(group, box, out ? out + n : NULL);
        if (!leaves || leaves > INT_MAX - n)
        {
            return 0;
        }
        if (out)
        {
            out[n].panel.title = page.title;
            out[n].panel.seconds = page.seconds;
        }
        n += leaves;
    }
    return n;
}

/** viz() plots each live label, or the stereo mix if there are no labels.
 * Select a label by name or by the Func returned by label(). Repeated uses
 * follow sampler construction order. instance(bass, 1) selects the second.
 *
 * Stack panels vertically or group with row() and column(). plot_(x, lo, hi)
 * sets a fixed range. attack(x) holds the latest 40 ms attack, scaled to
 * its peak. scope(x) triggers on a rising zero crossing. spectrum_(x, hz)
 * and spectrogram_(x, hz) set the upper frequency of the 4096-sample FFT.
 * gauge(x) reads the latest value. gauge_(x, lo, hi) also shows its range.
 * viz_mix() selects the stereo output. Its scope overlays both channels.
 * Plot and spectrum panels keep peaks from either channel. The attack
 * panel follows the channel with the larger absolute sample value.
 *
 * Use either panels or named tabs at the top level. tab_time(name, seconds,
 * ...) overrides the viz_time() history length for one tab. Keep names
 * alive through playback. All tabs continue tracking while hidden.
 */
RunLoop viz_create(Keys *keys, double seconds, size_t count, const VizPanel *panels)
{
    size_t leaves = count && panels ? viz_layout(count, panels, NULL) : 0;
    if (leaves > (SIZE_MAX - sizeof(Viz)) / sizeof(PanelLeaf) || leaves > INT_MAX / VIZ_BAND)
    {
        return (RunLoop){.manage_context = true};
    }
    Viz *run = calloc_(1, sizeof(Viz) + leaves * sizeof(PanelLeaf));
    if (run)
    {
        run->keys = keys;
        run->seconds = seconds;
        run->requested = leaves;
        if (!count)
        {
            run->display.page_count = 1;
        }
        else if (leaves)
        {
            run->display.page_count = panels[0].title ? (int)count : 1;
            viz_layout(count, panels, run->panels);
        }
    }
    return (RunLoop){.init = viz_init, .tick = viz_tick, .free = viz_free, .context = run, .manage_context = true};
}

#define viz_time(__seconds, ...) viz_create(NULL, __seconds, ARGS_TYPE(VizPanel, __VA_ARGS__))
#define viz(...) viz_time(4, __VA_ARGS__)

/** Read both terminal and window keystrokes into the same Keys. */
#define viz_keys(__keys, ...) viz_create(__keys, 4, ARGS_TYPE(VizPanel, __VA_ARGS__))

#endif // CSYNTH_VIZ_H
