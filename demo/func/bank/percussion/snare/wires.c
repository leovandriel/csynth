//usr/bin/gcc "$0" -o bin/wires -Wall -Wextra -O3 -lm -lportaudio && ./bin/wires "$@"; exit $?
#include "../../../../../src/func/all.h"
#include "../../../../../src/run/play.h"

int main(void)
{
    // Hear the head, the wires alone, then both together.
    func head = decay_(.05, sine_(185));
    func wires = decay_(.08, wires_(3900, .9, head));
    func drum = mul_(.25, head);
    return play(loop_(.6, cycle(drum, wires, add(drum, wires))));
}
