#ifndef CSYNTH_EXAMPLE_REPORT_H
#define CSYNTH_EXAMPLE_REPORT_H

#include <stdio.h>

#include "../../../src/core/def.h"
#include "../../../src/event/state_event.h"

// These examples each run in their own process with one state listener.
static void report_value(StateEvent *event, __U void *context)
{
    if (event->key_type != StateEventKeyTypeLabel)
    {
        return;
    }
    const char *label = event->key;
    if (event->value_type == StateEventValueTypeDouble)
    {
        fprintf(stderr, "%s %.2f\n", label, *(const double *)event->value);
    }
    else if (event->value_type == StateEventValueTypeSize)
    {
        fprintf(stderr, "%s %zu bytes\n", label, *(const size_t *)event->value);
    }
}

static void report_values(void)
{
    static StateEventContext listener = {.handle_event = report_value};
    state_event_add(&listener);
}

#endif // CSYNTH_EXAMPLE_REPORT_H
