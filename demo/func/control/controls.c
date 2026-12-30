//usr/bin/gcc "$0" -o bin/controls -Wall -Wextra -O3 -lm -lportaudio && ./bin/controls "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // Press 'b' for bass and 'h' for high notes. Each key toggles its part.
    func bass = loop_(.5, decay_(.2, sine(D2)));
    func high = loop_(.25, decay_(.05, triangle(A4)));
    func low = mute(&keys, 'b', bass);
    func top = mute(&keys, 'h', high);
    return play(mul_(.35, add(low, top)), computer(&keys));
}
