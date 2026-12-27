//usr/bin/gcc "$0" -o bin/demo_guitar -Wall -Wextra -O3 -lm -lportaudio && ./bin/demo_guitar "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"
#include "../../src/util/random.h"

static func long_pluck(func note) { return guitar_soft_(note, .5); }
static func short_pluck(func note) { return guitar_soft_(note, .3); }

// Downstrokes land on the beat. Upstrokes start one string later.
static func strum(double spacing, func (*voice)(func), size_t count, func *chord)
{
    func notes[2 * count];
    for (size_t i = 0; i < count; i++)
    {
        size_t step = spacing < 0 ? count - i : i;
        notes[2 * i] = _(fabs(spacing) * (double)step);
        notes[2 * i + 1] = voice(chord[i]);
    }
    return mix_abs_create(param(EvalParamTempoTick), ARRAY_ARGS(notes));
}

#define slow(chord) strum(.1, short_pluck, ARRAY_ARGS(chord))
#define down(chord) strum(.01, long_pluck, ARRAY_ARGS(chord))
#define up(chord) strum(-.01, long_pluck, ARRAY_ARGS(chord))

static Random timing_random = {0};

static func t(double index)
{
    return _(.25 * index + random_uniform_range(&timing_random, 0, .01));
}

int main(void)
{
    func dm[] = {A2, D3, A3, D3, F4};
    func f[] = {C3, F3, A3, C4};
    func g[] = {G2, B2, D3, G3, B3, G4};
    func am[] = {A2, E3, A3, C4, E4};

    timing_random = random_create(0);
    func intro = seq_abs(
        t(0), slow(am),
        t(8), slow(am));

    func riff = seq_abs(
        t(0), guitar_pick(D5),
        t(1), guitar_pick(E5),
        t(2), guitar_pick(D5),
        t(3), smooth(t(1.5), t(1), guitar_pick(A4)));

    func lead = seq_abs(
        t(0), riff,
        t(16), riff,
        t(32), riff,
        t(48), riff);

    func verse = seq_abs(
        t(0), down(f),
        t(3), up(f),
        t(4), down(f),
        t(5), up(f),
        t(7), up(f),
        t(9), up(dm),
        t(11), up(dm),
        t(12), down(g),
        t(14), down(g));

    func answer = seq_abs(
        t(0), down(am),
        t(3), up(am),
        t(4), down(am),
        t(5), up(am),
        t(7), up(am),
        t(9), up(am),
        t(11), up(am),
        t(12), down(g),
        t(13), down(g),
        t(14), down(g),
        t(15), down(g));

    func rhythm = seq_abs(
        t(4), verse,
        t(20), answer,
        t(36), verse,
        t(52), answer);

    func guitar = seq_abs(
        t(0), intro,
        t(18), add(lead, rhythm));
    return play_time(24, guitar);
}
