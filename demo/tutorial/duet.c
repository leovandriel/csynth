//usr/bin/gcc "$0" -o bin/duet -Wall -Wextra -O3 -lm -lportaudio && ./bin/duet "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

int main(void)
{
    func notes = cycle(E4, B4, G4, cycle(D5, A4));
    func piano = fade_out_(.3, .12, piano_electric(notes));
    func bass = bass_fingerstyle(cycle(E2, C2, G2, A2));

    func keys = reverb_(.45, .35, loop_(.3, piano));
    func song = add(keys, loop_(1.2, bass));
    return play(mul_(.4, song));
}
