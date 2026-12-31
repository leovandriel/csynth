#ifndef CSYNTH_VIZ_RENDER_H
#define CSYNTH_VIZ_RENDER_H

#include <SDL2/SDL.h>

#include "../event/keyboard_state.h"
#include "./panel.h"

#define VIZ_WIDTH PANEL_COLUMNS
#define VIZ_HEIGHT 384
#define VIZ_BAND 128
#define VIZ_TAB_HEIGHT 38

// Each layout has its own sweep. All pages follow the newest timestamp.
typedef struct
{
    const char *title;
    SDL_Rect tab;
    int first, end;
    double seconds;
} VizPage;

struct VizRender
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    int width, height, scale;
    int page_count, active;
    VizPage *pages;
    int count, bands;
    PanelView *items, *pressed;
    unsigned char down[KEYBOARD_KEY_COUNT];
    PanelSignal *signals;
    SDL_Texture *traces;
    double now;
};

static void viz_render_ink(SDL_Renderer *renderer, uint32_t color, Uint8 alpha)
{
    SDL_SetRenderDrawColor(renderer, (Uint8)(color >> 16), (Uint8)(color >> 8), (Uint8)color, alpha);
}

// One hex digit per row, from the top of a 4 x 6 cell. Lowercase has a five-row x-height.
static inline uint32_t viz_render_glyph(unsigned char c)
{
    // clang-format off
    static const uint32_t glyphs[128] = {
        [' '] = 0x000000, ['!'] = 0x444404, ['"'] = 0xaa0000, ['#'] = 0x5f5fa0, ['$'] = 0x47c3e4,
        ['%'] = 0x912489, ['&'] = 0x6a4a97, ['\''] = 0x440000, ['('] = 0x244442, [')'] = 0x422224,
        ['*'] = 0x04e4a0, ['+'] = 0x004e40, [','] = 0x000048, ['-'] = 0x000f00, ['.'] = 0x000004,
        ['/'] = 0x112488, ['0'] = 0x69bd96, ['1'] = 0x4c444e, ['2'] = 0x69168f, ['3'] = 0xe1611e,
        ['4'] = 0x99f111, ['5'] = 0xf8e11e, ['6'] = 0x68e996, ['7'] = 0xf12244, ['8'] = 0x696996,
        ['9'] = 0x699716, [':'] = 0x004040, [';'] = 0x004048, ['<'] = 0x024842, ['='] = 0x00f0f0,
        ['>'] = 0x042124, ['?'] = 0x691204, ['@'] = 0x69bb87, ['A'] = 0x699f99, ['B'] = 0xe9e99e,
        ['C'] = 0x788887, ['D'] = 0xe9999e, ['E'] = 0xf8e88f, ['F'] = 0xf8e888, ['G'] = 0x78b997,
        ['H'] = 0x99f999, ['I'] = 0xe4444e, ['J'] = 0x111196, ['K'] = 0x9acaa9, ['L'] = 0x88888f,
        ['M'] = 0x9ff999, ['N'] = 0x9ddb99, ['O'] = 0x699996, ['P'] = 0xe99e88, ['Q'] = 0x6999b7,
        ['R'] = 0xe99ea9, ['S'] = 0x78611e, ['T'] = 0xe44444, ['U'] = 0x999996, ['V'] = 0x999964,
        ['W'] = 0x999ff9, ['X'] = 0x996699, ['Y'] = 0x996444, ['Z'] = 0xf1248f, ['['] = 0x644446,
        ['\\'] = 0x884211, [']'] = 0x622226, ['^'] = 0x4a0000, ['_'] = 0x00000f, ['`'] = 0x840000,
        ['a'] = 0x061797, ['b'] = 0x8e999e, ['c'] = 0x078887, ['d'] = 0x179997, ['e'] = 0x069f87,
        ['f'] = 0x34e444, ['g'] = 0x07971e, ['h'] = 0x8e9999, ['i'] = 0x40c44e, ['j'] = 0x20222c,
        ['k'] = 0x89aca9, ['l'] = 0xc44446, ['m'] = 0x0add99, ['n'] = 0x0e9999, ['o'] = 0x069996,
        ['p'] = 0x0e99e8, ['q'] = 0x079971, ['r'] = 0x0bc888, ['s'] = 0x07861e, ['t'] = 0x4e4443,
        ['u'] = 0x099997, ['v'] = 0x099964, ['w'] = 0x099bb5, ['x'] = 0x099699, ['y'] = 0x09971e,
        ['z'] = 0x0f124f, ['{'] = 0x348443, ['|'] = 0x444444, ['}'] = 0xc2122c, ['~'] = 0x005a00,
    };
    // clang-format on
    return glyphs[c >= ' ' && c <= '~' ? c : '?'];
}

