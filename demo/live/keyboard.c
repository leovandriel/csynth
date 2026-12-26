//usr/bin/gcc "$0" -o bin/demo_keyboard -Wall -Wextra -O3 -lm -lportaudio && ./bin/demo_keyboard "$@"; exit $?
#include <stdio.h>

#include "../../src/func/all.h"
#include "../../src/run/play_keyboard.h"

int main(void)
{
    printf("Play notes with %s and drums with q w e.\n", KEYBOARD_KEYS);
    puts("Press Space to switch between electric piano (default) and saw synth. Esc quits.");

    func drums = mul_(2, add(trigger('q', bdrum()), trigger('w', snare()), trigger('e', hihat())));
    func piano = piano_electric(C4);
    func synth = unison_(5, .01, saw(C4));

    // Sample the switch at each strike so ringing notes keep their instrument.
    func instrument = sample(selector(' ', ZERO, ONE));
    func note = pick(instrument, piano, synth);
    func keys = mul_(.5, keyboard(trigger, decay_(.5, note)));
    return play_keyboard(add(drums, keys));
}
