//usr/bin/gcc "$0" -o bin/demo_viz -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/demo_viz "$@"; exit $?
#include "../../src/run/viz.h"
#include "../sketches/breakbeat.h"

int main(void)
{
    // Watch the kick make room for itself in the bass.
    func kick = label("kick", kicks(kick_punch_touch));
    func snare = label("snare", snares());
    func hats = label("hats", cymbals(false));
    func kit = label("drums", drum_mix(kick, snare, hats));
    func gain = label("bass gain", bass_gain());
    func bass = label("bass", mul_(.55, mul(gain, bass_notes(false))));
    func sub = share(loop_(PHRASE, bass));
    func left = add(loop_(PHRASE, kit), sub);
    func right = add(loop_(PHRASE, drums(true)), sub);

    VizPanel overview = row(
        column(plot(kit), plot_(gain, 0, 1), plot(bass)),
        column(spectrogram(kit), spectrogram_(bass, 800)));
    VizPanel hits = column(
        row(plot(kick), attack(kick)),
        row(plot_(snare, -2, 2), attack(snare)),
        row(plot_(hats, -.3, .3), attack(hats)));
    VizPanel low = column(
        plot(bass),
        row(scope(bass), spectrum_(bass, 800)),
        spectrogram_(bass, 800));

    RunLoop view = viz(tab("overview", overview), tab_time("drums", BAR, hits), tab("bass", low));
    return play_stereo(left, right, view);
}
