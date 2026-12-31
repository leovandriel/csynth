#ifndef CSYNTH_PANEL_H
#define CSYNTH_PANEL_H

#include <limits.h>

#include "../mem/alloc.h"
#include "../util/error.h"
#include "../util/fourier.h"
#include "../util/trace.h"

#define PANEL_WINDOW 4096
#define PANEL_COLUMNS 768
#define PANEL_ATTACK_SECONDS .040

typedef enum
{
    PanelPlot,
    PanelGauge,
    PanelKeys,
    PanelSlider,
    PanelButton,
    PanelDial,
    PanelBend,
    PanelPiano,
    PanelAttack,
    PanelScope,
    PanelSpectrum,
    PanelSpectrogram
} PanelKind;

typedef struct VizRender VizRender;
struct PanelView;

typedef struct VizPanel
{
    const char *name;
    Trace *trace;
    double min, max;
    PanelKind kind;
    uint32_t color; // 0xffRRGGBB, or zero for the trace color.
    union
    {
        // A plot can draw its own history on the UI thread.
        void (*draw)(VizRender *, const struct PanelView *);
        const atomic_uchar *notes;
        const char *keymap;
        int key;
        struct
        {
            double *target;
            double position;
        } control;
    };

    // Only groups have children. viz() consumes the layout immediately.
    const char *title;
    double seconds;
    bool horizontal;
    size_t count;
    const struct VizPanel *children;
} VizPanel;

typedef struct
{
    double left, top, right, bottom;
} PanelBox;

typedef struct
{
    VizPanel panel;
    PanelBox box;
} PanelLeaf;

// Split in fractions of the window. Shared edges round to the same pixel
// when the window changes size. A first pass counts the leaves.
static inline size_t panel_layout(VizPanel group, PanelBox box, PanelLeaf *out)
{
    if (group.title || (group.children && !group.count))
    {
        return 0; // Only the top level may contain tabs.
    }
    if (!group.children)
    {
        if (out)
        {
            *out = (PanelLeaf){group, box};
        }
        return 1;
    }
    size_t n = 0;
    for (size_t i = 0; i < group.count; i++)
    {
        PanelBox part = box;
        double start = (double)i / (double)group.count;
        double end = (double)(i + 1) / (double)group.count;
        if (group.horizontal)
        {
            part.left = math_lerp(box.left, box.right, start);
            part.right = math_lerp(box.left, box.right, end);
        }
        else
        {
            part.top = math_lerp(box.top, box.bottom, start);
            part.bottom = math_lerp(box.top, box.bottom, end);
        }
        size_t leaves = panel_layout(group.children[i], part, out ? out + n : NULL);
        if (!leaves || leaves > INT_MAX - n)
        {
            return 0;
        }
        n += leaves;
    }
    return n;
}

typedef struct
{
    double low, high;
    bool present;
} PanelRange;

static void panel_include(PanelRange *range, double low, double high)
{
    range->low = range->present ? fmin(range->low, low) : low;
    range->high = range->present ? fmax(range->high, high) : high;
    range->present = true;
}

// Scope, spectrum and spectrogram for one trace share this display-side
// window. Transform at most once for any given position in the input.
typedef struct
{
    double samples[PANEL_WINDOW], bins[PANEL_WINDOW / 2];
    size_t offset;
    size_t age;
} PanelWindow;

// A view reads each trace once. All its panels share the clock, default color,
// latest value and any requested analysis, regardless of layout order.
typedef struct PanelSignal
{
    Trace *trace;
    struct PanelSignal *next;
    struct PanelView *plots;
    uint32_t color;
    double time, tick, latest;
    PanelWindow *window;
    PanelRange *attack;
    double average, start, peak;
} PanelSignal;

typedef struct PanelView
{
    VizPanel panel;
    PanelBox box;
    PanelSignal *signal;
    struct PanelView *next;
    double seconds;
    uint64_t column;
    PanelRange *history;
    int band;
    uint64_t painted;
} PanelView;

static inline bool panel_is_continuous(PanelKind kind)
{
    return kind == PanelSlider || kind == PanelDial || kind == PanelBend;
}

