//usr/bin/gcc "$0" -o bin/mute -Wall -Wextra -O3 -lm -lportaudio && ./bin/mute "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/terminal_run.h"

int main(void)
{
    Keys keys = {0};
    // press space to mute note
    func note = mute(&keys, ' ', sine(C4));
    return play(note, computer(&keys));
}
