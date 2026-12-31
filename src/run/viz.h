#ifndef CSYNTH_VIZ_H
#define CSYNTH_VIZ_H

#ifdef __APPLE__
#include <dlfcn.h>
#include <objc/objc.h>
#endif

#include "../event/keyboard_input.h"
#include "../ui/terminal.h"
#include "../ui/viz_render.h"
#include "./run.h"

// Names belong to the view. A single trace can feed several panels.
// plot_ and gauge_ set the vertical range. attack holds the first 40 ms
// of the latest hit. scope triggers on a rising zero crossing. spectrum_
// and spectrogram_ set the upper frequency of the 4096-sample FFT.
#define plot_(t, title, lo, hi) ((VizPanel){.trace = (t), .name = (title), .kind = PanelPlot, .min = (lo), .max = (hi)})
#define plot(t, title) plot_(t, title, -1, 1)
#define gauge_(t, title, lo, hi) ((VizPanel){.trace = (t), .name = (title), .kind = PanelGauge, .min = (lo), .max = (hi)})
#define gauge(t, title) gauge_(t, title, 0, 0)
#define attack(t, title) ((VizPanel){.trace = (t), .name = (title), .kind = PanelAttack, .min = -1, .max = 1})
#define scope(t, title) ((VizPanel){.trace = (t), .name = (title), .kind = PanelScope, .min = -1, .max = 1})
#define spectrum_(t, title, hz) ((VizPanel){.trace = (t), .name = (title), .kind = PanelSpectrum, .max = (hz)})
#define spectrum(t, title) spectrum_(t, title, 0)
#define spectrogram_(t, title, hz) ((VizPanel){.trace = (t), .name = (title), .kind = PanelSpectrogram, .max = (hz)})
#define spectrogram(t, title) spectrogram_(t, title, 0)

/** Read the initial position before playback. During playback this slider
 * writes 0..1 to the caller's field on the audio thread. */
static inline VizPanel slider(const char *name, double *value)
{
    return (VizPanel){.kind = PanelSlider, .name = name, .control = {value, value ? *value : 0}};
}

/** Drag up or right to increase the value from its current position. */
static inline VizPanel dial(const char *name, double *value)
{
    return (VizPanel){.kind = PanelDial, .name = name, .control = {value, value ? *value : 0}};
}

/** Drag vertically for -1..1. Start at zero and spring back on release. */
static inline VizPanel bend_wheel(double *value)
{
    return (VizPanel){.kind = PanelBend, .name = "bend", .control = {value, value && *value == 0 ? .5 : NAN}};
}

/** One ASCII key per semitone starting on C. Keep the map alive with the Keys passed to viz_keys. */
static inline VizPanel keybed(const char *map) { return (VizPanel){.kind = PanelPiano, .keymap = map}; }

/** Send a press to the Keys passed to viz_keys. */
static inline VizPanel button(const char *name, int key)
{
    return (VizPanel){.kind = PanelButton, .name = name, .key = key};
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
    int mouse_key;
    SDL_Point origin;
    double initial;
    double seconds;
    size_t requested;
    PanelLeaf panels[];
} Viz;

static void viz_destroy(VizRender *view)
{
    panel_free(view->items, view->count, view->signals);
    viz_render_free(view);
}

static void viz_release(Viz *run);

static void viz_close(Viz *run)
{
    VizRender *view = &run->display;
    if (view->window)
    {
        viz_release(run);
        viz_destroy(view);
    }
}

static void viz_free(void *context)
{
    Viz *run = context;
    viz_close(run);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    terminal_close(&run->terminal);
}

static csError viz_bind(Viz *run)
{
    VizRender *view = &run->display;
    if (!isfinite(run->seconds) || run->seconds <= 0 || !view->page_count)
    {
        return error_type(csErrorInvalidArgument);
    }
    view->count = (int)run->requested;
    view->pages = calloc_(view->page_count, sizeof(VizPage));
    view->items = calloc_(view->count, sizeof(PanelView));
    if (!view->items || !view->pages)
    {
        return csErrorMemoryAlloc;
    }
    VizPage *page = view->pages;
    page->seconds = run->seconds;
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
        if (p.kind == PanelButton && (!p.name || !run->keys || (unsigned)p.key >= KEYBOARD_KEY_COUNT))
        {
            return error_type(csErrorInvalidArgument);
        }
        if (p.kind == PanelPiano)
        {
            if (!run->keys || !p.keymap || !*p.keymap)
            {
                return error_type(csErrorInvalidArgument);
            }
            for (int j = 0; p.keymap[j]; j++)
            {
                if (j >= KEYBOARD_KEY_COUNT || (unsigned char)p.keymap[j] >= KEYBOARD_KEY_COUNT)
                {
                    return error_type(csErrorInvalidArgument);
                }
            }
        }
        if (panel_is_continuous(p.kind) && (!p.name || !p.control.target || !(p.control.position >= 0 && p.control.position <= 1)))
        {
            return error_type(csErrorInvalidArgument);
        }
        view->items[i].panel = p;
        view->items[i].box = leaf.box;
        view->items[i].seconds = page->seconds;
    }
    page->end = view->count;
    return panel_prepare(view->items, view->count, &view->signals, &view->bands);
}

