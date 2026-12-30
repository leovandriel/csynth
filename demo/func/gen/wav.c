//usr/bin/gcc "$0" -o bin/wav -Wall -Wextra -O3 -lm -lportaudio && ./bin/wav "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // play meow keyboard
    func note = typing(&keys, wav("demo/func/gen/meow.wav"));
    log_info("keyboard keys: %s", KEYBOARD_KEYS);
    return play(note, computer(&keys));
}
