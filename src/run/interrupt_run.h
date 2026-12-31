#ifndef CSYNTH_INTERRUPT_RUN_H
#define CSYNTH_INTERRUPT_RUN_H

#include <signal.h>

#include "./run.h"

// SIGINT is process-wide. Playback and terminal input can share one handler.
static volatile sig_atomic_t interrupt_run_requested;
static struct sigaction interrupt_run_previous;
static size_t interrupt_run_users;

static void interrupt_run_handler(CS_UNUSED int signal)
{
    interrupt_run_requested = 1;
}

static csError interrupt_run_init(CS_UNUSED void *context)
{
    if (interrupt_run_users == 0)
    {
        struct sigaction action = {.sa_handler = interrupt_run_handler};
        sigemptyset(&action.sa_mask);
        interrupt_run_requested = 0;
        if (sigaction(SIGINT, &action, &interrupt_run_previous) != 0)
        {
            return error_type_message(csErrorInit, "Unable to install interrupt handler");
        }
    }
    interrupt_run_users++;
    return csErrorNone;
}

static csRunOrError interrupt_run_tick(CS_UNUSED void *context)
{
    return (csRunOrError){.run = interrupt_run_requested ? csBreak : csContinue};
}

static void interrupt_run_free(CS_UNUSED void *context)
{
    if (--interrupt_run_users == 0)
    {
        sigaction(SIGINT, &interrupt_run_previous, NULL);
    }
}

/** @brief Stop the loop on Ctrl+C so normal cleanup runs outside the signal handler. */
RunLoop interrupt_run(void)
{
    return (RunLoop){
        .init = interrupt_run_init,
        .tick = interrupt_run_tick,
        .free = interrupt_run_free,
    };
}

#endif // CSYNTH_INTERRUPT_RUN_H