static inline bool panel_is_control(PanelKind kind)
{
    return panel_is_continuous(kind) || kind == PanelButton || kind == PanelPiano;
}

static inline bool panel_has_signal(PanelKind kind)
{
    return kind != PanelKeys && !panel_is_control(kind);
}

// Allocate one history per time plot and one analysis window per signal.
static inline csError panel_prepare(PanelView *items, int count, PanelSignal **signals, int *bands)
{
    static const uint32_t colors[] = {0xffffa24a, 0xff5fefdb, 0xffb39fff, 0xffec8fbc};
    int color = 0;
    for (int i = 0; i < count; i++)
    {
        PanelView *row = &items[i];
        VizPanel p = row->panel;
        if (!panel_has_signal(p.kind))
        {
            if (p.kind == PanelKeys && !p.notes)
            {
                return error_type(csErrorInvalidArgument);
            }
            continue;
        }
        bool frequency = p.kind == PanelSpectrum || p.kind == PanelSpectrogram;
        bool valid = frequency ? p.max >= 0 : p.kind == PanelGauge ? p.max >= p.min
                                                                   : p.max > p.min;
        if (!p.trace || !p.name || !isfinite(p.min) || !isfinite(p.max) || !valid)
        {
            return error_type(csErrorInvalidArgument);
        }

        PanelSignal *signal = *signals;
        while (signal && signal->trace != p.trace)
        {
            signal = signal->next;
        }
        if (!signal)
        {
            signal = calloc_(1, sizeof(PanelSignal));
            if (!signal)
            {
                return csErrorMemoryAlloc;
            }
            signal->trace = p.trace;
            signal->color = colors[color++ % 4];
            signal->time = signal->latest = NAN;
            signal->next = *signals;
            *signals = signal;
        }
        row->signal = signal;
        if (!p.color)
        {
            row->panel.color = signal->color;
        }
        if (p.kind == PanelPlot || p.kind == PanelSpectrogram)
        {
            row->next = signal->plots;
            signal->plots = row;
        }
        if (p.kind == PanelSpectrogram)
        {
            row->band = (*bands)++;
        }
        if (p.kind == PanelPlot)
        {
            row->history = calloc_(PANEL_COLUMNS, sizeof(PanelRange));
            if (!row->history)
            {
                return csErrorMemoryAlloc;
            }
        }
        if (p.kind == PanelAttack && !signal->attack)
        {
            signal->attack = calloc_(PANEL_COLUMNS, sizeof(PanelRange));
            if (!signal->attack)
            {
                return csErrorMemoryAlloc;
            }
        }
        if ((frequency || p.kind == PanelScope) && !signal->window)
        {
            signal->window = calloc_(1, sizeof(PanelWindow));
            if (!signal->window)
            {
                return csErrorMemoryAlloc;
            }
            signal->window->age = PANEL_WINDOW;
        }
    }
    return csErrorNone;
}

static inline void panel_free(PanelView *items, int count, PanelSignal *signals)
{
    for (int i = 0; items && i < count; i++)
    {
        free_(items[i].history);
    }
    free_(items);
    while (signals)
    {
        PanelSignal *next = signals->next;
        free_(signals->window);
        free_(signals->attack);
        free_(signals);
        signals = next;
    }
}

// Trigger on a sudden rise above the recent rectified level. Capture once
// per hit, then hold the waveform until the next attack, even through rests.
static void panel_attack(PanelSignal *signal, TracePoint p)
{
    double level = fabs(p.value);
    if ((!signal->peak || p.time - signal->start >= PANEL_ATTACK_SECONDS) && level > fmax(.01, 6 * signal->average))
    {
        memset(signal->attack, 0, PANEL_COLUMNS * sizeof(PanelRange));
        signal->start = p.time;
        signal->peak = level;
    }
    signal->average += fmin(1, signal->tick / .015) * (level - signal->average);
    double column = (p.time - signal->start) / PANEL_ATTACK_SECONDS * PANEL_COLUMNS;
    if (signal->peak && column >= 0 && column < PANEL_COLUMNS)
    {
        signal->peak = fmax(signal->peak, level);
        panel_include(&signal->attack[(size_t)column], p.value, p.value);
    }
}

