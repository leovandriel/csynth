//usr/bin/gcc "$0" -o bin/record -Wall -Wextra -O3 -lm -lportaudio && ./bin/record "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // record the keyboard output
    func fun = typing(&keys, decay_(.3, sine(C4)));
    func recorded = record("output/record.wav", fun);
    return play(recorded, computer(&keys));
}
