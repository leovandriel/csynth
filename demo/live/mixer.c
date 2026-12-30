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

    // Fade out for 5 ms. Once the fade reaches one, pick stops advancing both parts.
    const double fade_time = .005;
    func restarting = tap(&keys, 'r', rect_env_(0, fade_time));
    func fade = slope_(1 / fade_time, max(toggle(&keys, ' '), restarting));
    func song = pick(continuous(fade), add(beat, bass), ZERO);

    // Restart both parts together, keeping the fade intact even when paused.
    func again = tap(&keys, 'r', delay_(fade_time, impulse_create()));
    func start = add(impulse_create(), again);
    func output = lerp(restart(start, song), ZERO, fade);

    RunLoop view = viz_keys(&keys,
                            row(plot(&beat_trace, "drums"), plot(&bass_trace, "bass")),
                            scope(&mix, "mix"),
                            row(slider("drums", &kit), button("mute [d]", 'd'),
                                slider("bass", &sub), button("mute [b]", 'b'),
                                button("pause [space]", ' '), button("restart [r]", 'r')));
    return play(observe(&mix, output), view);
}
