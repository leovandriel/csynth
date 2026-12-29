//usr/bin/gcc "$0" -o bin/restart -Wall -Wextra -O3 -lm -lportaudio && ./bin/restart "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    func hits = loop_(.25, impulse_create());
    func note = decay_(.1, sine(cycle(C4, E4, G4)));
    return play(mul_(.3, restart(hits, note)));
}
