//usr/bin/gcc "$0" -o bin/inspect_terminal -Wall -Wextra -O3 && ./bin/inspect_terminal "$@"; exit $?
#include <signal.h>
#include <unistd.h>

#include "../../src/ui/terminal.h"

static volatile sig_atomic_t stopped;

static void stop_inspection(int signum)
{
    (void)signum;
    stopped = 1;
}

void print_key(int key)
{
    for (int i = 0; i < 4; i++)
    {
        int chr = key >> (24 - i * 8) & 0xFF;
        if (chr >= ' ' && chr <= '~')
        {
            printf("%c", chr);
        }
        else if (chr != '\0')
        {
            printf("\\%03o", chr);
        }
    }
}

int main(void)
{
    printf("Press key to print key code. Ctrl+C to exit\n");
    Terminal terminal = {0};
    signal(SIGINT, stop_inspection);
    bool interactive = isatty(STDIN_FILENO);
    if (interactive && !terminal_open(&terminal, 1, false))
    {
        return 1;
    }
    while (!stopped)
    {
        int key = terminal_read_key();
        if (key > 0)
        {
            printf("%8d \"", key);
            print_key(key);
            printf("\"\n");
        }
        else if (!interactive || ferror(stdin))
        {
            break;
        }
        else
        {
            clearerr(stdin);
        }
    }
    terminal_close(&terminal);
    return 0;
}
