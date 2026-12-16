#ifndef CSYNTH_PLUCK_H
#define CSYNTH_PLUCK_H

#include "../../op/ops.h"

/**
 * @brief Signed strength of harmonic n relative to the fundamental (n = 1).
 *
 * Position is the fraction of the string length from the bridge, strictly
 * between 0 and 1. Plucking at a node leaves that harmonic silent.
 */
Func *pluck_weight(int n, Func *position)
{
    Func *angle = mul_(M_PI, position);
    return dvd(sin_op(mul_(n, angle)), mul_(n, sin_op(angle)));
}

/** @brief Harmonic weight at a fixed plucking position. */
Func *pluck_weight_(int n, double position)
{
    return pluck_weight(n, _(position));
}

#endif // CSYNTH_PLUCK_H
