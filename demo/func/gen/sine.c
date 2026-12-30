//usr/bin/gcc "$0" -o bin/sine -Wall -Wextra -O3 -lm -lportaudio && ./bin/sine "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // sine wave keyboard
    func fun = typing(&keys, decay_(.5, sine(C4)));
    log_info("keyboard keys: %s", KEYBOARD_KEYS);
    return play(fun, computer(&keys));
}
