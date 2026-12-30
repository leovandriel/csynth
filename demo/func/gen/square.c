//usr/bin/gcc "$0" -o bin/square -Wall -Wextra -O3 -lm -lportaudio && ./bin/square "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // square wave keyboard
    func fun = typing(&keys, decay_(.5, mul_(.2, square(C4))));
    log_info("keyboard keys: %s", KEYBOARD_KEYS);
    return play(fun, computer(&keys));
}
