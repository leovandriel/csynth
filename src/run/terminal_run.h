#ifndef CSYNTH_TERMINAL_RUN_H
#define CSYNTH_TERMINAL_RUN_H

#include "../event/keyboard_input.h"
#include "../ui/terminal.h"
#include "../util/error.h"
#include "../util/time.h"
#include "./interrupt_run.h"

typedef struct
{
    struct termios term;
    Keys *keys;
    int exit_key;
    double start;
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
        return error_type_message(csErrorInit, "Unable to configure terminal input");
    }
    run->start = time_sec();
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
    if (key > 0)
    {
        keyboard_input_send(run->keys, time_sec() - run->start, key);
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

RunLoop terminal_run_with(Keys *keys, int exit_key)
{
    TerminalRun *run = (TerminalRun *)malloc_(sizeof(TerminalRun));
    if (run != NULL)
    {
        run->keys = keys;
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
    return terminal_run_with(NULL, EXIT_KEY);
}

/** Read terminal presses into caller-owned keys. Leave redirected input alone. */
#define computer(__keys) (isatty(STDIN_FILENO) ? terminal_run_with((__keys), EXIT_KEY) : (RunLoop){0})

#endif // CSYNTH_TERMINAL_RUN_H
