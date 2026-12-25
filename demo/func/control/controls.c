//usr/bin/gcc "$0" -o bin/controls -Wall -Wextra -O3 -lm -lportaudio && ./bin/controls "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play_keyboard.h"

int main(void)
{
    // Press 'b' for bass and 'h' for high notes. Each key toggles its part.
    func bass = loop_(.5, decay_(.2, sine(D2)));
    func high = loop_(.25, decay_(.05, triangle(A4)));
    return play_keyboard(mul_(.35, add(mute('b', bass), mute('h', high))));
}
