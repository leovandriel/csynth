//usr/bin/gcc "$0" -o bin/gauge -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/gauge "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/viz.h"

int main(void)
{
    static Trace pitch;
    // Observe the frequency as the tone slides between A3 and A4.
    func frequency = observe(&pitch, kr_range_(220, 440, sine_(.25)));
    return play(mul_(.3, sine(frequency)), viz(gauge_(&pitch, "Pitch (Hz)", 220, 440), plot_(&pitch, "Pitch (Hz)", 220, 440)));
}
