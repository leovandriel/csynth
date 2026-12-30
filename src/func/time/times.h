#ifndef CSYNTH_TIMES_H
#define CSYNTH_TIMES_H

#include "../gen/const.h"
#include "../gen/param.h"
#include "../op/ops.h"
#include "./changed.h"
#include "./continuous.h"
#include "./delay.h"
#include "./let.h"
#include "./loop.h"
#include "./restart.h"
#include "./sample.h"
#include "./scale.h"
#include "./share.h"
#include "./swing.h"

/** Elapsed seconds on the chosen clock, starting at zero. */
Func *timer(EvalParam tick) { return sum(param(tick)); }

/** Scale one clock inside the input. A larger sustain stretches the sound. */
Func *pitch(Func *factor, Func *input) { return scale(EvalParamPitchTick, factor, input); }
Func *pitch_(double factor, Func *input) { return pitch(const_(factor), input); }
Func *tempo(Func *factor, Func *input) { return scale(EvalParamTempoTick, factor, input); }
Func *tempo_(double factor, Func *input) { return tempo(const_(factor), input); }
Func *sustain(Func *factor, Func *input) { return scale(EvalParamSustainTick, inv(factor), input); }
Func *sustain_(double factor, Func *input) { return sustain(const_(factor), input); }

/** Restart the input every duration in tempo seconds. */
Func *loop(Func *duration, Func *input) { return loop_create(dvd(param(EvalParamTempoTick), duration), input); }
Func *loop_(double duration, Func *input) { return loop(const_(duration), input); }

/** Wait in tempo seconds before advancing the input. A negative delay skips ahead. */
Func *delay(Func *duration, Func *input) { return delay_duration_create(param(EvalParamTempoTick), duration, input); }
Func *delay_(double duration, Func *input) { return duration == 0 ? input : delay(const_(duration), input); }

Func *skip(Func *duration, Func *input) { return delay(neg(duration), input); }
Func *skip_(double duration, Func *input) { return delay_(-duration, input); }

/** Let the input keep its place when the enclosing function resets. */
Func *continuous(Func *input) { return continuous_create(input); }

/** Evaluate inputs in order and return the last expression. */
#define let(...) (let_create(ARGS_FUNC(__VA_ARGS__)))

/** Run once per sampler frame, even when no one reads the result. */
Func *share(Func *input) { return share_create(input); }

/** Advance the input once per start and hold that value until reset. */
Func *sample(Func *input) { return sample_create(input); }

#endif // CSYNTH_TIMES_H