static void viz_render_label(VizRender *view, int x, int y, int right, const char *text)
{
    int size = 2 * view->scale;
    for (; *text && x + 4 * size <= right; text++, x += 5 * size)
    {
        uint32_t bits = viz_render_glyph((unsigned char)*text);
        for (int i = 0; i < 24; i++)
        {
            if (bits & (0x800000u >> i))
            {
                SDL_Rect pixel = {x + (i % 4) * size, y + (i / 4) * size, size, size};
                SDL_RenderFillRect(view->renderer, &pixel);
            }
        }
    }
}

static void viz_render_tabs(VizRender *view, int width)
{
    int scale = view->scale;
    SDL_Rect bar = {0, 0, view->width, VIZ_TAB_HEIGHT * scale};
    viz_render_ink(view->renderer, 0xff0e1223, 255);
    SDL_RenderFillRect(view->renderer, &bar);
    // Store hit targets in window coordinates, then scale for HiDPI drawing.
    int x = 0;
    for (int i = 0; i < view->page_count; i++)
    {
        VizPage *page = &view->pages[i];
        int letters = (int)strnlen(page->title, width / 10);
        int space = (width - x) / (view->page_count - i);
        int w = SDL_min(32 + letters * 10, space);
        page->tab = (SDL_Rect){x, 0, w, VIZ_TAB_HEIGHT};
        SDL_Rect box = {x * scale, 0, w * scale, bar.h};
        x += w;
        if (i == view->active)
        {
            viz_render_ink(view->renderer, 0xff171c31, 255);
            SDL_RenderFillRect(view->renderer, &box);
            viz_render_ink(view->renderer, 0xff5fefdb, 255);
            SDL_Rect mark = {box.x, box.h - 2 * scale, box.w, 2 * scale};
            SDL_RenderFillRect(view->renderer, &mark);
        }
        else
        {
            viz_render_ink(view->renderer, 0xff9ba6bf, 255);
        }
        int pad = (w - SDL_min(letters, w / 10) * 10) / 2;
        viz_render_label(view, box.x + pad * scale, 13 * scale, x * scale, page->title);
    }
    if (x + 80 <= width)
    {
        viz_render_ink(view->renderer, 0xff97a2bd, 255);
        viz_render_label(view, view->width - 65 * scale, 13 * scale, view->width, "[Tab]");
    }
}

static void viz_render_scroll(SDL_Renderer *renderer, SDL_Texture *texture, int column, int y, int height, SDL_Rect box)
{
    // Map both pieces of the circular texture to the same integer seam.
    int tail = VIZ_WIDTH - column;
    int head_width = column * box.w / VIZ_WIDTH;
    if (tail)
    {
        SDL_Rect src = {column, y, tail, height};
        SDL_Rect dst = {box.x, box.y, box.w - head_width, box.h};
        SDL_RenderCopy(renderer, texture, &src, &dst);
    }
    if (head_width)
    {
        SDL_Rect src = {0, y, column, height};
        SDL_Rect dst = {box.x + box.w - head_width, box.y, head_width, box.h};
        SDL_RenderCopy(renderer, texture, &src, &dst);
    }
}

// Advance by timestamp, clearing at most one screen after a long rest.
// A late point can still fill a gap in the visible part of the history.
static void viz_render_point(VizRender *view, PanelView *row, TracePoint p)
{
    double position = p.time * VIZ_WIDTH / row->seconds;
    if (!(position >= 0 && position < 0x1p64))
    {
        return;
    }
    uint64_t column = (uint64_t)position;
    if (column > row->column)
    {
        uint64_t span = SDL_min(column - row->column, VIZ_WIDTH);
        for (uint64_t i = 0; i < span; i++)
        {
            int x = (int)((column - i) % VIZ_WIDTH);
            if (row->history)
            {
                row->history[x].present = false;
            }
            else
            {
                static const uint32_t blank[VIZ_BAND] = {0};
                SDL_Rect strip = {x, row->band * VIZ_BAND, 1, VIZ_BAND};
                SDL_UpdateTexture(view->traces, &strip, blank, sizeof(*blank));
            }
        }
        row->column = column;
    }
    if (!isfinite(p.value) || row->column - column >= VIZ_WIDTH)
    {
        return;
    }
    int x = (int)(column % VIZ_WIDTH);
    if (row->history)
    {
        panel_include(&row->history[x], p.value, p.value);
    }
    else if (row->painted != column + 1 && row->signal->tick)
    {
        uint32_t pixels[VIZ_BAND];
        size_t bins = panel_spectrum(row);
        panel_bins(pixels, VIZ_BAND, row->signal->window->bins, bins);
        SDL_Rect strip = {x, row->band * VIZ_BAND, 1, VIZ_BAND};
        SDL_UpdateTexture(view->traces, &strip, pixels, sizeof(*pixels));
        row->painted = column + 1;
    }
}

