//usr/bin/gcc "$0" -o bin/triangle -Wall -Wextra -O3 -lm -lportaudio && ./bin/triangle "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // triangle wave keyboard
    func fun = typing(&keys, decay_(.5, mul_(.5, triangle(C4))));
    log_info("keyboard keys: %s", KEYBOARD_KEYS);
    return play(fun, computer(&keys));
}
