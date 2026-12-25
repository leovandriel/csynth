//usr/bin/gcc "$0" -o bin/scale -Wall -Wextra -O3 -lm -lportaudio && ./bin/scale "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

int main(void)
{
    // A pitch clock running 1.5 times as fast adds a perfect fifth.
    func root = triangle(D3);
    func fifth = scale(EvalParamPitchTick, _(1.5), root);
    return play(mul_(.25, add(root, fifth)));
}