static void viz_render_read(VizRender *view)
{
    for (PanelSignal *signal = view->signals; signal; signal = signal->next)
    {
        TracePoint p;
        for (size_t n = 0; n < TRACE_CAPACITY && trace_read(signal->trace, &p); n++)
        {
            if (!isfinite(p.time) || p.time < 0)
            {
                continue;
            }
            view->now = fmax(view->now, p.time);
            panel_sample(signal, p);
            for (PanelView *row = signal->plots; row; row = row->next)
            {
                viz_render_point(view, row, p);
            }
        }
    }
    // Keep resting parts aligned, even when their tabs are hidden.
    for (int i = 0; i < view->count; i++)
    {
        PanelView *row = &view->items[i];
        if (row->history || row->panel.kind == PanelSpectrogram)
        {
            viz_render_point(view, row, (TracePoint){view->now, NAN});
        }
    }
}

static SDL_Rect viz_render_rect(PanelBox box, int width, int height)
{
    int x = (int)round(box.left * width);
    int y = (int)round(box.top * height);
    return (SDL_Rect){x, y, (int)round(box.right * width) - x, (int)round(box.bottom * height) - y};
}

static SDL_Rect viz_render_panel_rect(VizRender *view, const PanelView *row)
{
    int top = view->page_count > 1 ? VIZ_TAB_HEIGHT * view->scale : 0;
    SDL_Rect box = viz_render_rect(row->box, view->width, view->height - top - 24 * view->scale);
    box.y += top;
    return box;
}

static int viz_render_dial_radius(SDL_Rect box, int scale)
{
    return SDL_min(box.w / 2 - 2 * scale, (box.h - 24 * scale) / 2);
}

// Use the same bounds for drawing and hit testing, including on Retina.
static SDL_Rect viz_render_control_rect(VizRender *view, PanelView *row)
{
    SDL_Rect box = viz_render_panel_rect(view, row);
    int scale = view->scale;
    PanelKind kind = row->panel.kind;
    int h = box.h - 6 * scale;
    if (kind == PanelButton || kind == PanelSlider)
    {
        h = SDL_min(h, 46 * scale);
    }
    if (kind == PanelPiano)
    {
        h = box.h - 16 * scale;
    }
    if (box.w < 36 * scale || h < 16 * scale)
    {
        return (SDL_Rect){0};
    }
    bool rotary = kind == PanelDial || kind == PanelBend;
    int pad = (rotary ? 4 : 10) * scale;
    SDL_Rect control = {box.x + pad, box.y + (box.h - h) / 2, box.w - 2 * pad, h};
    if (rotary && viz_render_dial_radius(control, scale) < 18 * scale)
    {
        return (SDL_Rect){0};
    }
    return control;
}

static inline void viz_render_click(VizRender *view, int x, int y)
{
    view->pressed = NULL;
    SDL_Point point = {x, y};
    for (int i = 0; i < view->page_count; i++)
    {
        if (SDL_PointInRect(&point, &view->pages[i].tab))
        {
            view->active = i;
            return;
        }
    }
    if (!view->scale)
    {
        return;
    }
    point.x *= view->scale;
    point.y *= view->scale;
    VizPage *page = &view->pages[view->active];
    for (int i = page->first; i < page->end; i++)
    {
        PanelView *row = &view->items[i];
        if (panel_is_control(row->panel.kind))
        {
            SDL_Rect box = viz_render_control_rect(view, row);
            if (row->panel.kind == PanelSlider)
            {
                box.x -= 4 * view->scale;
                box.w += 8 * view->scale;
            }
            if (SDL_PointInRect(&point, &box))
            {
                view->pressed = row;
                return;
            }
        }
    }
}

// Even positions are white keys. Odd positions sit over their seams.
static int viz_render_piano_position(int note)
{
    static const int octave[] = {0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12};
    return 14 * (note / 12) + octave[note % 12];
}

static SDL_Rect viz_render_piano_rect(SDL_Rect box, int span, int pos)
{
    if (pos % 2)
    {
        int w = box.w * 6 / (5 * span);
        return (SDL_Rect){box.x + (pos + 1) * box.w / span - w / 2, box.y, w, box.h * 3 / 5};
    }
    int left = pos * box.w / span;
    return (SDL_Rect){box.x + left, box.y, (pos + 2) * box.w / span - left, box.h};
}

static inline int viz_render_piano_hit(SDL_Rect box, const char *map, int x, int y)
{
    SDL_Point point = {x, y};
    int span = viz_render_piano_position((int)strlen(map) - 1) + 2;
    for (int black = 1; black >= 0; black--)
    {
        for (int i = 0; map[i]; i++)
        {
            int pos = viz_render_piano_position(i);
            SDL_Rect key = viz_render_piano_rect(box, span, pos);
            if (pos % 2 == black && SDL_PointInRect(&point, &key))
            {
                return map[i];
            }
        }
    }
    return 0;
}

