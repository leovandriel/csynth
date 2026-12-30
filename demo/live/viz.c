//usr/bin/gcc "$0" -o bin/demo_viz -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/demo_viz "$@"; exit $?
#include "../../src/run/viz.h"
#include "../../src/run/play.h"
#include "../sketches/breakbeat.h"
#include "./silk.h"

int main(void)
{
    static Trace kick, snare, hats, kit, gain, bass, mix;

    // Watch the kick make room for itself in the bass.
    func beat = drum_mix(observe(&kick, kicks(kick_punch_touch)),
                         observe(&snare, snares()), observe(&hats, cymbals(false)));
    func low = mul_(.55, mul(observe(&gain, bass_gain()), bass_notes(false)));
    func sub = share(loop_(PHRASE, observe(&bass, low)));
    func left = add(loop_(PHRASE, observe(&kit, beat)), sub);
    func right = add(loop_(PHRASE, drums(true)), sub);

    VizPanel overview = row(
        column(plot(&kit, "drums"), plot_(&gain, "bass gain", 0, 1), plot(&bass, "bass")),
        column(spectrogram(&kit, "drums"), spectrogram_(&bass, "bass", 800)));
    VizPanel hits = column(
        row(plot(&kick, "kick"), attack(&kick, "kick")),
        row(plot_(&snare, "snare", -2, 2), attack(&snare, "snare")),
        row(plot_(&hats, "hats", -.3, .3), attack(&hats, "hats")));
    VizPanel bass_view = column(
        plot(&bass, "bass"),
        row(scope(&bass, "bass"), spectrum_(&bass, "bass", 800)),
        spectrogram_(&bass, "bass", 800));
    VizPanel silk = plot(&mix, "left");
    silk.draw = draw_silk;

    RunLoop view = viz(tab("overview", overview), tab_time("drums", BAR, hits),
                       tab("bass", bass_view), tab_time("silk", BAR, silk));
    return play_stereo(observe(&mix, left), right, view);
}
