//usr/bin/gcc "$0" -o bin/demo_viz -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/demo_viz "$@"; exit $?
#include "../../src/run/viz.h"
#include "../sketches/breakbeat.h"

int main(void)
{
    func bass = share(loop_(PHRASE, mul_(.55, bass_line(false))));
    func left = add(loop_(PHRASE, drums(false)), bass);
    func right = add(loop_(PHRASE, drums(true)), bass);
    return play_stereo(left, right, viz());
}
