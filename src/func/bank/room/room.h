#ifndef CSYNTH_ROOM_H
#define CSYNTH_ROOM_H

#include "../../effect/effects.h"
#include "../../gen/param.h"
#include "./studio.h"

/** @brief Left (false) or right (true) channel of a half-second studio impulse response. */
Func *room(bool right) { return studio_create(param(EvalParamPitchTick), right, 437); }

/** @brief Place a signal in the studio, including the direct sound. */
Func *in_room(bool right, Func *input) { return convolve_seconds(.5, room(right), input); }

#endif // CSYNTH_ROOM_H
