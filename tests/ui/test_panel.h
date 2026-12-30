#include "../../src/ui/panel.h"
#include "../util/test.h"

void test_panel(void)
{
    // The same captured signal can span values well above audio levels.
    TraceInstance signal = {0};
    LabelTrack track = {.label = "signal", .instances = &signal};
    trace_buffer_list = &track;
    PanelView plot = {.panel = {.source.name = "signal", .min = 100, .max = 500}};
    PanelView spectrum = {.panel = {.source.name = "signal", .max = 2048, .kind = PanelSpectrogram}};
    assert_long_equal(panel_bind(&plot, 0), csErrorNone);
    double *samples = signal.samples;
    assert_long_equal(panel_bind(&spectrum, 1), csErrorNone);
    assert_ptr_equal(samples, signal.samples);
    PanelWindow window = {0};
    spectrum.window = &window;
    spectrum.owns_window = true;
    MonitorFrame frame = {.tick = 1.0 / 8192};
    samples[0] = NAN;
    samples[1] = 200;
    samples[2] = 400;
    panel_sample(&plot, 0, frame);
    assert(!plot.range.present);
    panel_sample(&plot, 1, frame);
    panel_sample(&plot, 2, frame);
    assert_long_equal(panel_y(plot.panel, plot.range.high, 33), 8);
    assert_long_equal(panel_y(plot.panel, plot.range.low, 33), 24);

    // Downsampling across the wrap retains both extremes and skips gaps.
    PanelRange history[] = {plot.range, {0}, {125, 325, true}};
    PanelRange range = panel_range(history, 3, 2, 0, 2);
    assert_double_equal(range.low, 125);
    assert_double_equal(range.high, 400);
    assert(!panel_range(history, 3, 2, 2, 3).present);

    uint32_t pixels[32];
    // At 8192 Hz, a 512 Hz tone falls halfway up a quadratic 0..2048 Hz axis.
    for (int i = 0; i < PANEL_WINDOW; i++)
    {
        samples[i] = .5 * sin(2 * PI * i / 16);
        panel_sample(&spectrum, i, frame);
    }
    size_t bins = panel_spectrum(&spectrum, 1.0 / 8192);
    assert_long_equal(bins, 1024);
    assert(window.current);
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
    samples[0] = NAN;
    panel_sample(&spectrum, 0, frame);
    assert(!window.current);
    assert_double_equal(window.samples[0], 0);
    memset(window.samples, 0, sizeof(window.samples));
    window.offset = PANEL_WINDOW / 2 + 3;
    assert_long_equal(panel_trigger(&window), 3);
    window.samples[0] = .5;
    assert_long_equal(panel_trigger(&window), 0);
    spectrum.panel.max = 5000;
    assert_long_equal(panel_spectrum(&spectrum, 1.0 / 8192), PANEL_WINDOW / 2);
    // A second peak during the capture belongs to the same hit. A long
    // rest holds the shape, then a quieter hit gets its own scale.
    PanelRange capture[PANEL_COLUMNS] = {0};
    PanelView hit = {.panel.kind = PanelAttack, .history = capture, .signal = &signal};
    double tick = .001;
    panel_attack(&hit, .001, tick);
    assert(!capture[0].present);
    panel_attack(&hit, -.25, tick);
    panel_attack(&hit, 1, tick);
    assert_double_equal(capture[0].low, -.25);
    assert_double_equal(hit.peak, 1);
    assert(capture[PANEL_COLUMNS / 40].present);
    for (int i = 0; i < 100; i++)
    {
        panel_attack(&hit, NAN, tick);
    }
    assert_double_equal(hit.peak, 1);
    assert_double_equal(capture[0].low, -.25);
    panel_attack(&hit, .1, tick);
    assert_double_equal(hit.peak, .1);
    assert_double_equal(capture[0].high, .1);
    assert(!capture[PANEL_COLUMNS / 40].present);
    trace_buffer_release(&signal);
    trace_buffer_list = NULL;
}
