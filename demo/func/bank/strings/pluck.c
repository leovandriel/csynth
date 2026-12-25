//usr/bin/gcc "$0" -o bin/pluck -Wall -Wextra -O3 -lm -lportaudio && ./bin/pluck "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Move towards the middle of the string and back. The octave disappears there.
    func position = kr_range_(.1, .5, triangle_(.25));
    func octave = mul(pluck_weight(2, position), sine(A3));
    return play(mul_(.6, add(sine(A2), octave)));
}
