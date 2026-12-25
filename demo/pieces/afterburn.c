//usr/bin/gcc "$0" -o bin/afterburn -Wall -Wextra -O3 -lm -lportaudio && ./bin/afterburn "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/play.h"

static const double beat = 60. / 92;
static const double pickup = 1.25;

typedef struct
{
    double at, from, to;
    double glide;
    bool harmonics;
} Fret;

// Pick, bend, or change frets without picking again.
#define PICK(at, key) {at, key, key, 0, false}
#define BEND(at, from, to) {at, from, to, 0, false}
#define SLUR(at, from, to) {at, from, to, .012, false}
#define SLIDE(at, from, to) {at, from, to, .15, false}
#define HARMONICS(at, from, to) {at, from, to, 0, true}
#define REST(at) PICK(at, 0)

// clang-format off
#define THREE(at, a, b, c, step) PICK(at, a), SLUR((at) + (step), a, b), SLUR((at) + 2 * (step), b, c)
#define TRIO(at, a, b, c) THREE(at, a, b, c, 1. / 6)
#define RUN(at, a, b, c) THREE(at, a, b, c, 1. / 9)
#define RUSH(at, a, b, c) THREE(at, a, b, c, 1. / 12)
#define BURST(at, a, b, c) THREE(at, a, b, c, 1. / 15)
#define WIDE(at, a, b, c) PICK(at, a), SLUR((at) + .091, a, b), {(at) + .168, c, c, .003, false}, \
                          SLUR((at) + .25, c, b), SLUR((at) + .333, b, a), SLUR((at) + .42, a, b)
#define TAP(at, a, b, c) {at, c, c, .003, false}, SLUR((at) + .118, c, b), SLUR((at) + .245, b, a), SLUR((at) + .372, a, b)

