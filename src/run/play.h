#ifndef CSYNTH_PLAY_H
#define CSYNTH_PLAY_H

#include "./interrupt_run.h"
#include "./player_run.h"
#include "./sleep_run.h"
#include "./time_run.h"

#define PLAY_SLEEP_DURATION 0.01

/** @brief Play until Ctrl+C or until an optional run loop stops. */
#define play(__input, ...) run_loop(player_run(__input), interrupt_run(), sleep_run(PLAY_SLEEP_DURATION), __VA_ARGS__)
#define play_stereo(__left, __right, ...) run_loop(player_run(__left, __right), interrupt_run(), sleep_run(PLAY_SLEEP_DURATION), __VA_ARGS__)

/** @brief Play one function per output channel. */
csError play_channels(size_t count, Func **channels) { return run_loop(player_run_channels(count, channels), interrupt_run(), sleep_run(PLAY_SLEEP_DURATION)); }
#define play_multi(...) play_channels(ARGS_FUNC(__VA_ARGS__))

/** @brief Play for a given duration in seconds. */
csError play_time(double duration, Func *input) { return play(input, time_run(duration)); }
csError play_time_stereo(double duration, Func *left, Func *right) { return play_stereo(left, right, time_run(duration)); }

#endif // CSYNTH_PLAY_H
