#ifndef CSYNTH_TIME_H
#define CSYNTH_TIME_H

#include <limits.h>
#include <time.h>

double time_sec(void)
{
    struct timespec spec;
    timespec_get(&spec, TIME_UTC);
    return (double)spec.tv_sec + (double)spec.tv_nsec * 1e-9;
}

void time_sleep(double seconds)
{
    if (!(seconds > 0 && seconds <= INT_MAX))
    {
        return;
    }
    time_t whole = (time_t)seconds;
    struct timespec req = {whole, (long)((seconds - (double)whole) * 1e9)};
    nanosleep(&req, NULL);
}

#endif // CSYNTH_TIME_H
