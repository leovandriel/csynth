//usr/bin/gcc "$0" -o bin/tone -Wall -Wextra -O3 -lm -lportaudio && ./bin/tone "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

int main(void)
{
    func tone = sine(A4);
    return play(tone);
}
