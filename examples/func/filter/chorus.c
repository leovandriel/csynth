//usr/bin/gcc "$0" -o bin/chorus -Wall -Wextra -O3 -lm -lportaudio && ./bin/chorus "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Alternate a dry chord and a gently modulated copy.
    func chord = avg(saw(D3), saw(A3), saw(E4));
    func wide = chorus_(sine_(.6), .024, .003, chord);
    return play(mul_(.4, seq_loop_(2, chord, wide)));
}
