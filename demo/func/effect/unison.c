//usr/bin/gcc "$0" -o bin/unison -Wall -Wextra -O3 -lm -lportaudio && ./bin/unison "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // unison saw wave keyboard, with 10 voices and 1% detune
    func note = decay_(.5, unison_(10, .01, saw(C4)));
    func fun = typing(&keys, note);
    return play(fun, computer(&keys));
}
