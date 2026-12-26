#ifndef CSYNTH_STRING_WAVEGUIDE_H
#define CSYNTH_STRING_WAVEGUIDE_H

#include <math.h>

#include "../../../util/math.h"
#include "../../gen/param.h"
#include "../../op/ops.h"

// Fold the two travelling waves into one periodic loop. A half turn spans the string.
enum
{
    STRING_WAVEGUIDE_SIZE = 128
};
typedef struct
{
    double wave[STRING_WAVEGUIDE_SIZE];
    double phase;
} StringWaveguide;

/** Add a triangular displacement to a ringing string. Position is measured
 * from the bridge as a fraction of the current vibrating length (0 to 1).
 * Start with a zero-initialized StringWaveguide for a fresh pluck. */
void string_waveguide_excite(StringWaveguide *s, double position, double strength)
{
    if (!(position > 0 && position < 1))
        return;
    for (int i = 0; i < STRING_WAVEGUIDE_SIZE; i++)
    {
        double x = 2. * i / STRING_WAVEGUIDE_SIZE - 2 * s->phase;
        if (x < 0)
            x += 2;
        double r = x <= 1 ? x : 2 - x;
        s->wave[i] += (x <= 1 ? .5 : -.5) * strength * fmin(r / position, (1 - r) / (1 - position));
    }
}

static double string_waveguide_read(const StringWaveguide *s, double x)
{
    x = (x - floor(x)) * STRING_WAVEGUIDE_SIZE;
    int i = (int)x;
    return math_lerp(s->wave[i % STRING_WAVEGUIDE_SIZE], s->wave[(i + 1) % STRING_WAVEGUIDE_SIZE], x - i);
}

/** Advance by tick cycles and sample at pickup (fraction from bridge).
 * Both endpoints are silent while the string keeps vibrating.
 * Frequency in Hz sets the loss per round trip. Keep pickup fixed for a
 * bend, or move it with the speaking length when changing frets. */
double string_waveguide_next(StringWaveguide *s, double frequency, double tick, double pickup)
{
    if (!(frequency > 0 && tick > 0 && tick < .5))
        return 0;
    s->phase += tick;
    if (s->phase >= 1)
    {
        s->phase -= 1;
        // Symmetric low-pass loss at each reflection damps upper partials first.
        double d = fmin(.086 * 440 / frequency, .43);
        double gain = exp(-.64 / frequency);
        double first = s->wave[0], prev = s->wave[STRING_WAVEGUIDE_SIZE - 1];
        for (int i = 0; i < STRING_WAVEGUIDE_SIZE; i++)
        {
            double next = i + 1 < STRING_WAVEGUIDE_SIZE ? s->wave[i + 1] : first;
            double current = s->wave[i];
            s->wave[i] = gain * ((1 - 2 * d) * current + d * (next + prev));
            prev = current;
        }
    }
    if (!(pickup > 0 && pickup < 1))
        return 0;
    double x = .5 * pickup, p = s->phase, h = .014;
    double displacement = string_waveguide_read(s, p + x) - string_waveguide_read(s, p - x);
    double velocity = (string_waveguide_read(s, p + x + h) - string_waveguide_read(s, p - x + h) - string_waveguide_read(s, p + x - h) + string_waveguide_read(s, p - x - h)) / (4 * M_PI * h);
    return 2.05 * (.29 * displacement + .48 * velocity);
}

static double string_waveguide_eval(__U size_t count, Gen **args, Eval *eval, void *context)
{
    double frequency = gen_eval(args[0], eval);
    double tick = frequency * gen_eval(args[1], eval);
    return string_waveguide_next(context, frequency, tick, gen_eval(args[2], eval));
}

/** A single electric string, replucked on reset. Example: string_waveguide(_(330), .16, _(.08)). */
Func *string_waveguide(Func *frequency, double position, Func *pickup)
{
    StringWaveguide initial = {0};
    string_waveguide_excite(&initial, position, 1);
    return func_create(NULL, string_waveguide_eval, NULL, NULL, sizeof(initial), &initial, FuncFlagNone, frequency, param_create(EvalParamPitchTick), pickup);
}

#endif // CSYNTH_STRING_WAVEGUIDE_H
