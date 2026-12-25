//usr/bin/gcc "$0" -o bin/bass -Wall -Wextra -O3 -lm -lportaudio && ./bin/bass "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    // Play the same phrase first on a plucked string, then on a sub-bass.
    func pitch = cycle(A1, E2, G1, D2);
    func string = loop_(.75, smooth_(.75, .69, bass_fingerstyle(pitch)));
    func synth = loop_(.75, smooth_(.75, .69, bass_sub(pitch)));
    return play_time(6, seq_fix_(3, string, synth));
}
