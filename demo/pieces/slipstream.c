//usr/bin/gcc "$0" -o bin/slipstream -Wall -Wextra -O3 -lm -lportaudio && ./bin/slipstream "$@"; exit $?
#include "../../src/io/writer.h"
#include "../../src/run/play.h"
#include "../sketches/breakbeat.h"

// Slipstream, 174 BPM. The piano rolls up the chord while the pad swells behind it.
static func chord(bool right, func root, func a, func b, func c, func d)
{
    func hand = add(piano_electric_touch_(root, .58),
                    delay_(.016, piano_electric_touch_(a, right ? .35 : .56)),
                    delay_(.029, piano_electric_touch_(b, .46)),
                    delay_(.036, piano_electric_touch_(c, right ? .55 : .37)),
                    delay_(.062, piano_electric_touch_(d, .42)));
    func answer = add(piano_electric_touch_(b, .34), piano_electric_touch_(d, .43));
    func keys = add(decay_(.97, hand), delay_(19 * STEP, decay_(.37, answer)));

    func pad = add(triangle(a), triangle(c), saw(b), saw(d));
    func drift = kr_range_(.997, 1.003, sine_(right ? .42 : .31));
    func swell = rounded_(0, BAR, 1.5 * BAR, 2 * BAR, pitch(drift, pad));
    return smooth_(2 * BAR, 2 * BAR - .08, add(keys, mul_(.38, lowpass_(960, .7, swell))));
}

static func harmony(bool right)
{
    func fm = chord(right, F3, Ab3, C4, Eb4, G4);
    func db = chord(right, Db3, F3, C4, Eb4, Ab4);
    func ab = chord(right, Ab2, G3, C4, Eb4, Bb4);
    func eb = chord(right, Eb3, G3, C4, F4, Bb4);
    func bb = chord(right, Bb2, F3, Ab3, C4, Db4);
    func turn = chord(right, C3, G3, Bb3, Db4, E4);
    func verse = seq_fix_(2 * BAR, fm, db, ab, eb);
    func bridge = seq_fix_(2 * BAR, bb, db, ab, turn);
    func chords = seq_fix_(PHRASE, verse, verse, verse, verse, bridge, verse, verse, verse, fm);
    return convolve_seconds(.5, room(right), chords);
}

// Answer the snare on the offbeats of 2, 3 and 4.
// Two short chords and a longer one that lands across the bar line.
static func stab(double step, func low, func high, double length, double touch)
{
    func keys = add(piano_electric_touch_(high, touch), piano_electric_touch_(low, .72 * touch));
    return delay_(step * STEP, smooth_(length * STEP, (length - .6) * STEP, decay_(.42, keys)));
}

static func riff(func low, func high)
{
    return add(stab(6, low, high, 1.8, .82),
               stab(10, C5, Eb5, 1.8, .64),
               stab(14, low, high, 4.8, .86));
}

static func melody(bool right)
{
    func a = riff(Ab4, C5);
    func b = riff(G4, Bb4);
    func hook = seq_fix_(2 * BAR, a, a, a, b);
    func line = seq_fix_(PHRASE, ZERO, ZERO, hook, ZERO, ZERO, ZERO, hook, ZERO);
    return reverb_(right ? .038 : .024, .12, line);
}

static func ride(func touch)
{
    func ping = add(sine_(821), mul_(.42, sine_(1277)));
    func wash = add(bandpass_(4230, 8, white()), bandpass_(7950, 5, white()));
    return mul(touch, add(mul_(.22, decay_(.09, ping)), decay_(.16, wash)));
}

static func lift(void)
{
    // A band of noise rises toward each drop, then cuts out for the last beat.
    func sweep = bandpass(add_(450, mul_(6300, smooth_env_(0, 2 * BAR))), _(1.2), white());
    return delay_(6 * BAR, rounded_(0, 1.65 * BAR, 1.7 * BAR, 1.75 * BAR, sweep));
}

// After the half-time break, let the drums take the downbeat alone.
// Answer with two short notes and an octave dive into the next bar.
static func dive(func root, func approach, bool upper)
{
    func slide = mul(root, add_(1, smooth_env_(4 * STEP, STEP)));
    return seq_abs(
        _(2 * STEP), bass_note(root, 3, upper),
        _(6 * STEP), bass_note(root, 3.5, upper),
        _(11 * STEP), bass_note(slide, 11, upper),
        _(23 * STEP), bass_note(root, 3, upper),
        _(27 * STEP), bass_note(approach, 4, upper));
}

static func second_drop(bool upper)
{
    return duck(seq_fix_(2 * BAR, dive(F1, Eb1, upper), dive(Db1, C1, upper),
                         dive(Ab1, G1, upper), dive(Eb1, C2, upper)));
}

static func channel(bool right)
{
    func beat = drums(right);
    func distant = lowpass_(1050, .8, beat);
    func intro = rounded_(3 * BAR, 6 * BAR, 7.6 * BAR, 7.75 * BAR, distant);
    func halftime = loop_(BAR, add(kick_soft(), delay_(BAR / 2, snare_deep())));
    func pause = smooth_(7 * BAR, 6 * BAR, mul_(.62, halftime));
    func outro = smooth_(6 * BAR, 3 * BAR, beat);
    func kit = seq_fix_(PHRASE, intro, beat, beat, beat, pause, beat, beat, outro);
    func cymbal = accents_("7 4   5 6 4   5 ", STEP, ride);
    func shimmer = loop_(BAR, smooth_(BAR, BAR - .04, cymbal));
    func rides = seq_fix_(PHRASE, ZERO, ZERO, ZERO, shimmer, ZERO, delay_(4 * BAR, shimmer), shimmer, ZERO);
    func lifts = seq_fix_(PHRASE, lift(), ZERO, ZERO, ZERO, lift(), ZERO, ZERO, ZERO);

    func sub = bass_line(false);
    func low = seq_fix_(PHRASE, ZERO, sub, sub, sub, ZERO, second_drop(false), sub, smooth_(4 * BAR, BAR, sub));
    func reese = bass_line(true);
    func swell = smooth_(0, PHRASE, reese);
    func growl = seq_fix_(PHRASE, ZERO, ZERO, swell, reese, ZERO, second_drop(true), reese, ZERO);

    // The room and the unequal echoes stay above the dry rhythm section.
    func rhythm = add(kit, mul_(right ? .24 : .14, rides), mul_(.21, lifts));
    func bass = add(mul_(.52, low), mul_(.29, growl));
    func music = add(mul_(.28, harmony(right)), mul_(.26, melody(right)));
    func mix = add(rhythm, bass, music);
    return mul_(1.42, distortion_(.55, mul_(.56, mix)));
}

int main(int argc, char **argv)
{
    func left = channel(false);
    func right = channel(true);
    double duration = 66 * BAR + .5;
    if (argc == 2 && !strcmp(argv[1], "--wav"))
    {
        // Match the player's half-gain output.
        return write_stereo(duration, "output/slipstream.wav", mul_(.5, left), mul_(.5, right));
    }
    return play_time_stereo(duration, left, right);
}
