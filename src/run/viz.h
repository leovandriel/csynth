#ifndef CSYNTH_VIZ_H
#define CSYNTH_VIZ_H

#include <SDL2/SDL.h>

#include "../ui/terminal.h"
#include "../util/fourier.h"
#include "./play.h"

#define VIZ_WIDTH 768
#define VIZ_HEIGHT 384
#define VIZ_WINDOW 2048
#define VIZ_HOP (VIZ_WINDOW / 4)

typedef struct
{
    SDL_Window *window;
    SDL_Renderer *renderer;
    SDL_Texture *history;
    double samples[2][VIZ_WINDOW];
    size_t offset;
    int column, filled;
    bool scope;
    bool terminal_checked, terminal_active;
    struct termios original;
    double start;
} Viz;

static uint32_t viz_color(double magnitude)
{
    // Dark blue through violet and orange to warm white over an 80 dB range.
    double level = (fourier_value_to_db(4 * magnitude) + DB_RANGE) / DB_RANGE;
    uint32_t r = 7 + (uint32_t)(248 * math_clamp(2 * level - .35, 0, 1));
    uint32_t g = 10 + (uint32_t)(245 * math_clamp(1.8 * level - .75, 0, 1));
    uint32_t b = 24 + (uint32_t)(185 * math_clamp(1 - fabs(3 * level - 1), 0, 1) + 190 * math_clamp(4 * level - 3, 0, 1));
    return 0xff000000 | (r << 16) | (g << 8) | b;
}

static void viz_column(Viz *view)
{
    double left[VIZ_WINDOW / 2], right[VIZ_WINDOW / 2];
    fourier_transform(view->samples[0], VIZ_WINDOW, view->offset, left);
    fourier_transform(view->samples[1], VIZ_WINDOW, view->offset, right);

    // Give low frequencies more space. Keep the strongest bin from either
    // channel so opposite-phase stereo signals remain visible.
    uint32_t pixels[VIZ_HEIGHT];
    size_t first = 0;
    for (size_t y = 0; y < VIZ_HEIGHT; y++)
    {
        size_t end = (y + 1) * (y + 1) * (VIZ_WINDOW / 2) / (VIZ_HEIGHT * VIZ_HEIGHT);
        double peak = fmax(left[first], right[first]);
        for (size_t i = first + 1; i < end; i++)
        {
            peak = fmax(peak, fmax(left[i], right[i]));
        }
        pixels[VIZ_HEIGHT - 1 - y] = viz_color(peak);
        first = end;
    }
    SDL_Rect strip = {view->column, 0, 1, VIZ_HEIGHT};
    SDL_UpdateTexture(view->history, &strip, pixels, sizeof(*pixels));
    view->column = (view->column + 1) % VIZ_WIDTH;
    if (view->filled < VIZ_WIDTH)
    {
        view->filled++;
    }
}

static void viz_spectrogram(Viz *view)
{
    // Scroll by drawing the two sides of the circular texture in time order.
    int tail = view->filled - view->column;
    if (tail)
    {
        SDL_Rect src = {view->column, 0, tail, VIZ_HEIGHT};
        SDL_Rect dst = {0, 0, tail, VIZ_HEIGHT};
        SDL_RenderCopy(view->renderer, view->history, &src, &dst);
    }
    if (view->column)
    {
        SDL_Rect src = {0, 0, view->column, VIZ_HEIGHT};
        SDL_Rect dst = {VIZ_WIDTH - view->column, 0, view->column, VIZ_HEIGHT};
        SDL_RenderCopy(view->renderer, view->history, &src, &dst);
    }
}

static void viz_scope(Viz *view)
{
    SDL_SetRenderDrawColor(view->renderer, 35, 40, 59, 255);
    for (int x = 0; x < VIZ_WIDTH; x += VIZ_WIDTH / 12)
    {
        SDL_RenderDrawLine(view->renderer, x, 0, x, VIZ_HEIGHT);
    }
    for (int y = 0; y < VIZ_HEIGHT; y += VIZ_HEIGHT / 6)
    {
        SDL_RenderDrawLine(view->renderer, 0, y, VIZ_WIDTH, y);
    }

    // Trigger on a rising zero crossing. Preserve relative stereo phase.
    size_t start = view->offset;
    for (size_t i = 1; i < VIZ_WINDOW - VIZ_WIDTH; i++)
    {
        size_t j = (view->offset + i) % VIZ_WINDOW;
        if (view->samples[0][(j + VIZ_WINDOW - 1) % VIZ_WINDOW] <= 0 && view->samples[0][j] > 0)
        {
            start = j;
            break;
        }
    }
    for (int ch = 0; ch < 2; ch++)
    {
        SDL_Point trace[VIZ_WIDTH];
        for (int x = 0; x < VIZ_WIDTH; x++)
        {
            double sample = view->samples[ch][(start + x) % VIZ_WINDOW];
            trace[x] = (SDL_Point){x, (int)((1 - sample) * (VIZ_HEIGHT - 1) / 2)};
        }
        SDL_SetRenderDrawColor(view->renderer, ch ? 95 : 255, ch ? 239 : 162, ch ? 219 : 74, 255);
        SDL_RenderDrawLines(view->renderer, trace, VIZ_WIDTH);
    }
}