static void viz_render_piano(VizRender *view, SDL_Rect box, const char *map)
{
    int span = viz_render_piano_position((int)strlen(map) - 1) + 2;
    int scale = view->scale;
    for (int black = 0; black <= 1; black++)
    {
        for (int i = 0; map[i]; i++)
        {
            int pos = viz_render_piano_position(i);
            if (pos % 2 != black)
            {
                continue;
            }
            bool held = view->down[(int)map[i]];
            SDL_Rect key = viz_render_piano_rect(box, span, pos);
            key.w = SDL_max(1, key.w - scale);
            uint32_t edge = black ? 0xff070a18 : 0xff828fae;
            uint32_t face = black ? 0xff19213b : 0xffe4e9ff;
            viz_render_ink(view->renderer, held ? 0xff279989 : edge, 255);
            SDL_RenderFillRect(view->renderer, &key);
            key.h -= (held ? 2 : 5) * scale;
            viz_render_ink(view->renderer, held ? 0xff5fefdb : face, 255);
            SDL_RenderFillRect(view->renderer, &key);
            if (key.w >= 14 * scale && box.h >= 70 * scale)
            {
                char label[] = {map[i], 0};
                viz_render_ink(view->renderer, black && !held ? 0xffc2c9ee : 0xff29324e, 255);
                viz_render_label(view, key.x + key.w / 2 - 4 * scale, key.y + key.h - 20 * scale, key.x + key.w, label);
            }
        }
    }
}

static void viz_render_dial(VizRender *view, PanelView *row, SDL_Rect box)
{
    int scale = view->scale;
    int x = box.x + box.w / 2;
    int radius = viz_render_dial_radius(box, scale);
    int y = box.y + (box.h - 18 * scale) / 2;
    bool bend = row->panel.kind == PanelBend;
    double value = row->panel.control.position;
    uint32_t accent = bend ? 0xffffa24a : 0xff5fefdb;
    int face = radius - 11 * scale;
    viz_render_ink(view->renderer, row == view->pressed ? 0xff242e49 : 0xff141c33, 255);
    for (int h = -face; h <= face; h++)
    {
        int w = (int)sqrt(face * face - h * h);
        SDL_RenderDrawLine(view->renderer, x - w, y + h, x + w, y + h);
    }
    for (int i = 0; i <= 60; i++)
    {
        double t = i / 60.;
        double a = PI * (.75 + 1.5 * t);
        double dx = cos(a), dy = sin(a);
        int inner = radius - (i % 5 ? 5 : 9) * scale;
        bool lit = bend ? (t - .5) * (t - value) <= 0 : t <= value;
        viz_render_ink(view->renderer, lit ? accent : 0xff46526f, 255);
        for (int j = 0; j < scale; j++)
        {
            SDL_RenderDrawLine(view->renderer, x + (int)round(inner * dx - j * dy), y + (int)round(inner * dy + j * dx),
                               x + (int)round(radius * dx - j * dy), y + (int)round(radius * dy + j * dx));
        }
    }
    double a = PI * (.75 + 1.5 * value);
    int dot = 3 * scale;
    SDL_Rect mark = {x + (int)round((radius - 13 * scale) * cos(a)) - dot, y + (int)round((radius - 13 * scale) * sin(a)) - dot, 2 * dot, 2 * dot};
    viz_render_ink(view->renderer, accent, 255);
    SDL_RenderFillRect(view->renderer, &mark);
    const char *name = row->panel.name;
    int left = SDL_max(box.x, x - (int)strlen(name) * 5 * scale);
    viz_render_ink(view->renderer, 0xffe4e9ff, 255);
    viz_render_label(view, left, y + radius, box.x + box.w, name);
    if (radius >= 32 * scale)
    {
        char text[12];
        int amount = (int)round(bend ? 200 * value - 100 : 100 * value);
        snprintf(text, sizeof(text), bend && amount > 0 ? "+%d" : "%d", amount);
        viz_render_ink(view->renderer, accent, 255);
        viz_render_label(view, x - (int)strlen(text) * 5 * scale, y - 6 * scale, box.x + box.w, text);
    }
}

