#ifndef CSYNTH_REPORT_H
#define CSYNTH_REPORT_H

#include <math.h>
#include <stdio.h>

#include "../util/time.h"
#include "../util/trace.h"
#include "./run.h"

typedef struct
{
    FILE *stream;
    Trace *trace;
    const char *name;
    double next, latest, last;
} Report;

static csError report_init(void *context)
{
    Report *report = context;
    return report->trace && report->name ? csErrorNone : error_type(csErrorInvalidArgument);
}

static csRunOrError report_tick(void *context)
{
    Report *report = context;
    // Drain on every tick, even between prints. Sparse updates stay pending.
    TracePoint p;
    for (size_t n = 0; n < TRACE_CAPACITY && trace_read(report->trace, &p); n++)
    {
        if (isfinite(p.value))
        {
            report->latest = p.value;
        }
    }
    double now = time_sec();
    if (now >= report->next && isfinite(report->latest) && report->latest != report->last)
    {
        fprintf(report->stream, "%s %.8g\n", report->name, report->latest);
        report->last = report->latest;
        report->next = now + .1;
    }
    return (csRunOrError){.run = csContinue};
}

/** Read one trace and print changes at up to 10 Hz. */
RunLoop report_run(FILE *stream, Trace *trace, const char *name)
{
    Report *report = malloc_(sizeof(Report));
    if (report)
    {
        *report = (Report){.stream = stream ? stream : stderr, .trace = trace, .name = name, .latest = NAN, .last = NAN};
    }
    return (RunLoop){.init = report_init, .tick = report_tick, .context = report, .manage_context = true};
}

#endif // CSYNTH_REPORT_H
