//usr/bin/gcc "$0" -o bin/mixer -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/mixer "$@"; exit $?
#include "../../src/run/play.h"
#include "../../src/run/viz.h"
#include "../sketches/breakbeat.h"

int main(void)
{
    static Trace beat_trace, bass_trace, mix;
    Keys keys = {0};
    double kit = .8, sub = .6;
    func kit_gain = slope_(200, mute(&keys, 'd', field(&kit)));
    func sub_gain = slope_(200, mute(&keys, 'b', field(&sub)));
    func beat = observe(&beat_trace, mul(kit_gain, loop_(PHRASE, drums(false))));
    func bass = observe(&bass_trace, mul(sub_gain, loop_(PHRASE, bass_line(false))));

    RunLoop view = viz_keys(&keys,
                            row(plot(&beat_trace, "drums"), plot(&bass_trace, "bass")),
                            scope(&mix, "mix"),
                            column(row(slider("drums", &kit), slider("bass", &sub)),
                                   row(button("mute [d]", 'd'), button("mute [b]", 'b'))));
    return play(observe(&mix, add(beat, bass)), view);
}
