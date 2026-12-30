//usr/bin/gcc "$0" -o bin/track -Wall -Wextra -O3 -lm -lportaudio && ./bin/track "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    // Play z, x, c, v, ... then press Esc to save the key presses.
    if (!isatty(STDIN_FILENO))
    {
        return 0;
    }
    Keys keys = {0};
    func melody = typing(&keys, mul_(.3, decay_(.18, sine(C4))));
    return play(melody, computer_record(&keys, "output/keys.rec"));
}
