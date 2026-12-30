//usr/bin/gcc "$0" -o bin/values -Wall -Wextra -O3 -lm -lSDL2 && ./bin/values "$@"; exit $?
#include "../../src/run/interrupt_run.h"
#include "../../src/run/sleep_run.h"
#include "../../src/run/viz.h"

typedef struct
{
    Trace wave, bursts;
    size_t sample;
} Values;

static csRunOrError feed(void *context)
{
    Values *v = context;
    // Produce ten milliseconds of values on our own clock.
    for (int i = 0; i < 10; i++)
    {
        double t = (double)v->sample++ / 1000.;
        double value = sin(9 * t);
        trace_write(&v->wave, t, value);
        if (fmod(t, 1) < .45)
        {
            trace_write(&v->bursts, t, value);
        }
    }
    return (csRunOrError){.run = csContinue};
}

int main(void)
{
    Values v = {0};
    RunLoop input = {.tick = feed, .context = &v};
    return run_loop(input, viz(plot(&v.wave, "wave"), plot(&v.bursts, "bursts")), interrupt_run(), sleep_run(.01));
}