static void viz_render_control(VizRender *view, PanelView *row)
{
    SDL_Rect box = viz_render_control_rect(view, row);
    int scale = view->scale;
    if (!box.w)
    {
        return;
    }
    if (row->panel.kind == PanelPiano)
    {
        viz_render_piano(view, box, row->panel.keymap);
        return;
    }
    if (row->panel.kind == PanelDial || row->panel.kind == PanelBend)
    {
        viz_render_dial(view, row, box);
        return;
    }
    bool pressed = row == view->pressed;
    const char *name = row->panel.name;
    int right = box.x + box.w;
    int y = box.y + box.h / 2;
    if (row->panel.kind == PanelButton)
    {
        viz_render_ink(view->renderer, pressed ? 0xff5fefdb : 0xff1b243e, 255);
        SDL_RenderFillRect(view->renderer, &box);
        viz_render_ink(view->renderer, pressed ? 0xff070a18 : 0xffe4e9ff, 255);
        int pad = SDL_max(0, (box.w - (int)strlen(name) * 10 * scale) / 2);
        viz_render_label(view, box.x + pad, y - 6 * scale, right, name);
        return;
    }
    double position = row->panel.control.position;
    if (box.h >= 28 * scale)
    {
        char text[12];
        snprintf(text, sizeof(text), "%3d%%", (int)round(position * 100));
        viz_render_ink(view->renderer, 0xffe4e9ff, 255);
        viz_render_label(view, box.x, box.y, right - 44 * scale, name);
        if (box.w >= 40 * scale)
        {
            viz_render_label(view, right - 40 * scale, box.y, right, text);
        }
        y += 8 * scale;
    }
    SDL_Rect track = {box.x, y - 2 * scale, box.w, 4 * scale};
    viz_render_ink(view->renderer, 0xff343e59, 255);
    SDL_RenderFillRect(view->renderer, &track);
    track.w = (int)round(position * (box.w - 1));
    viz_render_ink(view->renderer, pressed ? 0xffe4e9ff : 0xff5fefdb, 255);
    SDL_RenderFillRect(view->renderer, &track);
    SDL_Rect thumb = {box.x + track.w - 4 * scale, y - 7 * scale, 8 * scale, 14 * scale};
    SDL_RenderFillRect(view->renderer, &thumb);
}

static void viz_render_plot(SDL_Renderer *renderer, const PanelView *row, int next, SDL_Rect box)
{
    VizPanel p = row->panel;
    const PanelRange *history = p.kind == PanelAttack ? row->signal->attack : row->history;
    if (p.kind == PanelAttack && row->signal->peak)
    {
        p.max = row->signal->peak * 1.05;
        p.min = -p.max;
    }
    if (p.min <= 0 && p.max >= 0)
    {
        int y = box.y + panel_y(p, 0, box.h);
        SDL_SetRenderDrawColor(renderer, 48, 53, 80, 255);
        SDL_RenderDrawLine(renderer, box.x, y, box.x + box.w - 1, y);
    }
    SDL_Rect bars[VIZ_WIDTH];
    int count = 0;
    int n = SDL_min(box.w, VIZ_WIDTH);
    for (int i = 0; i < n; i++)
    {
        PanelRange range = panel_range(history, VIZ_WIDTH, next, i * VIZ_WIDTH / n, (i + 1) * VIZ_WIDTH / n);
        if (range.present)
        {
            int x = i * box.w / n;
            int top = panel_y(p, range.high, box.h);
            int bottom = panel_y(p, range.low, box.h);
            // Connect adjacent ranges on a fast sweep, preserving actual rests.
            if (p.kind == PanelAttack && count && bars[count - 1].x + bars[count - 1].w == box.x + x)
            {
                SDL_Rect prev = bars[count - 1];
                top = SDL_min(top, prev.y + prev.h - box.y);
                bottom = SDL_max(bottom, prev.y - 1 - box.y);
            }
            bars[count++] = (SDL_Rect){box.x + x, box.y + top, (i + 1) * box.w / n - x, bottom - top + 1};
        }
    }
    viz_render_ink(renderer, row->signal->color, 255);
    SDL_RenderFillRects(renderer, bars, count);
}

// Draw one point of line weight, including on a Retina display.
static void viz_render_line(VizRender *view, uint32_t color, SDL_Point *points, int count)
{
    viz_render_ink(view->renderer, color, 255);
    SDL_RenderDrawLines(view->renderer, points, count);
    for (int i = 1; i < view->scale; i++)
    {
        for (int j = 0; j < count; j++)
        {
            points[j].y++;
        }
        SDL_RenderDrawLines(view->renderer, points, count);
    }
}

static void viz_render_wave(VizRender *view, const PanelView *row, SDL_Rect box)
{
    SDL_Renderer *r = view->renderer;
    const PanelWindow *w = row->signal->window;
    size_t start = panel_trigger(w);
    SDL_Point points[PANEL_WINDOW / 2];
    int n = PANEL_WINDOW / 2;
    SDL_SetRenderDrawColor(r, 48, 53, 80, 255);
    int middle = box.y + panel_y(row->panel, 0, box.h);
    SDL_RenderDrawLine(r, box.x, middle, box.x + box.w - 1, middle);
    for (int i = 0; i < n; i++)
    {
        double value = w->samples[(start + i) % PANEL_WINDOW];
        points[i] = (SDL_Point){box.x + i * (box.w - 1) / (n - 1), box.y + panel_y(row->panel, value, box.h)};
    }
    viz_render_line(view, row->signal->color, points, n);
}

