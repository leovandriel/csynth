#ifndef CSYNTH_DYNAMIC_EQ_H
#define CSYNTH_DYNAMIC_EQ_H

#include "../filter/filters.h"

// Average power over 15 ms. Cut 0.85 dB per dB above threshold, up to
// max_cut_db. Halve the exponent to convert a power ratio to amplitude.
static Func *dynamic_eq_cut(double threshold_db, double max_cut_db, Func *power)
{
    Func *level = lag_(.015, .015, power);
    Func *ratio = max_(1, mul_(pow(10, -threshold_db / 10), level));
    Func *gain = max_(pow(10, -fmax(0, max_cut_db) / 20), pow_op(ratio, _(-.85 / 2)));
    return lag_(.025, .085, sub(ONE, gain));
}

/** Reduce a band when it gets loud. Threshold is in dB relative to unit
 * RMS and max_cut_db is a positive depth. */
Func *dynamic_eq_(double hz, double q, double threshold_db, double max_cut_db, Func *input)
{
    Func *band = bandpass_(hz, q, input);
    Func *cut = dynamic_eq_cut(threshold_db, max_cut_db, sq(band));
    return let(input, band, sub(input, mul(cut, band)));
}

/** Replace the two channel functions in place. Both use the same cut,
 * driven by their average band power so opposite polarities cannot cancel.
 * The linked inputs run on the sampler clock. Put loops and delays inside. */
void dynamic_eq_stereo_(double hz, double q, double threshold_db, double max_cut_db, Func *stereo[2])
{
    Func *band[2];
    for (int c = 0; c < 2; c++)
    {
        stereo[c] = share(stereo[c]);
        band[c] = share(bandpass_(hz, q, stereo[c]));
    }
    Func *power = avg(sq(band[0]), sq(band[1]));
    Func *cut = share(dynamic_eq_cut(threshold_db, max_cut_db, power));
    for (int c = 0; c < 2; c++)
    {
        stereo[c] = sub(stereo[c], mul(cut, band[c]));
    }
}

#endif // CSYNTH_DYNAMIC_EQ_H
