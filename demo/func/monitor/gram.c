//usr/bin/gcc "$0" -o bin/gram -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/gram "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/viz.h"

int main(void)
{
    static Trace tone;
    func fm = pitch_shift(kr_range_(0, 8, sine_(0.5)), sine(C2));
    return play(observe(&tone, fm), viz(spectrogram(&tone, "fm")));
}
