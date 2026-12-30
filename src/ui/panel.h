#ifndef CSYNTH_PANEL_H
#define CSYNTH_PANEL_H

#include <limits.h>

#include "../io/trace_buffer.h"
#include "../util/fourier.h"

#define PANEL_WINDOW 4096
#define PANEL_COLUMNS 768
#define PANEL_ATTACK_SECONDS .040

typedef struct
{
    const char *name;
    const Func *func;
    size_t index;
    bool mix;
} VizSource;

typedef enum
{
    PanelPlot,
    PanelGauge,
    PanelKeys,
    PanelSlider,
    PanelButton,
    PanelAttack,
    PanelScope,
    PanelSpectrum,
    PanelSpectrogram
} PanelKind;

typedef struct VizPanel
{
    VizSource source;
    double min, max;
    PanelKind kind;
    union
    {
        const atomic_uchar *notes;
        int key;
        struct
        {
            double *target;
            double position;
        } slider;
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

// Scope, spectrum and spectrogram for one instance share this display-side
// window. Transform at most once for any given position in the input.
typedef struct
{
    double samples[PANEL_WINDOW], bins[PANEL_WINDOW / 2];
    size_t offset;
    bool current;
} PanelWindow;

typedef struct PanelView
{
    VizPanel panel;
    PanelBox box;
    TraceInstance *signal;
    uint32_t color;
    PanelRange range, *history;
    double average, age, peak;
    int band;
    PanelWindow *window;
    bool owns_window;
    const struct PanelView *attack;
} PanelView;

static csError panel_bind(PanelView *row, int index)
{
    static const uint32_t colors[] = {0xffffa24a, 0xff5fefdb, 0xffb39fff, 0xffec8fbc};
    row->color = colors[row->panel.source.mix ? 0 : index % ARRAY_SIZE(colors)];
    VizPanel p = row->panel;
    VizSource source = p.source;
    bool frequency = p.kind == PanelSpectrum || p.kind == PanelSpectrogram;
    bool valid_range = frequency ? p.max >= 0 : p.kind == PanelGauge ? p.max >= p.min
                                                                     : p.max > p.min;
    if ((!source.mix && !source.name && !source.func) || !isfinite(p.min) || !isfinite(p.max) || !valid_range)
    {
        return error_type(csErrorInvalidArgument);
    }
    if (source.mix)
    {
        row->panel.source.name = "mix";
        return source.index ? error_type(csErrorInvalidArgument) : csErrorNone;
    }
    LabelTrack *track = NULL;
    for (LabelTrack *t = trace_buffer_list; t; t = t->next)
    {
        if (t->instances && (source.func ? t->source == source.func : !strcmp(t->label, source.name)))
        {
            if (track)
            {
                return error_type_message(csErrorInvalidArgument, "Ambiguous signal label '%s'", t->label);
            }
            track = t;
        }
    }
    if (!track)
    {
        if (source.func)
        {
            return error_type_message(csErrorNotFound, "Pass the function returned by label()");
        }
        return error_type_message(csErrorNotFound, "Unknown signal label '%s'", source.name);
    }
    row->panel.source.name = track->label;
    row->signal = track->instances;
    for (size_t i = 0; row->signal && i < source.index; i++)
    {
        row->signal = row->signal->next;
    }
    if (!row->signal)
    {
        return error_type_message(csErrorNotFound, "No instance %zu of '%s'", source.index, track->label);
    }
    return p.kind == PanelGauge ? csErrorNone : trace_buffer_capture(row->signal);
}

static inline bool panel_is_control(PanelKind kind)
{
    return kind == PanelSlider || kind == PanelButton;
}

static inline bool panel_has_signal(PanelKind kind)
{
    return kind != PanelKeys && !panel_is_control(kind);
}

// Allocate one history per time plot and one analysis window per signal.
static inline csError panel_prepare(PanelView *items, int count, int *bands)
{
    int colors = 0;
    for (int i = 0; i < count; i++)
    {
        PanelView *row = &items[i];
        if (!panel_has_signal(row->panel.kind))
        {
            if (row->panel.kind == PanelKeys && !row->panel.notes)
            {
                return error_type(csErrorInvalidArgument);
            }
            continue;
        }
        csError error = panel_bind(row, colors);
        if (error)
        {
            return error;
        }
        if (row->panel.kind == PanelSpectrogram)
        {
            row->band = (*bands)++;
        }
        else if (row->panel.kind == PanelPlot || row->panel.kind == PanelAttack)
        {
            row->history = calloc_(PANEL_COLUMNS, sizeof(PanelRange));
            if (!row->history)
            {
                return csErrorMemoryAlloc;
            }
        }
        bool first = true;
        for (int j = 0; j < i; j++)
        {
            if (panel_has_signal(items[j].panel.kind) && items[j].signal == row->signal)
            {
                first = false;
                row->color = items[j].color;
                if (row->panel.kind != PanelGauge && !row->history && items[j].window)
                {
                    row->window = items[j].window;
                }
                if (row->panel.kind == PanelPlot && items[j].panel.kind == PanelAttack)
                {
                    row->attack = &items[j];
                }
                if (row->panel.kind == PanelAttack && items[j].panel.kind == PanelPlot)
                {
                    items[j].attack = row;
                }
            }
        }
        colors += first;
        if (row->panel.kind != PanelGauge && !row->history && !row->window)
        {
            row->window = calloc_(row->panel.source.mix ? 2 : 1, sizeof(PanelWindow));
            if (!row->window)
            {
                return csErrorMemoryAlloc;
            }
            row->owns_window = true;
        }
    }
    return csErrorNone;
}

static inline void panel_clear(PanelView *row)
{
    row->range.present = false;
    row->average = row->age = row->peak = 0;
    if (row->history)
    {
        memset(row->history, 0, PANEL_COLUMNS * sizeof(PanelRange));
    }
    if (row->owns_window)
    {
        memset(row->window, 0, (row->panel.source.mix ? 2 : 1) * sizeof(PanelWindow));
    }
}

static inline void panel_free(PanelView *items, int count)
{
    for (int i = 0; items && i < count; i++)
    {
        if (items[i].owns_window)
        {
            free_(items[i].window);
        }
        free_(items[i].history);
    }
    free_(items);
}

// Trigger on a sudden rise above the recent rectified level. Capture once
// per hit, then hold the waveform until the next attack, even through rests.
static void panel_attack(PanelView *row, double value, double tick)
{
    double level = isnan(value) ? 0 : fabs(value);
    if ((!row->peak || row->age >= PANEL_ATTACK_SECONDS) && level > fmax(.01, 6 * row->average))
    {
        memset(row->history, 0, PANEL_COLUMNS * sizeof(PanelRange));
        row->age = 0;
        row->peak = level;
    }
    row->average += fmin(1, tick / .015) * (level - row->average);
    if (row->peak)
    {
        if (row->age < PANEL_ATTACK_SECONDS && !isnan(value))
        {
            row->peak = fmax(row->peak, level);
            size_t column = (size_t)(row->age / PANEL_ATTACK_SECONDS * PANEL_COLUMNS);
            panel_include(&row->history[column], value, value);
        }
        row->age += tick;
    }
}

static void panel_push(PanelWindow *w, double value)
{
    w->samples[w->offset] = isnan(value) ? 0 : value;
    w->offset = (w->offset + 1) % PANEL_WINDOW;
    w->current = false;
}

static void panel_sample(PanelView *row, size_t index, MonitorFrame frame)
{
    if (!panel_has_signal(row->panel.kind))
    {
        return;
    }
    bool mix = row->panel.source.mix;
    if (row->panel.kind == PanelGauge)
    {
        if (mix)
        {
            row->peak = fmax(abs(frame.left), abs(frame.right)) / 32768.0;
        }
        return;
    }
    double left = mix ? frame.left / 32768.0 : row->signal->samples[index];
    double right = mix ? frame.right / 32768.0 : left;
    if (row->owns_window)
    {
        panel_push(row->window, left);
        if (mix)
        {
            panel_push(row->window + 1, right);
        }
    }
    else if (row->panel.kind == PanelAttack)
    {
        panel_attack(row, fabs(right) > fabs(left) ? right : left, frame.tick);
    }
    else if (row->panel.kind == PanelPlot && !isnan(left))
    {
        panel_include(&row->range, fmin(left, right), fmax(left, right));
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

static size_t panel_spectrum(PanelView *row, double tick)
{
    PanelWindow *w = row->window;
    if (!w->current)
    {
        fourier_transform(w->samples, PANEL_WINDOW, w->offset, w->bins);
        if (row->panel.source.mix)
        {
            // Keep opposite-phase channels visible, even if summing would cancel them.
            fourier_transform(w[1].samples, PANEL_WINDOW, w[1].offset, w[1].bins);
            for (int i = 0; i < PANEL_WINDOW / 2; i++)
            {
                w->bins[i] = fmax(w->bins[i], w[1].bins[i]);
            }
        }
        w->current = true;
    }
    double hz = row->panel.max;
    return hz ? (size_t)math_clamp(ceil(hz * PANEL_WINDOW * tick), 1, PANEL_WINDOW / 2) : PANEL_WINDOW / 2;
}

#endif // CSYNTH_PANEL_H
