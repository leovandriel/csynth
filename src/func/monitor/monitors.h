#ifndef CSYNTH_MONITORS_H
#define CSYNTH_MONITORS_H

#include "../op/ops.h"
#include "./dump.h"
#include "./fps.h"
#include "./label.h"
#include "./mem.h"
#include "./observe.h"
#include "./print.h"
#include "./record.h"

#define record_channels(_filename, _sample_rate, ...) (record_filename(_filename, _sample_rate, ARGS_FUNC(__VA_ARGS__)))
/** Record at the sampler's wall rate, even under pitch or tempo changes. */
Func *record(const char *filename, Func *input) { return record_channels(filename, 0, input); }
Func *record_(Func *input) { return record(DEFAULT_WAV_FILENAME, input); }
Func *record_stereo(const char *filename, Func *left, Func *right) { return record_channels(filename, 0, left, right); }
Func *record_stereo_(Func *left, Func *right) { return record_stereo(DEFAULT_WAV_FILENAME, left, right); }

/** @brief Shorthand for `dump_create` for 20 samples. */
Func *log20(Func *input) { return dump_create(20, 1, input); }
/** @brief Shorthand for `dump_create` for 1000 samples. */
Func *log1k(Func *input) { return dump_create(1000, 1, input); }
/** @brief Log ten samples, one every 100 ms. */
Func *log10sec(Func *input) { return dump_seconds(10, .1, input); }

/** @brief Shorthand for `print_create`. */
Func *print(const char *text, Func *input) { return print_create(text, input); }

Func *fps(const char *label, Func *input) { return fps_create(label, input); }
Func *mem(Func *input) { return mem_create(input); }

#endif // CSYNTH_MONITORS_H
