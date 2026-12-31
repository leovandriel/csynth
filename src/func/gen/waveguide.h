#ifndef CSYNTH_WAVEGUIDE_H
#define CSYNTH_WAVEGUIDE_H

#include <math.h>

#include "../../core/func.h"
#include "../../core/gen.h"
#include "../../util/math.h"

// Fold the two travelling waves into one periodic loop. A half turn spans the string.
#define WAVEGUIDE_SIZE 128

typedef struct
{
    double wave[WAVEGUIDE_SIZE];
    double phase;
    // Loss rates per second, applied once per round trip.
    double loss, damping;
    // Pickup gains and half the spacing of the velocity difference, in turns.
    double displacement, velocity, spacing;
} Waveguide;

/** Add a triangular displacement to a ringing string. Position is measured
 * from the bridge as a fraction of the current vibrating length (0 to 1).
 * A second pluck adds to the travelling waves already present. */
void waveguide_excite(Waveguide *s, double position, double strength)
{
    if (!(position > 0 && position < 1))
    {
        return;
    }
    for (int i = 0; i < WAVEGUIDE_SIZE; i++)
    {
        double x = 2. * i / WAVEGUIDE_SIZE - 2 * s->phase;
        if (x < 0)
        {
            x += 2;
        }
        double r = x <= 1 ? x : 2 - x;
        s->wave[i] += (x <= 1 ? .5 : -.5) * strength * fmin(r / position, (1 - r) / (1 - position));
    }
}

static double waveguide_read(const Waveguide *s, double x)
{
    x = (x - floor(x)) * WAVEGUIDE_SIZE;
    int i = (int)x;
    return math_lerp(s->wave[i % WAVEGUIDE_SIZE], s->wave[(i + 1) % WAVEGUIDE_SIZE], x - i);
}

/** Advance by tick cycles and sample at pickup (fraction from bridge).
 * Both endpoints are silent while the string keeps vibrating.
 * Frequency in Hz sets the loss per round trip. Keep pickup fixed for a
 * bend, or move it with the speaking length when changing frets. */
double waveguide_next(Waveguide *s, double frequency, double tick, double pickup)
{
    if (!(frequency > 0 && tick > 0 && tick < .5))
    {
        return 0;
    }
    s->phase += tick;
    if (s->phase >= 1)
    {
        s->phase -= 1;
        // Once per round trip, apply loss and damp upper partials first.
        double d = fmin(s->damping / frequency, .43);
        double gain = exp(-s->loss / frequency);
        double first = s->wave[0], prev = s->wave[WAVEGUIDE_SIZE - 1];
        for (int i = 0; i < WAVEGUIDE_SIZE; i++)
        {
            double next = i + 1 < WAVEGUIDE_SIZE ? s->wave[i + 1] : first;
            double current = s->wave[i];
            s->wave[i] = gain * ((1 - 2 * d) * current + d * (next + prev));
            prev = current;
        }
    }
    if (!(pickup > 0 && pickup < 1))
    {
        return 0;
    }
    double x = .5 * pickup, p = s->phase, h = s->spacing;
    double displacement = waveguide_read(s, p + x) - waveguide_read(s, p - x);
    if (h == 0 || s->velocity == 0)
    {
        return s->displacement * displacement;
    }
    double velocity = (waveguide_read(s, p + x + h) - waveguide_read(s, p - x + h) - waveguide_read(s, p + x - h) + waveguide_read(s, p - x - h)) / (4 * M_PI * h);
    return s->displacement * displacement + s->velocity * velocity;
}

static double waveguide_eval(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    double frequency = gen_eval(args[0], eval);
    double tick = frequency * gen_eval(args[1], eval);
    return waveguide_next(context, frequency, tick, gen_eval(args[2], eval));
}

/** Read frequency, seconds per sample and pickup position at audio rate.
 * Each voice starts and resets with its own copy of the prepared wave. */
Func *waveguide_create(Func *frequency, Func *tick, Func *pickup, Waveguide *initial)
{
    return func_create(NULL, waveguide_eval, NULL, NULL, sizeof(Waveguide), initial, FuncFlagNone, frequency, tick, pickup);
}

#endif // CSYNTH_WAVEGUIDE_H
