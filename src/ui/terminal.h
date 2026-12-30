#ifndef CSYNTH_TERMINAL_H
#define CSYNTH_TERMINAL_H

#include <stdbool.h>
#include <stdio.h>

// Keep the B0 baud rate from shadowing the B0 note.
#pragma push_macro("B0")
#include <termios.h>
#pragma pop_macro("B0")

#define EXIT_KEY '\e' // ESC key

// Playback never waits for input. A reader explicitly opened during
// initialization gets first choice of the terminal.
typedef struct
{
    struct termios original;
    enum
    {
        TerminalPending,
        TerminalActive,
        TerminalSkipped
    } state;
} Terminal;

static inline bool terminal_open(Terminal *terminal, cc_t vtime, bool fallback)
{
    terminal->state = TerminalSkipped;
    if (tcgetattr(fileno(stdin), &terminal->original) != 0 || (fallback && !(terminal->original.c_lflag & ICANON)))
    {
        return false;
    }
    struct termios raw = terminal->original;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = vtime;
    if (tcsetattr(fileno(stdin), TCSANOW, &raw) != 0)
    {
        return false;
    }
    terminal->state = TerminalActive;
    return true;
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

static inline int terminal_poll(Terminal *terminal, int exit_key)
{
    // A fallback reader waits until the first tick, after all loops have
    // initialized. Leave redirected or already configured input alone.
    if (terminal->state == TerminalPending)
    {
        terminal_open(terminal, 0, true);
    }
    if (terminal->state != TerminalActive)
    {
        return 0;
    }
    int key = terminal_read(exit_key);
    return key == '\003' ? -1 : key; // Ctrl+C can arrive as a byte with ISIG off.
}

static inline void terminal_close(Terminal *terminal)
{
    if (terminal->state == TerminalActive)
    {
        tcsetattr(fileno(stdin), TCSANOW, &terminal->original);
        clearerr(stdin);
    }
    terminal->state = TerminalPending;
}

#endif // CSYNTH_TERMINAL_H
