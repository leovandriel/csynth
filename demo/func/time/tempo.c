//usr/bin/gcc "$0" -o bin/tempo -Wall -Wextra -O3 -lm -lportaudio && ./bin/tempo "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Double the speed while keeping the notes at the same pitch.
    func riff = sine(seq_loop_(.25, C4, E4, G4, B4));
    return play(mul_(.3, seq_loop_(1, riff, tempo_(2, riff))));
}
