//usr/bin/gcc "$0" -o bin/demo_keyboard -Wall -Wextra -O3 -lm -lportaudio && ./bin/demo_keyboard "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play_keyboard.h"

int main(void)
{
    func drums = mul_(2, add(
                             trigger('q', bdrum()),
                             trigger('w', snare()),
                             trigger('e', hihat())));
    func note = decay_(.5, unison_(5, .01, saw(C4)));
    func keys = mul_(.5, keyboard(trigger, note));
    return play_keyboard(add(drums, keys));
}
