//usr/bin/gcc "$0" -o bin/convolve_direct -Wall -Wextra -O3 -lm -lportaudio && ./bin/convolve_direct "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Each impulse adds another copy of the note.
    func hit = impulse_create();
    func echoes = add(hit, delay_(.3, mul_(.5, hit)), delay_(.6, mul_(.25, hit)));
    func note = decay_(.08, piano_electric(E4));
    return play(loop_(1.5, convolve_direct(SAMPLE_RATE, echoes, note)));
}