// Linear frequency spacing makes harmonic intervals easy to compare.
// Group peaks when several bins map to one column.
static void viz_render_spectrum(VizRender *view, PanelView *row, SDL_Rect box)
{
    SDL_Renderer *r = view->renderer;
    size_t bins = panel_spectrum(row);
    if (box.w < 1 || bins == 0)
    {
        return;
    }
    size_t n = SDL_min((size_t)box.w, bins);
    SDL_Point points[PANEL_WINDOW / 2 + 1];
    int bottom = box.y + box.h - 1;
    for (size_t i = 0; i < n; i++)
    {
        double peak = 0;
        for (size_t j = i * bins / n; j < (i + 1) * bins / n; j++)
        {
            peak = fmax(peak, (j ? 4 : 2) * row->signal->window->bins[j]);
        }
        double level = math_clamp(1 + fourier_value_to_db(peak) / DB_RANGE, 0, 1);
        int height = (int)round(level * (box.h - 1));
        int x = (int)(i * (size_t)box.w / n);
        points[i] = (SDL_Point){box.x + x, bottom - height};
    }
    points[n] = (SDL_Point){box.x + box.w - 1, points[n - 1].y};
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    viz_render_ink(r, row->signal->color, 48);
    for (size_t i = 0; i < n; i++)
    {
        SDL_Point a = points[i], b = points[i + 1];
        for (int x = a.x; x < b.x; x++)
        {
            int y = a.y + (b.y - a.y) * (x - a.x) / (b.x - a.x);
            SDL_RenderDrawLine(r, x, y, x, bottom);
        }
    }
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    viz_render_line(view, row->signal->color, points, (int)n + 1);
}

static void viz_render_header(VizRender *view, PanelView *row, SDL_Rect box)
{
    VizPanel p = row->panel;
    int scale = view->scale;
    int right = box.x + box.w - 8 * scale;
    int y = box.y + 8 * scale;
    char text[64], name[64];
    snprintf(name, sizeof(name), "%.60s", p.name);
    double tick = row->signal->tick;
    if (p.kind == PanelAttack)
    {
        snprintf(text, sizeof(text), "attack  peak %.2f", row->signal->peak);
    }
    else if (!tick && p.kind != PanelPlot)
    {
        snprintf(text, sizeof(text), "waiting");
    }
    else if (p.kind == PanelScope)
    {
        snprintf(text, sizeof(text), "scope  %.1f ms", PANEL_WINDOW * 500 * tick);
    }
    else if (p.kind == PanelSpectrum || p.kind == PanelSpectrogram)
    {
        double nyquist = .5 / tick;
        double hz = p.max ? fmin(nyquist, p.max) : nyquist;
        snprintf(text, sizeof(text), "%s  0 - %.5g Hz", p.kind == PanelSpectrum ? "spectrum" : "spectrogram", hz);
    }
    else
    {
        snprintf(text, sizeof(text), "%.4g to %.4g", p.min, p.max);
    }
    int info = right - 10 * scale * (int)strlen(text);
    viz_render_ink(view->renderer, row->signal->color, 255);
    viz_render_label(view, box.x + 9 * scale, y, right, name);
    if (info > box.x + scale * (22 + 10 * (int)strlen(name)))
    {
        SDL_SetRenderDrawColor(view->renderer, 151, 162, 189, 255);
        viz_render_label(view, info, y, right, text);
    }
}

// Shade the interval shown in a companion attack panel.
static void viz_render_highlight(VizRender *view, const PanelView *plot, SDL_Rect box)
{
    const VizPage *page = &view->pages[view->active];
    const PanelSignal *hit = plot->signal;
    if (hit->peak)
    {
        double start = page->seconds - (view->now - hit->start);
        int left = (int)round(box.w * math_clamp(start / page->seconds, 0, 1));
        int right = (int)round(box.w * math_clamp((start + PANEL_ATTACK_SECONDS) / page->seconds, 0, 1));
        SDL_Rect mark = {box.x + left, box.y, right - left, box.h};
        SDL_SetRenderDrawBlendMode(view->renderer, SDL_BLENDMODE_BLEND);
        viz_render_ink(view->renderer, hit->color, 55);
        SDL_RenderFillRect(view->renderer, &mark);
        SDL_SetRenderDrawBlendMode(view->renderer, SDL_BLENDMODE_NONE);
    }
}

