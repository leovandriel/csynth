//usr/bin/gcc "$0" -o bin/changed -Wall -Wextra -O3 -lm -lportaudio && ./bin/changed "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // The repeated C rings through the second step without a new attack.
    func frequency = share(seq_loop_(.25, C4, C4, G4, E4));
    func note = decay_(.2, sine(frequency));
    return play(mul_(.3, restart(changed(frequency), note)));
}