static void viz_destroy(Viz *view)
{
    SDL_DestroyTexture(view->history);
    SDL_DestroyRenderer(view->renderer);
    SDL_DestroyWindow(view->window);
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    view->window = NULL;
}

static void viz_close(void *context)
{
    Viz *view = context;
    if (view->window)
    {
        monitor_stop();
        viz_destroy(view);
    }
}

static void viz_free(void *context)
{
    Viz *view = context;
    viz_close(view);
    if (view->terminal_active)
    {
        terminal_restore(view->original);
        clearerr(stdin);
    }
}

static void viz_title(Viz *view)
{
    SDL_SetWindowTitle(view->window, view->scope ? "CSynth   /   Scope     [Tab] Spectrogram" : "CSynth   /   Spectrogram     [Tab] Scope");
}

static csError viz_init(void *context)
{
    Viz *view = context;
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) < 0)
    {
        return error_type_message(csErrorDisplay, "%s", SDL_GetError());
    }
    view->window = SDL_CreateWindow("CSynth", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, VIZ_WIDTH, VIZ_HEIGHT, SDL_WINDOW_RESIZABLE);
    view->renderer = view->window ? SDL_CreateRenderer(view->window, -1, 0) : NULL;
    view->history = view->renderer ? SDL_CreateTexture(view->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, VIZ_WIDTH, VIZ_HEIGHT) : NULL;
    if (!view->history || !monitor_start())
    {
        log_error("Unable to display playback: %s", view->history ? "monitor already in use" : SDL_GetError());
        viz_destroy(view);
        return csErrorDisplay;
    }
    SDL_RenderSetLogicalSize(view->renderer, VIZ_WIDTH, VIZ_HEIGHT);
    viz_title(view);
    view->start = time_sec();
    return csErrorNone;
}

static int viz_terminal_key(Viz *view)
{
    // Wait until all run loops have initialized. Leave redirected input and
    // terminals already managed by terminal_run() alone.
    if (!view->terminal_checked)
    {
        view->terminal_checked = true;
        struct termios term;
        if (tcgetattr(STDIN_FILENO, &term) == 0 && (term.c_lflag & ICANON))
        {
            view->terminal_active = terminal_configure(0, &view->original);
        }
    }
    return view->terminal_active ? terminal_read(EXIT_KEY) : 0;
}

static csRunOrError viz_tick(void *context)
{
    Viz *view = context;
    int terminal_key = viz_terminal_key(view);
    if (terminal_key < 0)
    {
        return (csRunOrError){.run = csBreak};
    }
    if (terminal_key > 0)
    {
        control_input_keyboard(time_sec() - view->start, terminal_key);
    }
    if (!view->window)
    {
        return (csRunOrError){.run = csContinue};
    }
    SDL_Event event;
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_QUIT || (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_CLOSE))
        {
            viz_close(view);
            return (csRunOrError){.run = csContinue};
        }
        if (event.type == SDL_KEYDOWN)
        {
            SDL_Keysym key = event.key.keysym;
            if (key.sym == SDLK_ESCAPE || (key.sym == SDLK_c && (key.mod & KMOD_CTRL)))
            {
                return (csRunOrError){.run = csBreak};
            }
            if (key.sym == SDLK_TAB)
            {
                if (!event.key.repeat)
                {
                    view->scope = !view->scope;
                    view->column = view->filled = 0;
                    viz_title(view);
                }
            }
            else
            {
                control_input_keyboard(time_sec() - view->start, key.sym);
            }
        }
    }

    MonitorFrame block[MONITOR_CAPACITY];
    size_t count = monitor_read(block, MONITOR_CAPACITY);
    for (size_t i = 0; i < count; i++)
    {
        view->samples[0][view->offset] = block[i].left / 32768.0;
        view->samples[1][view->offset] = block[i].right / 32768.0;
        view->offset = (view->offset + 1) % VIZ_WINDOW;
        if (!view->scope && view->offset % VIZ_HOP == 0)
        {
            viz_column(view);
        }
    }
    SDL_SetRenderDrawColor(view->renderer, 7, 10, 24, 255);
    SDL_RenderClear(view->renderer);
    if (view->scope)
    {
        viz_scope(view);
    }
    else
    {
        viz_spectrogram(view);
    }
    SDL_RenderPresent(view->renderer);
    return (csRunOrError){.run = csContinue};
}

/** Observe the playing mix. Tab switches views. Closing the window keeps playback running. */
RunLoop viz(void)
{
    return (RunLoop){.init = viz_init, .tick = viz_tick, .free = viz_free, .context = calloc_(1, sizeof(Viz)), .manage_context = true};
}

#endif // CSYNTH_VIZ_H
