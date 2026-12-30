//usr/bin/gcc "$0" -o bin/pause -Wall -Wextra -O3 -lm -lportaudio && ./bin/pause "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // press space to pause/play
    func note = pick(presses(&keys, ' '), sine(mul(C4, sine_(.1))), ZERO);
    return play(note, computer(&keys));
}
