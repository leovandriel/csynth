#ifndef CSYNTH_WIRES_H
#define CSYNTH_WIRES_H

#include "../../../filter/filters.h"
#include "../../../gen/gens.h"

/** @brief Snare wires rattling against a drumhead. The head modulates the force of each contact. */
Func *wires_create(Func *rate, Func *frequency, Func *qfactor, Func *head)
{
    Func *contacts = bandpass(frequency, qfactor, crack(rate));
    Func *pressure = add_(1, mul_(.6, head));
    return mul(pressure, contacts);
}

/** @brief A dense rattle with fixed center frequency and resonance. */
Func *wires_(double frequency, double qfactor, Func *head)
{
    return wires_create(_(15000), _(frequency), _(qfactor), head);
}

#endif // CSYNTH_WIRES_H
