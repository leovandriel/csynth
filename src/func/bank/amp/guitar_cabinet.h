#ifndef CSYNTH_GUITAR_CABINET_H
#define CSYNTH_GUITAR_CABINET_H

#include "../../filter/filters.h"

/** A guitar speaker voiced for a driven signal. Scoop the mids, bring out
 * the pick attack and roll off the high end. */
Func *guitar_cabinet(Func *input)
{
    Func *body = highpass_(148, .73, input);
    Func *scoop = peak_(1450, .85, .84, body);
    Func *presence = peak_(3100, 1.3, 1.21, scoop);
    return lowpass_(4100, .72, presence);
}

#endif // CSYNTH_GUITAR_CABINET_H
