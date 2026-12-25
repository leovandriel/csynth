#ifndef CSYNTH_COMPS_H
#define CSYNTH_COMPS_H

#include "../gen/param.h"
#include "../op/ops.h"
#include "./accents.h"
#include "./choose.h"
#include "./cycle.h"
#include "./pattern.h"
#include "./seq.h"

/** @brief Advance through the inputs each time the sound restarts. */
#define cycle(...) (cycle_create(ARGS_FUNC(__VA_ARGS__)))

/** @brief Hold one random input until reset. Each generator has its own repeatable sequence. */
#define choose_seed(__seed, ...) (choose_create(__seed, ARGS_FUNC(__VA_ARGS__)))
#define choose(...) choose_seed(0, __VA_ARGS__)

#define seq_abs(...) (seq_abs_create(ARGS_FUNC(param(EvalParamTempoTick), __VA_ARGS__)))
#define seq_rel(...) (seq_rel_create(ARGS_FUNC(param(EvalParamTempoTick), __VA_ARGS__)))

/** Advance after a continuous quiet interval in sustain time. */
#define seq_silence(__duration, __threshold, ...) seq_silence_create(__threshold, ARGS_FUNC(dvd(param(EvalParamSustainTick), __duration), __VA_ARGS__))
#define seq_silence_(__duration, __threshold, ...) seq_silence(const_(__duration), __threshold, __VA_ARGS__)
/** One millisecond below -60 dB. */
#define seq_seq(...) seq_silence_(.001, .001, __VA_ARGS__)

#define seq_fix(__duration, ...) (seq_fix_create(ARGS_FUNC(dvd(param(EvalParamTempoTick), __duration), __VA_ARGS__)))
#define seq_fix_(__duration, ...) (seq_fix(const_(__duration), __VA_ARGS__))
#define seq_loop(__duration, ...) (loop(mul_(ARGS_COUNT(Func *, __VA_ARGS__), __duration), seq_fix(__duration, __VA_ARGS__)))
#define seq_loop_(__duration, ...) (seq_loop(const_(__duration), __VA_ARGS__))

/** @brief Play a pattern of touch values, with one character per step. */
Func *accents(const char *steps, Func *duration, accents_voice voice) { return accents_create(steps, dvd(param(EvalParamTempoTick), duration), voice); }
Func *accents_(const char *steps, double duration, accents_voice voice) { return accents(steps, const_(duration), voice); }

/** @brief Shorthand for `pattern_create`. */
Func *pattern(const char *string, Func *duration, Func *timing, Func *input) { return pattern_create(string, dvd(param(EvalParamTempoTick), duration), timing, input); }
/** @brief Shorthand for `pattern_create` with double arguments. */
Func *pattern_(const char *string, double duration, double timing, Func *input) { return pattern(string, const_(duration), const_(timing), input); }

#endif // CSYNTH_COMPS_H
