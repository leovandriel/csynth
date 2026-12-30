//usr/bin/gcc "$0" -o bin/looper -Wall -Wextra -O3 -lm -lportaudio && ./bin/looper "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // Press 1 through 4 to start or stop recording each loop.
    func synth = typing(&keys, decay_(.5, sine(C4)));
    func fun = avg(
        looper_keyboard_('1', 2, synth),
        looper_keyboard_('2', 2, synth),
        looper_keyboard_('3', 2, synth),
        looper_keyboard_('4', 2, synth));
    return play(fun, computer(&keys));
}
