#ifndef CSYNTH_TERMINAL_RUN_H
#define CSYNTH_TERMINAL_RUN_H

#include "../event/keyboard_input.h"
#include "../io/key_list.h"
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
    const char *filename;
    FILE *recording;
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
    if (run->filename)
    {
        run->recording = fopen_(run->filename, "w");
        if (!run->recording)
        {
            terminal_restore(run->term);
            interrupt_run_free(NULL);
            return error_type_message(csErrorFileOpen, "Unable to open file: %s", run->filename);
        }
    }
    run->start = time_sec();
    return csErrorNone;
}

static csError terminal_run_press(TerminalRun *run, double time, int key)
{
    if (keyboard_input_send(run->keys, time, key) && run->recording)
    {
        return keyboard_event_write(run->recording, (KeyboardEvent){.key = key, .time = time});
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
    if (key > 0)
    {
        return (csRunOrError){.error = terminal_run_press(run, time_sec() - run->start, key)};
    }
    return (csRunOrError){.run = csContinue};
}

void terminal_run_free(void *context)
{
    TerminalRun *run = (TerminalRun *)context;
    terminal_restore(run->term);
    if (run->recording && fclose_(run->recording) == EOF)
    {
        error_catch(csErrorFileClose);
    }
    clearerr(stdin);
    interrupt_run_free(NULL);
}

RunLoop terminal_run_with(Keys *keys, int exit_key, const char *filename)
{
    TerminalRun *run = (TerminalRun *)malloc_(sizeof(TerminalRun));
    if (run != NULL)
    {
        *run = (TerminalRun){.keys = keys, .exit_key = exit_key, .filename = filename};
    }
    return (RunLoop){
        .init = terminal_run_init,
        .tick = terminal_run_tick,
        .free = terminal_run_free,
        .context = run,
        .manage_context = true,
    };
}

/** Read terminal presses into caller-owned keys. Leave redirected input alone. */
static inline RunLoop computer_record(Keys *keys, const char *filename)
{
    return isatty(STDIN_FILENO) ? terminal_run_with(keys, EXIT_KEY, filename) : (RunLoop){0};
}

static inline RunLoop computer(Keys *keys) { return computer_record(keys, NULL); }

#endif // CSYNTH_TERMINAL_RUN_H
