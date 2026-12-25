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

// Let the upper harmonics soften while the octave below holds the note.
static func lead(double step, func note, double length, double touch)
{
    func vibrato = smooth_(.18, .52, mul_(.0045, sine_(5.1)));
    func pitch = mul(note, add_(1, vibrato));
    func body = add(triangle(pitch), mul_(.58, sine(mul_(.5, pitch))));
    func edge = add(saw(mul_(.996, pitch)), saw(mul_(1.004, pitch)));
    func cutoff = decay_from_env_(.17, 3300, 1430);
    func tone = lowpass(cutoff, _(.84), tanh_fast(add(mul_(.68, body), mul_(.47, edge))));
    return delay_(step * STEP, mul_(touch, adsr_(.026, .14, .74, .11, length * STEP, tone)));
}

static func slide(func from, func to)
{
    return add(from, mul(sub(to, from), smooth_env_(0, .085)));
}

static func melody(bool right)
{
    // The same pickup leads to two different answers over F minor and D flat.
    func call = add(lead(3, Ab4, 2.8, .72), lead(6, slide(Bb4, C5), 9, .94),
                    lead(15, Bb4, 2.6, .7), lead(17, Ab4, 5.2, .85), lead(24, G4, 4, .65));
    func reply = add(lead(3, Ab4, 2.8, .72), lead(6, slide(Bb4, C5), 5.3, .93),
                     lead(11, Eb5, 8, .87), lead(20, slide(Bb4, Ab4), 8.5, .81));
    func climb = add(lead(1, G4, 2.8, .62), lead(4, Ab4, 2.4, .72), lead(6, C5, 5.6, .91),
                     lead(12, Eb5, 2.7, .72), lead(15, slide(Eb5, F5), 9, .83), lead(25, Eb5, 3.5, .65));
    func fall = add(lead(3, C5, 2.8, .68), lead(6, Bb4, 8, .91),
                    lead(14, G4, 3.5, .73), lead(17, slide(G4, F4), 10, .84));
    func theme = seq_fix_(2 * BAR, call, reply, climb, fall);
    func variation = seq_fix_(2 * BAR, climb, call, reply, fall);
    // Let the hook recede into the piano during the half-time break and outro.
    func bridge = mul_(.74, lowpass_(1050, .7, call));
    func outro = mul_(.78, lowpass_(1200, .7, fall));
    func line = seq_fix_(PHRASE, ZERO, ZERO, theme, variation, bridge, ZERO, theme, outro);
    func wide = reverb_(right ? .023 : .036, .18, line);
    return reverb_(right ? 3 * STEP : 6 * STEP, right ? .24 : .15, wide);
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
    func music = add(mul_(.28, harmony(right)), mul_(.39, melody(right)));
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
