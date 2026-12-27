//usr/bin/gcc "$0" -o bin/scope -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/scope "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/viz.h"

int main(void)
{
    func fm = sine(kr_range(C4, C5, sine_(0.1)));
    func tone = label("fm", fm);
    return play(tone, viz(scope(tone)));
}
