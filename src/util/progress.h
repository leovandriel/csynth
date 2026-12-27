#ifndef CSYNTH_PROGRESS_H
#define CSYNTH_PROGRESS_H

#include <stdio.h>
#include <unistd.h>

#include "./time.h"

typedef struct
{
    const char *label;
    size_t frames;
    int percent;
    double next;
} Progress;

Progress progress_begin(const char *label, size_t frames)
{
    // Keep short skips and redirected output quiet.
    return (Progress){.label = frames && isatty(STDERR_FILENO) ? label : NULL,
                      .frames = frames,
                      .percent = -1,
                      .next = time_sec() + .15};
}

void progress_update(Progress *progress, size_t frame)
{
    // Only check the clock once per block, outside live playback.
    if (!progress->label || frame % 1024)
    {
        return;
    }
    double now = time_sec();
    if (now < progress->next)
    {
        return;
    }
    progress->next = now + .1;
    int percent = (int)(100.0 * (double)frame / (double)progress->frames);
    if (percent != progress->percent)
    {
        fprintf(stderr, "\r%s %3d%%", progress->label, percent);
        fflush(stderr);
        progress->percent = percent;
    }
}

void progress_finish(const Progress *progress)
{
    if (progress->percent >= 0)
    {
        fprintf(stderr, "\r%s 100%%\r\e[K", progress->label);
        fflush(stderr);
    }
}

#endif // CSYNTH_PROGRESS_H
