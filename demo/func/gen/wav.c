//usr/bin/gcc "$0" -o bin/wav -Wall -Wextra -O3 -lm -lportaudio && ./bin/wav "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play_keyboard.h"

int main(void)
{
    // play meow keyboard
    func note = keyboard_shift_(trigger, 0, wav("demo/func/gen/meow.wav"));
    log_info("keyboard keys: %s", KEYBOARD_KEYS);
    return play_keyboard(note);
}