static csError viz_init(void *context)
{
    Viz *run = context;
    VizRender *view = &run->display;
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0)
    {
        return error_type_message(csErrorDisplay, "%s", SDL_GetError());
    }
    csError error = viz_bind(run);
    if (!error)
    {
        error = viz_render_init(view);
    }
    if (error)
    {
        viz_destroy(view);
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
        return error;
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
    *(double *)message->target = message->type == PanelBend ? (message->value - 50) / 50. : message->value / 100.;
}

static void viz_center(const ControlMessage *message)
{
    *(double *)message->target = 0;
}

// Only the first press and last release reach the audio thread if the
// computer keyboard and mouse are holding the same note.
enum
{
    VizTyping = 1,
    VizPointer = 2
};

static void viz_key(Viz *run, int key, int source, bool down)
{
    VizRender *view = &run->display;
    if (!run->keys || (unsigned)key >= KEYBOARD_KEY_COUNT)
    {
        return;
    }
    unsigned char old = view->down[key];
    unsigned char next = down ? old | source : old & ~source;
    if ((old != 0) == (next != 0) || keyboard_input_hold(run->keys, key, next != 0))
    {
        view->down[key] = next;
    }
    else if (!down)
    {
        // Reserve one emergency release for the whole keyboard on overflow.
        keyboard_input_release(run->keys);
        memset(view->down, 0, sizeof(view->down));
    }
}

static void viz_pointer(Viz *run, int key)
{
    if (key != run->mouse_key)
    {
        if (run->mouse_key)
        {
            viz_key(run, run->mouse_key, VizPointer, false);
        }
        run->mouse_key = key;
        if (key)
        {
            viz_key(run, key, VizPointer, true);
        }
    }
}

static void viz_release_pointer(Viz *run)
{
    PanelView *row = run->display.pressed;
    if (row && row->panel.kind == PanelBend)
    {
        control_queue_send((ControlMessage){.target = row->panel.control.target, .apply = viz_center}, true);
        row->panel.control.position = .5;
    }
    viz_pointer(run, 0);
    run->display.pressed = NULL;
}

static void viz_release(Viz *run)
{
    viz_release_pointer(run);
    if (run->keys)
    {
        keyboard_input_release(run->keys);
        memset(run->display.down, 0, sizeof(run->display.down));
    }
}

static void viz_drag(Viz *run, int x, int y)
{
    VizRender *view = &run->display;
    if (!view->pressed)
    {
        return;
    }
    VizPanel *p = &view->pressed->panel;
    SDL_Rect box = viz_render_control_rect(view, view->pressed);
    if (p->kind == PanelPiano)
    {
        viz_pointer(run, viz_render_piano_hit(box, p->keymap, x * view->scale, y * view->scale));
        return;
    }
    if (!panel_is_continuous(p->kind) || !box.w)
    {
        return;
    }
    double position;
    if (p->kind == PanelSlider)
    {
        position = (x * (double)view->scale - box.x) / (box.w - 1);
    }
    else
    {
        int dx = p->kind == PanelDial ? x - run->origin.x : 0;
        position = run->initial + (dx + run->origin.y - y) / 150.;
    }
    uint8_t percent = (uint8_t)round(100 * math_clamp(position, 0, 1));
    ControlMessage message = {.target = p->control.target, .apply = viz_set_field, .type = p->kind, .value = percent};
    if (percent / 100. != p->control.position && control_queue_send(message, false))
    {
        p->control.position = percent / 100.;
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
            viz_close(run);
            continue;
        }
        if (view->window && event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
        {
            viz_release_pointer(run);
            viz_render_click(view, event.button.x, event.button.y);
            if (view->pressed && view->pressed->panel.kind == PanelButton)
            {
                keyboard_input_send(run->keys, view->pressed->panel.key);
            }
            else if (view->pressed && (view->pressed->panel.kind == PanelDial || view->pressed->panel.kind == PanelBend))
            {
                run->origin = (SDL_Point){event.button.x, event.button.y};
                run->initial = view->pressed->panel.control.position;
            }
            else
            {
                viz_drag(run, event.button.x, event.button.y);
            }
        }
        if (view->window && event.type == SDL_MOUSEMOTION)
        {
            viz_drag(run, event.motion.x, event.motion.y);
        }
        if (view->window && event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT)
        {
            viz_release_pointer(run);
        }
        if (view->window && event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
        {
            viz_release(run);
        }
        if (view->window && event.type == SDL_KEYUP)
        {
            viz_key(run, event.key.keysym.sym, VizTyping, false);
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
                    viz_release_pointer(run);
                    int step = key.mod & KMOD_SHIFT ? view->page_count - 1 : 1;
                    view->active = (view->active + step) % view->page_count;
                }
            }
            else if (view->window && !event.key.repeat)
            {
                viz_key(run, key.sym, VizTyping, true);
            }
        }
    }

    if (!view->window)
    {
        return (csRunOrError){.run = csContinue};
    }
    viz_render_read(view);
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

/** Give each plot a trace and a display name. The display ends at the
 * most recent timestamp across all plots, even on other tabs.
 * Scope and FFT panels expect uniformly sampled values. Use one trace
 * per channel and keep traces and names alive through the run loop. */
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
        if (leaves)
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