// Times in beats. Start with a pickup, end on a rest.
static const Fret solo[] = {
    PICK(-pickup, E4_), SLUR(-1, E4_, G4_), PICK(-.76, A4_), PICK(-.49, B4_),
    BEND(-.13, D5_, E5_), SLIDE(1.86, E5_, D5_), SLUR(2.21, D5_, B4_),
    PICK(2.53, G4_), PICK(2.79, B4_), SLIDE(3.39, B4_, A4_),
    BEND(3.93, G4_, A4_), SLIDE(4.72, A4_, G4_), PICK(5.03, E4_),
    REST(7.05), PICK(7.26, D4_), SLUR(7.48, D4_, E4_), PICK(7.78, G4_),

    BEND(8.02, A4_, B4_), PICK(9.56, D5_),
    SLUR(9.83, D5_, E5_), SLUR(10.27, E5_, D5_), PICK(10.52, B4_), SLUR(10.78, B4_, A4_),
    SLUR(11.08, A4_, G4_), PICK(11.54, E4_), BEND(11.93, E4_, Fs4_),
    PICK(13.54, A4_), SLUR(13.82, A4_, Fs4_), PICK(14.02, D4_), SLUR(14.3, D4_, E4_),
    SLUR(14.51, E4_, D4_), PICK(14.79, B3_), SLUR(15.06, B3_, A3_), SLIDE(15.45, A3_, G3_),

    PICK(15.82, E3_), SLIDE(16.04, E3_, A3_), SLUR(17.03, A3_, B3_), SLUR(17.27, B3_, C4_),
    SLUR(17.52, C4_, D4_), PICK(17.77, E4_), BEND(18.03, G4_, A4_),
    SLIDE(19.04, A4_, G4_), PICK(19.36, E4_), PICK(19.6, G4_),
    BEND(19.96, B4_, C5_), SLUR(21.29, C5_, D5_), PICK(21.52, E5_), SLUR(21.69, E5_, D5_),
    SLUR(21.85, D5_, C5_), PICK(22, G4_), SLUR(22.16, G4_, A4_), SLUR(22.33, A4_, C5_),
    PICK(22.51, E5_), SLUR(22.68, E5_, D5_), SLUR(22.83, D5_, C5_),
    PICK(23, B4_), SLUR(23.13, B4_, C5_), SLUR(23.24, C5_, B4_), PICK(23.39, G4_),
    SLUR(23.52, G4_, E4_),

    // Drop through the strings, then sweep back up into the bend.
    BEND(23.92, G4_, A4_), PICK(25.21, D5_),
    SLUR(25.5, D5_, E5_), SLUR(25.75, E5_, Fs5_),
    TRIO(26.5, E5_, D5_, A4_), TRIO(27, D5_, A4_, Fs4_), TRIO(27.5, A4_, Fs4_, D4_),
    TRIO(28, Fs4_, Ds4_, B3_), TRIO(28.5, Ds4_, B3_, A3_),
    PICK(29, Fs3_), SLUR(29.16, Fs3_, A3_), PICK(29.33, B3_),
    PICK(29.5, Ds4_), PICK(29.67, Fs4_), PICK(29.83, A4_),
    PICK(30, B4_), SLUR(30.13, B4_, Ds5_), PICK(30.26, Fs5_), SLUR(30.39, Fs5_, A5_),
    SLUR(30.51, A5_, Fs5_), PICK(30.65, Ds5_), SLUR(30.78, Ds5_, B4_),
    SLUR(30.98, B4_, Ds5_), PICK(31.19, Fs5_), SLUR(31.44, Fs5_, G5_),
    BEND(31.66, A5_, B5_), SLIDE(34.28, B5_, A5_), SLUR(34.6, A5_, G5_),
    PICK(35.03, E5_), SLUR(35.48, E5_, G5_), SLUR(35.75, G5_, E5_), BEND(35.96, D5_, E5_),

    // Keep the top note ringing in the ear while the other line walks up.
    SLUR(37.28, E5_, C5_), PICK(37.53, G4_), PICK(37.78, E5_), PICK(38, A4_), PICK(38.24, E5_),
    PICK(38.51, B4_), PICK(38.74, E5_), PICK(39, C5_), PICK(39.24, E5_),
    SLUR(39.38, E5_, D5_), SLUR(39.51, D5_, C5_), PICK(39.67, B4_),
    BEND(39.9, G4_, A4_), SLUR(41.18, A4_, G4_), SLUR(41.49, G4_, E4_), SLIDE(41.72, E4_, A4_),

    // Tap, pull off twice, hammer back up. Move the shape up the neck.
    TAP(42, A4_, C5_, E5_), TAP(42.5, A4_, C5_, G5_),
    TAP(43, C5_, E5_, A5_), TAP(43.5, C5_, E5_, B5_),
    TAP(44, B4_, Ds5_, Fs5_), TAP(44.5, B4_, Ds5_, A5_),
    TAP(45, Ds5_, Fs5_, B5_), TAP(45.5, Ds5_, Fs5_, A5_),
    TRIO(46, Fs5_, Ds5_, B4_), TRIO(46.5, A4_, Fs4_, Ds4_),
    PICK(47, B3_), SLUR(47.16, B3_, Ds4_), PICK(47.32, Fs4_),
    PICK(47.46, B4_), SLUR(47.61, B4_, Ds5_), PICK(47.76, Fs5_),

    // Hold back the top E. Each pass at the bend starts a little higher.
    BEND(47.91, A5_, B5_), SLIDE(48.87, B5_, A5_), SLUR(49.16, A5_, G5_),
    PICK(49.4, E5_), SLUR(49.55, E5_, G5_), PICK(49.73, B5_),
    TRIO(50, A5_, G5_, E5_), TRIO(50.5, G5_, E5_, D5_),
    TAP(51, B4_, D5_, G5_), TAP(51.5, C5_, E5_, A5_),
    BEND(51.94, B5_, C6_), SLIDE(52.82, C6_, B5_), SLUR(53.09, B5_, G5_),
    PICK(53.28, E5_), SLUR(53.43, E5_, G5_), PICK(53.65, C6_),
    RUN(54, B5_, A5_, G5_), RUN(54.33, A5_, G5_, E5_), RUN(54.66, G5_, E5_, D5_),
    RUN(55, E5_, D5_, C5_), RUN(55.33, D5_, C5_, B4_), RUN(55.66, C5_, B4_, G4_),

    // Turn the run around and chase the same shape up the neck.
    BEND(56, G4_, A4_), SLIDE(56.56, A4_, C5_), PICK(56.87, E5_),
    TAP(57, A4_, C5_, E5_), TAP(57.5, C5_, E5_, G5_),
    TAP(58, E5_, G5_, A5_), TAP(58.5, G5_, A5_, C6_),
    BEND(58.96, C6_, D6_), SLIDE(59.7, D6_, C6_),
    RUN(60, B5_, A5_, Fs5_), RUN(60.33, A5_, Fs5_, Ds5_), RUN(60.66, Fs5_, Ds5_, B4_),
    RUN(61, Ds5_, B4_, A4_), RUN(61.33, B4_, A4_, Fs4_), RUN(61.66, A4_, Fs4_, Ds4_),
    RUSH(62, B3_, Ds4_, Fs4_), RUSH(62.25, A4_, B4_, Ds5_),
    RUSH(62.5, Fs5_, Ds5_, B4_), RUSH(62.75, A4_, B4_, Ds5_),
    RUSH(63, Fs5_, A5_, B5_), RUSH(63.25, A5_, Fs5_, Ds5_),
    PICK(63.50, Fs5_), SLUR(63.62, Fs5_, A5_), PICK(63.76, B5_),

    // Answer the opening bend an octave higher.
    BEND(63.89, D6_, E6_), SLIDE(65.48, E6_, D6_), PICK(65.79, B5_),
    TRIO(66, D6_, B5_, A5_), TRIO(66.5, B5_, A5_, G5_),
    PICK(67, E5_), PICK(67.52, G5_), BEND(67.93, D5_, E5_),
    SLIDE(69.06, E5_, D5_), SLIDE(69.41, D5_, E5_), SLIDE(70.03, E5_, D5_),

    // Dive through the open position, then sweep the harmonics of one bending string.
    RUSH(70.5, C5_, B4_, G4_), RUSH(70.75, E4_, D4_, C4_),
    TRIO(71, B3_, A3_, G3_), PICK(71.49, E3_), SLUR(71.73, E3_, Fs3_),
    HARMONICS(72, Fs3_, G3_),
    BEND(75.95, E5_, Fs5_), SLIDE(76.78, Fs5_, E5_), SLUR(77.05, E5_, D5_),
    RUN(77.25, A4_, D5_, Fs5_), RUN(77.58, A5_, Fs5_, D5_),
    PICK(77.92, A4_), SLIDE(78.13, A4_, D4_),
    TRIO(78.5, Fs4_, E4_, D4_), TRIO(79, A3_, C4_, D4_), TRIO(79.5, E4_, G4_, A4_),

    // Keep pulling off to the same low A as the tapping hand climbs.
    WIDE(80, A3_, E4_, C5_), WIDE(80.5, A3_, G4_, E5_),
    WIDE(81, A3_, A4_, G5_), WIDE(81.5, A3_, C5_, A5_),
    WIDE(82, A3_, E5_, C6_), WIDE(82.5, A3_, C5_, A5_),
    WIDE(83, A3_, A4_, G5_), WIDE(83.5, A3_, G4_, E5_),
    BEND(83.97, B4_, C5_), SLIDE(84.53, C5_, E5_),
    PICK(84.92, G5_), SLUR(85.12, G5_, A5_), BEND(85.37, B5_, C6_),
    SLIDE(86.06, C6_, B5_), SLUR(86.37, B5_, G5_), PICK(86.55, E5_),
    RUSH(86.75, C5_, E5_, G5_), RUSH(87, B5_, G5_, E5_),
    RUSH(87.25, D5_, G5_, B5_), RUSH(87.5, C6_, B5_, G5_), PICK(87.78, A5_),

    // Push the bends past the first peak. Turn the last descent into a single sweep.
    BEND(87.94, C6_, D6_), SLIDE(88.68, D6_, C6_), PICK(88.93, A5_),
    PICK(89.21, D6_), SLUR(89.37, D6_, E6_), BEND(89.54, E6_, Fs6_),
    SLIDE(90.26, Fs6_, E6_), SLUR(90.51, E6_, D6_), PICK(90.72, A5_),
    RUSH(91, D6_, A5_, Fs5_), RUSH(91.25, D5_, Fs5_, A5_),
    RUSH(91.5, D6_, E6_, D6_), RUSH(91.75, A5_, Fs5_, D5_),
    RUN(92, Ds5_, Fs5_, A5_), RUN(92.33, B5_, A5_, Fs5_), RUN(92.66, Ds5_, B4_, A4_),
    RUSH(93, B4_, A4_, Fs4_), RUSH(93.25, A4_, Fs4_, Ds4_),
    RUSH(93.5, Fs4_, Ds4_, B3_), RUSH(93.75, A3_, Fs3_, Ds3_),
    BURST(94, B2_, Ds3_, Fs3_), BURST(94.2, A3_, B3_, Ds4_),
    BURST(94.4, Fs4_, A4_, B4_), BURST(94.6, Ds5_, Fs5_, A5_), BURST(94.8, B5_, A5_, Fs5_),
    BURST(95, Ds5_, B4_, A4_), BURST(95.2, Fs4_, A4_, B4_),
    BURST(95.4, Ds5_, Fs5_, A5_), BURST(95.6, B5_, Ds6_, Fs6_), PICK(95.8, Ds6_),

    BEND(95.94, E6_, G6_), SLIDE(97.11, G6_, Fs6_), SLUR(97.39, Fs6_, E6_),
    SLIDE(97.7, E6_, D6_), PICK(97.94, B5_),
    TRIO(98.25, D6_, B5_, A5_), TRIO(98.75, B5_, A5_, G5_),
    PICK(99.25, E5_), PICK(99.57, G5_), BEND(99.93, D5_, E5_),
    SLIDE(101.06, E5_, D5_), SLIDE(101.41, D5_, E5_), SLIDE(102.03, E5_, D5_),
    TRIO(102.5, C5_, B4_, G4_), PICK(103.01, E4_), SLIDE(103.31, E4_, G4_),
    PICK(103.58, A4_), BEND(103.94, C5_, D5_),
    TRIO(105.5, A4_, B4_, D5_), TRIO(106, Fs5_, E5_, D5_),
    TRIO(106.5, A4_, G4_, Fs4_), PICK(107, D4_), REST(107.42),
    PICK(107.54, B3_), SLUR(107.77, B3_, D4_), BEND(107.96, D4_, E4_), REST(112.3),
};
// clang-format on

