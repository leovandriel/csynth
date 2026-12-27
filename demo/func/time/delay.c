//usr/bin/gcc "$0" -o bin/delay -Wall -Wextra -O3 -lm -lportaudio && ./bin/delay "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Play a quieter copy a dotted eighth later at 120 bpm.
    func note = decay_(.08, sine(G4));
    func echo = delay_(.375, mul_(.4, note));
    return play(mul_(.45, loop_(1.5, add(note, echo))));
}
