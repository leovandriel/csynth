#ifndef CSYNTH_ELECTRIC_STRING_H
#define CSYNTH_ELECTRIC_STRING_H

#include "../../envelope/envelopes.h"
#include "../../gen/partials.h"

// Fixed 1 / pow(n, 1.10) rolloff. Moving the pickup only changes the nodes.
static const double electric_string_rolloff[] = {
    1,
    0.466516495768404,
    0.298652819946921,
    0.217637640824031,
    0.170267984504157,
    0.139326467012989,
    0.117595893427578,
    0.101531549544529,
    0.0891935068622478,
    0.0794328234724281,
    0.0715266765633429,
    0.0649980951586919,
};
#define ELECTRIC_STRING_PARTIALS ARRAY_SIZE(electric_string_rolloff)

static void electric_string_shape(size_t count, Partial *parts, size_t control_count, const double *values)
{
    if (control_count != 2 || count > ELECTRIC_STRING_PARTIALS)
    {
        return;
    }
    double pluck = values[0], pickup = values[1];
    for (size_t i = 0; i < count; i++)
    {
        double n = (double)(i + 1);
        // A node at either the pluck or the pickup silences this partial.
        double weight = math_sin_turns(.5 * n * pluck) * math_sin_turns(.5 * n * pickup);
        // Higher partials start quieter, fade faster and ring slightly sharp.
        parts[i] = (Partial){
            .ratio = n + .00012 * n * n * n / (2 * PI),
            .gain = weight * electric_string_rolloff[i],
            .decay = .51 + .054 * n * n,
        };
    }
}

/** Pluck and pickup positions are fractions of the string length from the bridge. */
Func *electric_string_at(Func *frequency, Func *pluck, Func *pickup)
{
    Func *string = partials_at(frequency, ELECTRIC_STRING_PARTIALS, electric_string_shape, pluck, pickup);
    return fade_in_(.002, mul_(.5, string));
}

Func *electric_string_at_(Func *frequency, double pluck, double pickup) { return electric_string_at(frequency, _(pluck), _(pickup)); }
Func *electric_string(Func *frequency) { return electric_string_at_(frequency, .192, .147); }

#endif // CSYNTH_ELECTRIC_STRING_H
