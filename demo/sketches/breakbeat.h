#ifndef BREAKBEAT_H
#define BREAKBEAT_H

#include "../../src/func/all.h"

// An eight-bar break in F minor. Each character is a sixteenth unless noted.
#define STEP (15.0 / 174)
#define BAR (16 * STEP)
#define PHRASE (8 * BAR)

// The same score drives the kick and the dip in the bass underneath it.
static func kicks(accents_voice voice)
{
    func a = accents_("9         8     ", STEP, voice);
    func b = accents_("9      6  8     ", STEP, voice);
    func c = accents_("9  5      9   6 ", STEP, voice);
    func d = accents_("9     7  8      ", STEP, voice);
    return seq_fix_(BAR, a, b, a, c, a, b, c, d);
}

static func dip(func touch)
{
    return mul(touch, rounded_env_(0, .004, .034, .145));
}

static func snares(void)
{
    // Ghost notes lead into the backbeat. The last fill uses 32nd notes.
    func a = accents_("    9  3 2  8  2", STEP, snare_crisp_touch);
    func b = accents_("  2 8 3    29 4 ", STEP, snare_crisp_touch);
    func c = accents_("    9  3 3  8 46", STEP, snare_crisp_touch);
    func fill = accents_("    9      3  4 5   4 5 9  4 67 ", STEP / 2, snare_crisp_touch);
    return seq_fix_(BAR, a, b, a, c, a, b, a, fill);
}

static func cymbals(bool right)
{
    func tick = accents_("6 835 73648 5 73", STEP, hihat_closed_touch);
    func lighter = accents_("5 73548 4 635   ", STEP, hihat_closed_touch);
    func hats = seq_fix_(BAR, tick, lighter, tick, lighter, tick, lighter, tick, lighter);
    func open = fade_out_(2 * STEP, .036, hihat_open_touch_(.8));
    func offbeat = loop_(2 * BAR, delay_(BAR + 14 * STEP, open));
    return add(mul_(right ? .76 : .47, hats), mul_(right ? .35 : .61, offbeat));
}

static func drum_mix(func kick, func snare, func metal)
{
    func kit = add(mul_(.86, kick), distortion_(.72, mul_(.92, snare)), metal);
    return fade_out_(PHRASE, .009, kit);
}

static func drums(bool right)
{
    return drum_mix(kicks(kick_punch_touch), snares(), cymbals(right));
}

// The sub stays in the middle. Move the filter on the detuned octave above it.
static func bass_note(func pitch, double steps, bool upper)
{
    double end = steps * STEP;
    func tone;
    if (upper)
    {
        func cutoff = glide_(0, end, _(240), _(1490));
        tone = bass_reese(mul_(2, pitch), cutoff);
    }
    else
    {
        tone = distortion_(.35, sine(pitch));
    }
    return rounded_(0, .009, end - .032, end, tone);
}

static func bass_pair(func root, func fifth, func pickup, bool upper, bool late)
{
    func slide = glide_(5 * STEP, 7 * STEP, root, pickup);
    return seq_abs(
        _(0), bass_note(root, 8, upper),
        _((late ? 10 : 9) * STEP), bass_note(fifth, 2.75, upper),
        _(13 * STEP), bass_note(root, 6, upper),
        _((late ? 21 : 20) * STEP), bass_note(slide, 7.75, upper),
        _(29 * STEP), bass_note(pickup, 2.5, upper));
}

static func bass_gain(void)
{
    return sub(_(1), mul_(.85, kicks(dip)));
}

static inline func duck(func line) { return mul(bass_gain(), line); }

static func bass_notes(bool upper)
{
    return seq_fix_(2 * BAR, bass_pair(F1, C2, Eb1, upper, false), bass_pair(Db1, Ab1, G1, upper, true),
                    bass_pair(Ab1, Eb2, F1, upper, true), bass_pair(Eb1, Bb1, G1, upper, false));
}

static inline func bass_line(bool upper) { return duck(bass_notes(upper)); }

#endif // BREAKBEAT_H