// Derive the sample interval from consecutive timestamps. A missing
// stretch breaks the FFT window but leaves the previous attack on screen.
static void panel_sample(PanelSignal *signal, TracePoint p)
{
    double dt = p.time - signal->time;
    PanelWindow *w = signal->window;
    if (dt > 0)
    {
        if (signal->tick && dt > 1.5 * signal->tick)
        {
            if (w)
            {
                memset(w, 0, sizeof(*w));
                w->age = PANEL_WINDOW;
            }
            signal->average = 0;
        }
        else
        {
            signal->tick = dt;
        }
    }
    signal->time = p.time;
    if (isfinite(p.value))
    {
        signal->latest = p.value;
        if (signal->attack)
        {
            panel_attack(signal, p);
        }
    }
    if (w)
    {
        w->samples[w->offset] = isfinite(p.value) ? p.value : 0;
        w->offset = (w->offset + 1) % PANEL_WINDOW;
        w->age++;
    }
}

// Start at the most recent rising zero crossing with half a window
// still available. Fall back to the latest half for DC and slow signals.
static size_t panel_trigger(const PanelWindow *w)
{
    size_t latest = (w->offset + PANEL_WINDOW / 2) % PANEL_WINDOW;
    for (size_t i = 0; i < PANEL_WINDOW / 2; i++)
    {
        size_t j = (latest + PANEL_WINDOW - i) % PANEL_WINDOW;
        if (w->samples[(j + PANEL_WINDOW - 1) % PANEL_WINDOW] <= 0 && w->samples[j] > 0)
        {
            return j;
        }
    }
    return latest;
}

// Combine all intervals covered by a pixel so a narrow plot retains peaks.
static PanelRange panel_range(const PanelRange *history, int width, int next, int start, int end)
{
    PanelRange result = {0};
    for (int i = start; i < end; i++)
    {
        PanelRange range = history[(next + i) % width];
        if (range.present)
        {
            panel_include(&result, range.low, range.high);
        }
    }
    return result;
}

static uint32_t panel_color(double magnitude)
{
    // Dark blue through violet and orange to warm white over an 80 dB range.
    double level = (fourier_value_to_db(4 * magnitude) + DB_RANGE) / DB_RANGE;
    uint32_t r = 7 + (uint32_t)(248 * math_clamp(2 * level - .35, 0, 1));
    uint32_t g = 10 + (uint32_t)(245 * math_clamp(1.8 * level - .75, 0, 1));
    uint32_t b = 24 + (uint32_t)(185 * math_clamp(1 - fabs(3 * level - 1), 0, 1) + 190 * math_clamp(4 * level - 3, 0, 1));
    return 0xff000000 | (r << 16) | (g << 8) | b;
}

// Give low frequencies more space.
static void panel_bins(uint32_t *pixels, int height, const double *spectrum, size_t bins)
{
    size_t first = 0;
    for (int y = 0; y < height; y++)
    {
        size_t end = (y + 1) * (y + 1) * bins / (height * height);
        double peak = spectrum[first];
        for (size_t i = first + 1; i < end; i++)
        {
            peak = fmax(peak, spectrum[i]);
        }
        pixels[height - 1 - y] = panel_color(peak);
        first = end;
    }
}

static int panel_y(VizPanel p, double value, int height)
{
    double level = (p.max - value) / (p.max - p.min);
    return (int)(math_clamp(level, 0, 1) * (height - 1));
}

static size_t panel_spectrum(PanelView *row)
{
    PanelWindow *w = row->signal->window;
    double tick = row->signal->tick;
    // Share the transform across tabs and bound work at very short sweeps.
    if (w->age >= PANEL_WINDOW / 64)
    {
        fourier_transform(w->samples, PANEL_WINDOW, w->offset, w->bins);
        w->age = 0;
    }
    double hz = row->panel.max;
    return hz ? (size_t)math_clamp(ceil(hz * PANEL_WINDOW * tick), 1, PANEL_WINDOW / 2) : PANEL_WINDOW / 2;
}

#endif // CSYNTH_PANEL_H
