#ifndef CSYNTH_ROOM_H
#define CSYNTH_ROOM_H

#include "../../gen/param.h"
#include "./studio.h"

/** @brief Left (false) or right (true) channel of a half-second studio impulse response. */
Func *room(bool right) { return studio_create(param(EvalParamPitchTick), right, 437); }

#endif // CSYNTH_ROOM_H
