//usr/bin/gcc "$0" -o bin/observe -Wall -Wextra -O3 -lm && ./bin/observe "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/io/sampler.h"

int main(void)
{
    // Inspect the first millisecond of a tone without opening an audio device.
    static Trace tone;
    Sampler *s = sampler_create(SAMPLE_RATE, ARGS_FUNC(observe(&tone, sine(A4))));
    if (!s)
    {
        func_free();
        return 1;
    }
    for (int i = 0; i < SAMPLE_RATE / 1000; i++)
    {
        sampler_next(s);
    }
    TracePoint p;
    while (trace_read(&tone, &p))
    {
        printf("%.6f % .4f\n", p.time, p.value);
    }
    sampler_free(s);
    func_free();
}
