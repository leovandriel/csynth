#ifndef CSYNTH_TERMINAL_H
#define CSYNTH_TERMINAL_H

#include <signal.h>
#include <stdio.h>

// Keep the B0 baud rate from shadowing the B0 note.
#pragma push_macro("B0")
#include <termios.h>
#pragma pop_macro("B0")

#include "../core/def.h"

#define EXIT_KEY '\e' // ESC key

static volatile sig_atomic_t terminal_signal_global = 0;

bool terminal_configure(cc_t vtime, struct termios *original)
{
    if (tcgetattr(fileno(stdin), original) != 0)
    {
        return false;
    }
    struct termios raw = *original;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = vtime;
    return tcsetattr(fileno(stdin), TCSANOW, &raw) == 0;
}

struct termios terminal_setup(cc_t vtime)
{
    struct termios original = {0};
    terminal_configure(vtime, &original);
    return original;
}

void terminal_restore(struct termios term)
{
    tcsetattr(fileno(stdin), TCSANOW, &term);
}

void terminal_handler(__U int signal)
{
    terminal_signal_global = true;
}

int terminal_read_key(void)
{
    int key = getchar();
    if (key < 0)
    {
        return key;
    }
    if (key == '\033')
    {
        int second = getchar();
        if (second < 0)
        {
            return key;
        }
        key = (key << 8) + second;
        if (second == '[')
        {
            int third = getchar();
            if (third < 0)
            {
                return key;
            }
            key = (key << 8) + third;
        }
    }
    return key;
}

int terminal_read(int exit_key)
{
    int key = terminal_read_key();
    if (key == exit_key)
    {
        return -1;
    }
    if (key > 0)
    {
        return key;
    }
    if (ferror(stdin) != 0)
    {
        return -1;
    }
    clearerr(stdin);
    return 0;
}

bool terminal_signaled(void)
{
    return terminal_signal_global;
}

#endif // CSYNTH_TERMINAL_H
