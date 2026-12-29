//usr/bin/gcc "$0" -o bin/demo_keyboard -Wall -Wextra -O3 -lm -lportaudio && ./bin/demo_keyboard "$@"; exit $?
#include <stdio.h>

#include "../../src/func/all.h"
#include "../../src/run/play.h"
#include "../../src/run/terminal_run.h"

int main(void)
{
    printf("Play notes with %s and drums with q w e.\n", KEYBOARD_KEYS);
    puts("Press Space to switch between electric piano (default) and saw synth. Esc quits.");

    Keys keys = {0};
    func drums = add(tap(&keys, 'q', bdrum()), tap(&keys, 'w', snare()), tap(&keys, 'e', hihat()));

    // Read the switch at each strike so ringing notes keep their instrument.
    func instrument = sample(presses(&keys, ' '));
    func note = pick(instrument, piano_electric(C4), unison_(5, .01, saw(C4)));
    func melody = typing(&keys, decay_(.5, note));
    return play(add(mul_(2, drums), mul_(.5, melody)), computer(&keys));
}
