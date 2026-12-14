//usr/bin/gcc "$0" -o bin/neg -Wall -Wextra -O3 -lm -lportaudio && ./bin/neg "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // Invert the low voice to cancel it, leaving just the high one.
    func low = sine(C4);
    func pair = add(low, sine(G4));
    return play(mul_(.25, seq_loop_(1, pair, add(pair, neg(low)))));
}
