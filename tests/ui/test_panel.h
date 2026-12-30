#include "../../src/ui/panel.h"
#include "../util/test.h"

void test_panel(void)
{
    // The same captured signal can span values well above audio levels.
    VizPanel plot = {.min = 100, .max = 500};
    PanelRange span = {0};
    panel_include(&span, 200, 400);
    assert_long_equal(panel_y(plot, span.high, 33), 8);
    assert_long_equal(panel_y(plot, span.low, 33), 24);

    // Downsampling across the wrap retains both extremes and skips gaps.
    PanelRange history[] = {span, {0}, {125, 325, true}};
    PanelRange range = panel_range(history, 3, 2, 0, 2);
    assert_double_equal(range.low, 125);
    assert_double_equal(range.high, 400);
    assert(!panel_range(history, 3, 2, 2, 3).present);

    uint32_t pixels[32];
    // At 8192 Hz, a 512 Hz tone falls halfway up a quadratic 0..2048 Hz axis.
    PanelWindow window = {0};
    PanelSignal signal = {.window = &window, .time = NAN};
    PanelView spectrum = {.panel.max = 2048, .signal = &signal};
    for (int i = 0; i < PANEL_WINDOW; i++)
    {
        panel_sample(&signal, (TracePoint){i / 8192., .5 * sin(2 * PI * i / 16)});
    }
    size_t bins = panel_spectrum(&spectrum);
    assert_long_equal(bins, 1024);
    assert_long_equal(window.age, 0);
    assert_double_equal(window.bins[256], .125);
    panel_bins(pixels, 32, window.bins, bins);
    assert_long_equal(pixels[15] >> 8, panel_color(.125) >> 8);
    assert_long_equal(pixels[0], panel_color(0));
    assert_long_equal(pixels[31], panel_color(0));
    // A scope triggers on a rising crossing, even across a ring boundary.
    size_t trigger = panel_trigger(&window);
    assert(window.samples[trigger] > 0);
    assert(window.samples[(trigger + PANEL_WINDOW - 1) % PANEL_WINDOW] <= 0);
    assert(trigger <= PANEL_WINDOW / 2 && trigger > PANEL_WINDOW / 2 - 16);
    panel_sample(&signal, (TracePoint){.5, NAN});
    assert_long_equal(window.age, 1);
    assert_double_equal(window.samples[0], 0);
    memset(window.samples, 0, sizeof(window.samples));
    window.offset = PANEL_WINDOW / 2 + 3;
    assert_long_equal(panel_trigger(&window), 3);
    window.samples[0] = .5;
    assert_long_equal(panel_trigger(&window), 0);
    spectrum.panel.max = 5000;
    assert_long_equal(panel_spectrum(&spectrum), PANEL_WINDOW / 2);
    // A second peak during the capture belongs to the same hit. A long
    // rest holds the shape, then a quieter hit gets its own scale.
    PanelRange capture[PANEL_COLUMNS] = {0};
    PanelSignal hit = {.attack = capture, .time = NAN};
    panel_sample(&hit, (TracePoint){0, .001});
    assert(!capture[0].present);
    panel_sample(&hit, (TracePoint){.001, -.25});
    panel_sample(&hit, (TracePoint){.002, 1});
    assert_double_equal(capture[0].low, -.25);
    assert_double_equal(hit.peak, 1);
    assert(capture[PANEL_COLUMNS / 40].present);
    panel_sample(&hit, (TracePoint){.101, 0});
    assert_double_equal(hit.peak, 1);
    assert_double_equal(capture[0].low, -.25);
    panel_sample(&hit, (TracePoint){.102, .1});
    assert_double_equal(hit.peak, .1);
    assert_double_equal(capture[0].high, .1);
    assert(!capture[PANEL_COLUMNS / 40].present);
}
