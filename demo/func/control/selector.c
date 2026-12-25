//usr/bin/gcc "$0" -o bin/selector -Wall -Wextra -O3 -lm -lportaudio && ./bin/selector "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play_keyboard.h"

int main(void)
{
    // Press space to cycle through three waveforms at the same pitch.
    func voice = selector(' ', sine(A3), triangle(A3), saw(A3));
    return play_keyboard(mul_(.3, voice));
}