static void viz_render_gauge(VizRender *view, const PanelView *row, SDL_Rect box)
{
    int scale = view->scale;
    if (box.h < 16 * scale)
    {
        return;
    }
    VizPanel p = row->panel;
    double value = row->signal->latest;
    char text[32] = "--";
    if (isfinite(value))
    {
        snprintf(text, sizeof(text), "%.5g", value);
    }
    int y = box.y + (box.h - 12 * scale) / 2;
    int right = box.x + box.w - 9 * scale;
    int x = right - 10 * scale * (int)strlen(text);
    viz_render_ink(view->renderer, row->signal->color, 255);
    viz_render_label(view, box.x + 9 * scale, y, x - 8 * scale, p.name);
    if (p.max > p.min && isfinite(value))
    {
        double level = math_clamp((value - p.min) / (p.max - p.min), 0, 1);
        SDL_Rect bar = {box.x, box.y + box.h - 3 * scale, (int)(level * box.w), 2 * scale};
        SDL_RenderFillRect(view->renderer, &bar);
    }
    viz_render_ink(view->renderer, 0xffe4e9ff, 255);
    viz_render_label(view, SDL_max(x, box.x), y, right, text);
}

static void viz_render_keys(VizRender *view, const atomic_uchar *notes, SDL_Rect box)
{
    int scale = view->scale;
    if (box.h < 36 * scale)
    {
        return;
    }
    static const char *names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char label[48];
    viz_render_ink(view->renderer, 0xff97a2bd, 255);
    int right = box.x + box.w - 8 * scale;
    viz_render_label(view, box.x + 9 * scale, box.y + 8 * scale, right, "Keys");

    // Snapshot once per frame so the names and key colors agree.
    uint8_t velocity[128];
    int x = box.x + 76 * scale;
    for (int n = 0; n < 128; n++)
    {
        velocity[n] = atomic_load_explicit(&notes[n], memory_order_relaxed);
        if (velocity[n])
        {
            snprintf(label, sizeof(label), "%s%d  %d", names[n % 12], n / 12 - 1, velocity[n]);
            viz_render_ink(view->renderer, 0xff5fefdb, 255);
            viz_render_label(view, x, box.y + 8 * scale, right, label);
            x += (int)(strlen(label) + 3) * 10 * scale;
        }
    }
    int top = box.y + 28 * scale;
    int height = box.h - 32 * scale;
    // MIDI 0 to 127 spans 75 white keys. Center black keys on their shared edges.
    for (int black = 0; black < 2; black++)
    {
        int white = 0;
        for (int n = 0; n < 128; n++)
        {
            bool sharp = names[n % 12][1] == '#';
            int left = box.x + white * box.w / 75;
            white += !sharp;
            if (sharp != black)
            {
                continue;
            }
            int w = sharp ? SDL_max(1, box.w / 115) : SDL_max(1, box.x + white * box.w / 75 - left - 1);
            SDL_Rect key = {left - (sharp ? w / 2 : 0), top, w, sharp ? height * 3 / 5 : height};
            uint32_t color = sharp ? 0xff070a18 : 0xff9caac8;
            if (velocity[n])
            {
                color = sharp ? 0xffffa24a : 0xff5fefdb;
            }
            viz_render_ink(view->renderer, color, 255);
            SDL_RenderFillRect(view->renderer, &key);
        }
    }
}

static void viz_render_traces(VizRender *view)
{
    const VizPage *page = &view->pages[view->active];
    SDL_Renderer *r = view->renderer;
    int scale = view->scale;
    for (int i = page->first; i < page->end; i++)
    {
        PanelView *row = &view->items[i];
        VizPanel p = row->panel;
        SDL_Rect box = viz_render_panel_rect(view, row);
        if (box.w < 4 || box.h < 4 * scale)
        {
            continue;
        }
        int right = box.x + box.w - 8 * scale;
        int bottom = box.y + box.h - 1;
        SDL_SetRenderDrawColor(r, 45, 51, 73, 255);
        SDL_RenderDrawLine(r, box.x, bottom, box.x + box.w - 1, bottom);
        if (box.x)
        {
            SDL_RenderDrawLine(r, box.x, box.y, box.x, bottom);
            box.x += 1;
            box.w -= 1;
        }
        if (panel_is_control(p.kind))
        {
            viz_render_control(view, row);
            continue;
        }
        if (p.kind == PanelKeys)
        {
            viz_render_keys(view, p.notes, box);
            continue;
        }
        if (p.kind == PanelGauge)
        {
            viz_render_gauge(view, row, box);
            continue;
        }
        if (p.kind == PanelPlot && p.draw)
        {
            SDL_RenderSetClipRect(r, &box);
            p.draw(view, row);
            SDL_RenderSetClipRect(r, NULL);
            continue;
        }
        if (box.h >= 48 * scale)
        {
            viz_render_header(view, row, box);
            box.y += 27 * scale;
            box.h -= 27 * scale;
        }
        box.h -= scale + 1;
        int next = (int)((row->column + 1) % VIZ_WIDTH);
        switch (p.kind)
        {
        case PanelPiano:
        case PanelDial:
        case PanelBend:
        case PanelButton:
        case PanelSlider:
        case PanelKeys:
        case PanelGauge:
            break;
        case PanelAttack:
            viz_render_plot(r, row, 0, box);
            break;
        case PanelScope:
            viz_render_wave(view, row, box);
            break;
        case PanelSpectrum:
            viz_render_spectrum(view, row, box);
            break;
        case PanelSpectrogram:
            viz_render_scroll(r, view->traces, next, row->band * VIZ_BAND, VIZ_BAND, box);
            break;
        case PanelPlot:
            viz_render_highlight(view, row, box);
            viz_render_plot(r, row, next, box);
            break;
        }
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 145, 155, 185, 45);
        for (int j = 1; j < 4; j++)
        {
            int x = box.x + box.w * j / 4;
            SDL_RenderDrawLine(r, x, box.y, x, bottom - 1);
        }
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
        if (row->box.bottom == 1 && box.w >= 146 * scale && (p.kind == PanelPlot || p.kind == PanelSpectrogram || p.kind == PanelAttack))
        {
            char start[32] = "0 ms", end[32] = "now";
            if (p.kind == PanelAttack)
            {
                snprintf(end, sizeof(end), "%.0f ms", 1000 * PANEL_ATTACK_SECONDS);
            }
            else
            {
                snprintf(start, sizeof(start), "-%.3g s", page->seconds);
            }
            SDL_SetRenderDrawColor(r, 151, 162, 189, 255);
            int x = right - (int)strlen(end) * 10 * scale;
            viz_render_label(view, box.x + 9 * scale, bottom + 7 * scale, x - 10 * scale, start);
            viz_render_label(view, x, bottom + 7 * scale, right, end);
        }
    }
}