typedef struct
{
    size_t index;
    double time, phase, pluck;
} Lead;

static double ease(double x)
{
    x = fmin(1, fmax(0, x));
    return x * x * (3 - 2 * x);
}

// A pluck and a pickup at different points on the string each color the sound.
// The upper partials drift sharp and die out first.
static double string_sample(double p, double t, double pitch, double position)
{
    double string = 0;
    for (int n = 1; n <= 12; n++)
    {
        double weight = sin(n * PI * position) * sin(n * PI * .147) / pow(n, 1.10);
        double phase = n * p + .00012 * n * n * n * pitch * t;
        string += weight * exp(-t * (.51 + .054 * n * n)) * cos(phase);
    }
    return string;
}

static double lead_eval(__U size_t count, Gen **args, Eval *eval, void *context)
{
    Lead *lead = context;
    double now = lead->time - pickup * beat;
    lead->time += eval->params[EvalParamTempoTick];
    if (now >= solo[ARRAY_SIZE(solo) - 1].at * beat)
    {
        return 0;
    }
    if (now >= solo[lead->index + 1].at * beat)
    {
        lead->index++;
    }

    Fret note = solo[lead->index], next = solo[lead->index + 1];
    if (!note.to)
    {
        return 0;
    }
    double t = now - note.at * beat;
    double left = next.at * beat - now;

    // Lean into a bend, then widen the vibrato as the note holds.
    double travel = note.glide ? note.glide : .19 + .065 * sin(note.at);
    if (note.harmonics)
    {
        travel = 2 * beat;
    }
    double pitch = note.from + (note.to - note.from) * ease(t / travel);
    double vibrato = sin(2 * PI * ((5.3 + .46 * cos(note.at)) * t + .31 * t * t));
    double width = .007 + .002 * sin(2 * note.at);
    pitch *= 1 + width * ease((t - .32) / .46) * vibrato + .006 * exp(-t / .025);
    // Let the last note slide away as the string goes quiet.
    bool ending = lead->index + 2 == ARRAY_SIZE(solo);
    if (ending)
    {
        pitch *= 1 - .36 * ease(1 - left / .32);
    }
    // Move the touch point without picking again. Each harmonic follows the bend.
    if (note.harmonics)
    {
        static const int partials[] = {1, 2, 3, 2, 4, 3, 2, 3, 5, 4, 3, 2,
                                       1, 3, 2, 4, 3, 5, 4, 6, 5, 3, 4, 6};
        pitch *= partials[(size_t)(t * 6 / beat) % ARRAY_SIZE(partials)];
    }
    lead->phase += 2 * PI * pitch * eval->params[EvalParamPitchTick];

    if (t < eval->params[EvalParamTempoTick] && !note.glide)
    {
        lead->pluck = lead->phase;
    }
    double position = .192 + .036 * cos(note.at);
    double string = string_sample(lead->phase - lead->pluck, note.harmonics ? .55 * t : t, pitch, position);
    double pick = note.glide ? 0 : .8 * gen_eval(args[0], eval) * exp(-t / .012);
    double attack = note.glide ? .72 : ease(t / .002);
    // Tapping gives a fresh attack without the scrape of the pick.
    if (note.glide && note.from == note.to)
    {
        attack = .91 * ease(t / note.glide);
    }
    // Let the string ring until just before the next pick stroke.
    double fade = next.to ? .006 : .085;
    double release = next.glide ? 1 : ease(left / (ending ? .55 : fade));
    double raw = attack * release * (string + pick);
    double tone = .69 * tanh(5.7 * raw) + .24 * raw;
    double treble = .25 * ease((pitch - B5_) / (E6_ - B5_));
    return tone * (1 - treble - .11 * ease((pitch - E6_) / (G6_ - E6_)));
}

