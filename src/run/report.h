#ifndef CSYNTH_REPORT_H
#define CSYNTH_REPORT_H

#include "../io/trace_buffer.h"
#include "../util/time.h"
#include "./run.h"

typedef struct
{
    TraceInstance *signal;
    size_t index;
    double last;
} ReportLine;

typedef struct
{
    FILE *stream;
    double next;
    size_t count;
    ReportLine *lines;
} Report;

// Playback has built the generators by the time the reader starts.
static csError report_init(void *context)
{
    Report *report = context;
    size_t count = 0;
    for (LabelTrack *t = trace_buffer_list; t; t = t->next)
    {
        for (TraceInstance *v = t->instances; v; v = v->next)
        {
            count++;
        }
    }
    if (!count)
    {
        return csErrorNone;
    }
    report->lines = calloc_(count, sizeof(ReportLine));
    if (!report->lines)
    {
        return csErrorMemoryAlloc;
    }
    for (LabelTrack *t = trace_buffer_list; t; t = t->next)
    {
        size_t index = 0;
        for (TraceInstance *v = t->instances; v; v = v->next)
        {
            report->lines[report->count++] = (ReportLine){v, index++, NAN};
        }
    }
    return csErrorNone;
}

static csRunOrError report_tick(void *context)
{
    Report *report = context;
    double now = time_sec();
    if (now >= report->next)
    {
        report->next = now + .1;
        for (size_t i = 0; i < report->count; i++)
        {
            ReportLine *line = &report->lines[i];
            double value = atomic_load_explicit(&line->signal->latest, memory_order_relaxed);
            if (isfinite(value) && value != line->last)
            {
                line->last = value;
                fprintf(report->stream, "%s", line->signal->track->label);
                if (line->index)
                {
                    fprintf(report->stream, "[%zu]", line->index);
                }
                fprintf(report->stream, " %.8g\n", value);
            }
        }
    }
    return (csRunOrError){.run = csContinue};
}

static void report_free(void *context) { free_(((Report *)context)->lines); }

/** Print changed label values at up to 10 Hz on the run loop. */
RunLoop report_run(FILE *stream)
{
    Report *report = calloc_(1, sizeof(Report));
    if (report)
    {
        report->stream = stream ? stream : stderr;
    }
    return (RunLoop){.init = report_init, .tick = report_tick, .free = report_free, .context = report, .manage_context = true};
}

#endif // CSYNTH_REPORT_H
