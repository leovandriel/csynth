#ifndef CSYNTH_SNARE_H
#define CSYNTH_SNARE_H

#include "../../../envelope/envelopes.h"
#include "./wires.h"

/** @brief A simple burst of white noise. */
Func *snare(void)
{
    return decay_(0.05, mul_(0.25, white()));
}

/** A palm strike with the snare wires off. */
Func *snare_palm_touch(Func *touch)
{
    Func *head = damped_sine(decay_from_env_(.008, 242, 158), _(.055));
    Func *edge = damped_sine_(277, .024);
    Func *brush = damped_noise_band_(1290, .88, .019);
    return mul(touch, add(mul_(.53, head), mul_(.17, edge), mul_(.67, brush)));
}

Func *snare_palm_touch_(double touch) { return snare_palm_touch(_(touch)); }
Func *snare_palm(void) { return snare_palm_touch_(.7); }

// The head drops in pitch after the strike. A higher tone dies out sooner.
// A firmer touch (0 to 1) brings the wires forward in the mix.

/** @brief A high, tight snare with a short rattle. */
Func *snare_tight_create(Func *touch)
{
    Func *body = damped_sine(decay_from_env_(.009, 277, 209), _(.030));
    Func *ring = damped_sine_(365, .017);
    Func *head = add(body, mul_(.55, ring));
    Func *stick = damped_noise_band_(1860, 1.7, .007);
    Func *wires = decay_(.033, wires_(4600, .9, head));
    return mul(touch, add(mul_(.25, head), stick, mul(_(1.45), touch, wires)));
}

/** @brief A crisp snare with a bright attack. */
Func *snare_crisp_create(Func *touch)
{
    Func *body = damped_sine(decay_from_env_(.01, 258, 185), _(.042));
    Func *ring = damped_sine_(326, .026);
    Func *head = add(body, mul_(.6, ring));
    Func *stick = damped_noise_band_(1450, 1.4, .01);
    Func *wires = decay_(.058, wires_(3900, .9, head));
    return mul(touch, add(mul_(.21, head), mul_(.8, stick), mul(_(1.3), touch, wires)));
}

/** @brief A lower, deeper snare that rings longer. */
Func *snare_deep_create(Func *touch)
{
    Func *body = damped_sine(decay_from_env_(.01, 207, 152), _(.059));
    Func *ring = damped_sine_(260, .044);
    Func *head = add(body, mul_(.55, ring));
    Func *stick = damped_noise_band_(960, 2, .012);
    Func *wires = decay_(.083, wires_(3050, .92, head));
    return mul(touch, add(mul_(.2, head), mul_(1.07, stick), mul(_(1.2), touch, wires)));
}

Func *snare_tight_touch(Func *touch) { return snare_tight_create(touch); }
Func *snare_tight_touch_(double touch) { return snare_tight_touch(_(touch)); }
Func *snare_tight(void) { return snare_tight_touch_(.7); }

Func *snare_crisp_touch(Func *touch) { return snare_crisp_create(touch); }
Func *snare_crisp_touch_(double touch) { return snare_crisp_touch(_(touch)); }
Func *snare_crisp(void) { return snare_crisp_touch_(.7); }

Func *snare_deep_touch(Func *touch) { return snare_deep_create(touch); }
Func *snare_deep_touch_(double touch) { return snare_deep_touch(_(touch)); }
Func *snare_deep(void) { return snare_deep_touch_(.7); }

#endif // CSYNTH_SNARE_H
