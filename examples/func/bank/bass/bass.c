//usr/bin/gcc "$0" -o bin/bass -Wall -Wextra -O3 -lm -lportaudio && ./bin/bass "$@"; exit $?
#include "../../../../src/func/all.h"
#include "../../../../src/run/play.h"

int main(void)
{
    func pitch = cycle(A1, E2, G1, D2);
    return play(loop_(.75, smooth_(.75, .69, bass_fingerstyle(pitch))));
}
