//usr/bin/gcc "$0" -o bin/wrap -Wall -Wextra -O3 -lm -lportaudio && ./bin/wrap "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

static double quantize(double input, void *context)
{
    double steps = *(double *)context;
    return round(input * steps) / steps;
}

int main(void)
{
    // Quantize the amplitude into steps. Try 4, 16, then 64.
    double steps = 4;
    func tone = wrap(quantize, sine(A3), &steps);
    return play(mul_(.35, tone));
}
