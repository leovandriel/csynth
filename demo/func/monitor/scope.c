//usr/bin/gcc "$0" -o bin/scope -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/scope "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/viz.h"

int main(void)
{
    static Trace tone;
    func fm = sine(kr_range(C4, C5, sine_(0.1)));
    return play(observe(&tone, fm), viz(scope(&tone, "fm")));
}
