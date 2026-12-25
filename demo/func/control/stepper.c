//usr/bin/gcc "$0" -o bin/stepper -Wall -Wextra -O3 -lm -lportaudio && ./bin/stepper "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play_keyboard.h"

int main(void)
{
    // press space, followed by up/down to change frequency by 10 Hz
    func note = sine(stepper(' ', C4_, 10));
    return play_keyboard(note);
}
