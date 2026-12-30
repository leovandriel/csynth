//usr/bin/gcc "$0" -o bin/karplus_strong -Wall -Wextra -O3 -lm -lportaudio && ./bin/karplus_strong "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // strings keyboard
    func note = karplus_strong_(C4, .3);
    func fun = typing(&keys, note);
    log_info("keyboard keys: %s", KEYBOARD_KEYS);
    return play(fun, computer(&keys));
}
