//usr/bin/gcc "$0" -o bin/keys -Wall -Wextra -O3 -lm -lportaudio && ./bin/keys "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    func bell = decay_(.5, sine(A4));
    return play(tap(&keys, ' ', bell), computer(&keys));
}
