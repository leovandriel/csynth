#ifndef CSYNTH_TERMINAL_RUN_H
#define CSYNTH_TERMINAL_RUN_H

#include "../ui/terminal.h"
#include "../util/error.h"
#include "../util/time.h"
#include "./interrupt_run.h"

typedef struct
{
    struct termios term;
    int exit_key;
} TerminalRun;

csError terminal_run_init(void *context)
{
    TerminalRun *run = (TerminalRun *)context;
    csError error = interrupt_run_init(NULL);
    if (error != csErrorNone)
    {
        return error;
    }
    if (!terminal_configure(1, &run->term))
    {
        interrupt_run_free(NULL);
        return csErrorInit;
    }
    return csErrorNone;
}

csRunOrError terminal_run_tick(void *context)
{
    TerminalRun *run = (TerminalRun *)context;
    if (interrupt_run_requested)
    {
        return (csRunOrError){.run = csBreak};
    }
    int key = terminal_read(run->exit_key);
    if (key < 0)
    {
        return (csRunOrError){.run = csBreak};
    }
    double time = time_sec();
    if (key > 0)
    {
        control_event_broadcast_keyboard(time, key);
    }
    return (csRunOrError){.run = csContinue};
}

void terminal_run_free(void *context)
{
    TerminalRun *run = (TerminalRun *)context;
    terminal_restore(run->term);
    clearerr(stdin);
    interrupt_run_free(NULL);
}

RunLoop terminal_run_with(int exit_key)
{
    TerminalRun *run = (TerminalRun *)malloc_(sizeof(TerminalRun));
    if (run != NULL)
    {
        run->exit_key = exit_key;
    }
    return (RunLoop){
        .init = terminal_run_init,
        .tick = terminal_run_tick,
        .free = terminal_run_free,
        .context = run,
        .manage_context = true,
    };
}

RunLoop terminal_run(void)
{
    return terminal_run_with(EXIT_KEY);
}

#endif // CSYNTH_TERMINAL_RUN_H
