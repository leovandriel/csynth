#ifndef CSYNTH_PLAY_KEYBOARD_H
#define CSYNTH_PLAY_KEYBOARD_H

#include <unistd.h>

#include "./play.h"
#include "./terminal_run.h"

/** @brief Play with terminal keys until Esc or Ctrl+C. Leave redirected input alone. */
csError play_keyboard(Func *input)
{
    return isatty(STDIN_FILENO) ? run_loop(player_run(input), terminal_run()) : play(input);
}

csError play_keyboard_stereo(Func *left, Func *right)
{
    return isatty(STDIN_FILENO) ? run_loop(player_run(left, right), terminal_run()) : play_stereo(left, right);
}

#endif // CSYNTH_PLAY_KEYBOARD_H