static void viz_render_free(VizRender *view)
{
    SDL_DestroyTexture(view->traces);
    free_(view->pages);
    SDL_DestroyRenderer(view->renderer);
    SDL_DestroyWindow(view->window);
    view->pressed = NULL;
    view->window = NULL;
}

static csError viz_render_init(VizRender *view)
{
    SDL_Rect bounds = {0, 0, VIZ_WIDTH, VIZ_HEIGHT};
    SDL_GetDisplayUsableBounds(0, &bounds);
    view->width = VIZ_WIDTH;
    view->height = VIZ_HEIGHT;
    int top = view->page_count > 1 ? VIZ_TAB_HEIGHT : 0;
    for (int i = 0; i < view->count; i++)
    {
        PanelBox box = view->items[i].box;
        PanelKind kind = view->items[i].panel.kind;
        int width = 380;
        int height = kind == PanelGauge ? 40 : 144;
        if (kind == PanelDial || kind == PanelBend)
        {
            width = 100;
            height = 104;
        }
        if (kind == PanelButton || kind == PanelSlider)
        {
            width = 170;
            height = 56;
        }
        view->width = SDL_max(view->width, (int)fmin(bounds.w, ceil(width / (box.right - box.left))));
        view->height = SDL_max(view->height, (int)fmin(bounds.h - 40, ceil(height / (box.bottom - box.top)) + 24 + top));
    }
    view->window = SDL_CreateWindow("CSynth", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, view->width, view->height, SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    view->renderer = view->window ? SDL_CreateRenderer(view->window, -1, 0) : NULL;
    if (view->bands && view->renderer)
    {
        view->traces = SDL_CreateTexture(view->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, VIZ_WIDTH, view->bands * VIZ_BAND);
    }
    if (!view->renderer || (view->bands && !view->traces))
    {
        return error_type_message(csErrorDisplay, "Unable to display playback: %s", SDL_GetError());
    }
    if (view->traces)
    {
        void *pixels;
        int pitch;
        if (SDL_LockTexture(view->traces, NULL, &pixels, &pitch) < 0)
        {
            return error_type_message(csErrorDisplay, "%s", SDL_GetError());
        }
        memset(pixels, 0, (size_t)pitch * view->bands * VIZ_BAND);
        SDL_UnlockTexture(view->traces);
#if SDL_VERSION_ATLEAST(2, 0, 12)
        SDL_SetTextureScaleMode(view->traces, SDL_ScaleModeLinear);
#endif
    }
    SDL_SetWindowMinimumSize(view->window, 240, 144);
    return csErrorNone;
}

static void viz_render_draw(VizRender *view)
{
    SDL_GetRendererOutputSize(view->renderer, &view->width, &view->height);
    if (view->width < 1 || view->height < 1)
    {
        return;
    }
    int points;
    SDL_GetWindowSize(view->window, &points, NULL);
    view->scale = points > 0 ? SDL_clamp((view->width + points / 2) / points, 1, 3) : 1;
    SDL_SetRenderDrawColor(view->renderer, 7, 10, 24, 255);
    SDL_RenderClear(view->renderer);
    if (view->page_count > 1)
    {
        viz_render_tabs(view, points);
    }
    viz_render_traces(view);
    SDL_RenderPresent(view->renderer);
}

#endif // CSYNTH_VIZ_RENDER_H
