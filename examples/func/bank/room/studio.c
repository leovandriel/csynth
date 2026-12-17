//usr/bin/gcc "$0" -o bin/studio -Wall -Wextra -O3 -lm -lportaudio && ./bin/studio "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Subtract the direct sound to hear just the studio reflections.
    func studio = studio_create(param(EvalParamPitchTick), false, 42);
    func reflections = sub(studio, impulse_create());
    func note = decay_(.08, piano_electric(E4));
    return play(loop_(1.5, convolve(SAMPLE_RATE / 2, reflections, note)));
}
