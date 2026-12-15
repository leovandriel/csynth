//usr/bin/gcc "$0" -o bin/convolve_hybrid -Wall -Wextra -O3 -lm -lportaudio && ./bin/convolve_hybrid "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"

#define ROOM_LENGTH (SAMPLE_RATE / 2)

static func phrase(void);
static func room(bool right);

static func channel(func keys, bool right)
{
    // Alternate a dry impulse and a room response at a similar listening level.
    func response = cycle(impulse_create(), mul_(.81, room(right)));
    return loop_(4.5, convolve(ROOM_LENGTH, response, keys));
}

int main(void)
{
    func keys = phrase();
    return play_stereo(channel(keys, false), channel(keys, true));
}

static func note(double time, func pitch, double touch)
{
    return delay_(time, piano_electric_touch_(pitch, touch));
}

// The opening of Window Seat. Leave space to hear the room decay.
static func phrase(void)
{
    func first = add(note(0, D2, .78), note(.03, Fs3, .56), note(.05, Cs4, .62), note(.09, E4, .7));
    func second = add(note(0, B2, .78), note(.03, D3, .56), note(.05, A3, .62), note(.09, Cs4, .7));
    func melody = add(note(1.2, A4, .92), note(1.8, Fs4, .58), note(2.1, E4, .67), note(2.5, D4, .76));
    func tremolo = add_(.9, mul_(.05, sine_(4.2)));
    func keys = mul(tremolo, add(first, delay_(2.4, second), melody));
    return mul_(.55, smooth_(3.6, 3.5, keys));
}

static double sample_at(double index, void *samples)
{
    return index >= 0 && index < ROOM_LENGTH ? ((double *)samples)[(size_t)index] : 0;
}

static func room(bool right)
{
    // Direct sound and three reflections that reach each ear at different times.
    static double samples[2][ROOM_LENGTH];
    double *response = samples[right];
    memset(response, 0, sizeof(samples[right]));
    response[0] = 1;
    response[right ? 619 : 491] = .18;
    response[right ? 1020 : 1164] = -.14;
    response[right ? 1750 : 1530] = .11;

    // A cloud of reflections grows darker and quieter, then fades to silence.
    Random noise = random_create(437 + right);
    double low = 0;
    for (size_t i = 1150; i < ROOM_LENGTH; i++)
    {
        double t = (double)(i - 1150) / SAMPLE_RATE;
        low += .45 * exp(-2 * t) * (random_uniform_range(&noise, -1, 1) - low);
        double fade = fmin(1, (double)(ROOM_LENGTH - i) / (.05 * SAMPLE_RATE));
        double envelope = (1 - exp(-80 * t)) * exp(-4.9 * t);
        response[i] += .013 * low * envelope * (.5 - .5 * cos(M_PI * fade));
    }
    return wrap(sample_at, sum(ONE), response);
}
