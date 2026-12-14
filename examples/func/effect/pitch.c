//usr/bin/gcc "$0" -o bin/pitch -Wall -Wextra -O3 -lm -lportaudio && ./bin/pitch "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Repeat the same rhythm one octave higher.
    func riff = sine(seq_loop_(.25, C4, E4, G4, B4));
    return play(mul_(.3, seq_loop_(1, riff, pitch_(2, riff))));
}
