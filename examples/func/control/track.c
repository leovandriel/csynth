//usr/bin/gcc "$0" -o bin/track -Wall -Wextra -O3 -lm -lportaudio && ./bin/track "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play_keyboard.h"

int main(void)
{
    // Play z, x, c, v, ... then press Esc to save the key presses.
    if (!isatty(STDIN_FILENO))
    {
        return 0;
    }
    func keys = keyboard(trigger, mul_(.3, decay_(.18, sine(C4))));
    return play_keyboard(track("output/keys.rec", keys));
}