static func guitar(bool right)
{
    func lead = func_create(NULL, lead_eval, NULL, NULL, sizeof(Lead), NULL, FuncFlagNone, bandpass_(2200, .65, white()));
    func amp = highpass_(148, .73, lead);
    func cab = lowpass_(4100, .72, peak_(3100, 1.3, 1.21, peak_(1450, .85, .84, amp)));
    // Pull the echoes back a little as the runs get faster.
    func echo = add_(.29, mul_(-.14, rounded_env_(14, 17, 63, 66)));
    return reverb(_(right ? .458 : .37), echo, reverb_(right ? .028 : .019, .15, cab));
}

static func bar(func root, bool right)
{
    func bass = loop_(2 * beat, smooth_(2 * beat, 1.94 * beat, bass_fingerstyle(root)));
    func fifth = mul_(right ? 2.994 : 3.008, root);
    func chord = add(sine(mul_(2, root)), sine(fifth), sine(mul_(4, root)));
    func rhythm = decay_(2, lowpass_(2100, .7, distortion_(1.45, chord)));
    return smooth_(4 * beat, 3.96 * beat, add(mul_(.83, bass), mul_(.32, rhythm)));
}

static func backing(bool right)
{
    func chords = seq_fix_(4 * beat,
                           bar(E2, right), bar(C2, right), bar(G2, right), bar(D2, right),
                           bar(A2, right), bar(C2, right), bar(D2, right), bar(B1, right),
                           bar(E2, right), bar(C2, right), bar(A2, right), bar(B1, right),
                           bar(E2, right), bar(C2, right), bar(A2, right), bar(B1, right),
                           bar(E2, right), bar(C2, right), bar(G2, right), bar(D2, right),
                           bar(A2, right), bar(C2, right), bar(D2, right), bar(B1, right),
                           bar(E2, right), bar(C2, right), bar(D2, right), bar(E2, right));
    func kick = pattern_(".  . .  .   ..  ", beat / 2, 0, kick_soft_touch_(.95));
    func snare = pattern_("  .   . ", beat / 2, 0, snare_deep_touch_(.9));
    func hat = decay_(.062, highpass_(6800, .7, white()));
    func kit = add(loop_(8 * beat, kick), loop_(4 * beat, snare), mul_(.14, loop_(beat / 2, hat)));
    func band = add(chords, smooth_(108.3 * beat, 108.1 * beat, mul_(.8, kit)));
    return delay_(pickup * beat, smooth_(112 * beat, 109 * beat, band));
}

static func mix(bool right)
{
    func track = add(mul_(.64, guitar(right)), mul_(.40, backing(right)));
    return convolve_seconds(.5, room(right), track);
}

int main(void)
{
    return play_time_stereo(76, mix(false), mix(true));
}
