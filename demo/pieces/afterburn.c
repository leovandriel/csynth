//usr/bin/gcc "$0" -o bin/afterburn -Wall -Wextra -O3 -lm -lportaudio $(command -v sdl2-config >/dev/null && echo -DCSYNTH_CLI_VIZ -lSDL2) && ./bin/afterburn "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/cli.h"

static const double beat = 60. / 92;
static const double pickup = 1.25;

typedef struct
{
    double at, from, to;
    double glide;
    bool harmonics;
    double offset; // Onset adjustment in beats.
} Fret;

// Pick, bend, or change frets without picking again.
#define PICK_AT(at, key, offset) {at, key, key, 0, false, offset}
#define PICK(at, key) PICK_AT(at, key, 0)
#define BEND(at, from, to) {at, from, to, 0, false, 0}
#define SLUR_AT(at, from, to, offset) {at, from, to, .012, false, offset}
#define SLUR(at, from, to) SLUR_AT(at, from, to, 0)
#define SLIDE_AT(at, from, to, offset) {at, from, to, .15, false, offset}
#define SLIDE(at, from, to) SLIDE_AT(at, from, to, 0)
#define HARMONICS(at, from, to) {at, from, to, 0, true, 0}
#define REST(at) PICK(at, 0)

// clang-format off
#define THREE(at, a, b, c, step) PICK(at, a), SLUR((at) + (step), a, b), SLUR((at) + 2 * (step), b, c)
#define TRIO(at, a, b, c) THREE(at, a, b, c, 1. / 6)
#define RUN(at, a, b, c) THREE(at, a, b, c, 1. / 9)
#define RUSH(at, a, b, c) THREE(at, a, b, c, 1. / 12)
#define BURST(at, a, b, c) THREE(at, a, b, c, 1. / 15)
#define WIDE(at, a, b, c) PICK(at, a), SLUR((at) + .091, a, b), {(at) + .168, c, c, .003, false, 0}, \
                          SLUR((at) + .25, c, b), SLUR((at) + .333, b, a), SLUR((at) + .42, a, b)
#define TAP(at, a, b, c) {at, c, c, .003, false, 0}, SLUR((at) + .118, c, b), SLUR((at) + .245, b, a), SLUR((at) + .372, a, b)

// The opening leans partway toward the beat. Keep the nominal time for
// the pick dynamics and vibrato, and apply the offset only to the onset.
// Times in beats. Start with a pickup, end on a rest.
static const Fret solo[] = {
    PICK(-pickup, E4_), SLUR(-1, E4_, G4_), PICK_AT(-.76, A4_, 0.00335), PICK_AT(-.49, B4_, -0.00469),
    BEND(-.13, D5_, E5_), SLIDE(1.86, E5_, D5_), SLUR_AT(2.21, D5_, B4_, 0.01675),
    PICK_AT(2.53, G4_, -0.01340), PICK_AT(2.79, B4_, -0.01742), SLIDE(3.39, B4_, A4_),
    BEND(3.93, G4_, A4_), SLIDE_AT(4.72, A4_, G4_, 0.01005), PICK_AT(5.03, E4_, -0.01407),
    REST(7.05), PICK_AT(7.26, D4_, -0.00402), SLUR_AT(7.48, D4_, E4_, 0.00804), PICK_AT(7.78, G4_, -0.01340),

    BEND(8.02, A4_, B4_), PICK_AT(9.56, D5_, -0.02680),
    SLUR_AT(9.83, D5_, E5_, -0.03685), SLUR_AT(10.27, E5_, D5_, -0.00670), PICK_AT(10.52, B4_, -0.00804), SLUR_AT(10.78, B4_, A4_, -0.01072),
    SLUR_AT(11.08, A4_, G4_, -0.03752), PICK_AT(11.54, E4_, -0.01876), BEND(11.93, E4_, Fs4_),
    PICK_AT(13.54, A4_, -0.01742), SLUR_AT(13.82, A4_, Fs4_, -0.03015), PICK_AT(14.02, D4_, -0.00670), SLUR_AT(14.3, D4_, E4_, -0.02010),
    SLUR_AT(14.51, E4_, D4_, -0.00268), PICK_AT(14.79, B3_, -0.01340), SLUR_AT(15.06, B3_, A3_, -0.02345), SLIDE(15.45, A3_, G3_),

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
    Partial parts[ELECTRIC_STRING_PARTIALS];
    double pitch, age;
} StringTone;

typedef struct
{
    StringTone current, previous;
    double phase;
    size_t index;
    double time, strength, old_strength, attack, stroke, contact, direction;
    int strokes;
} Lead;

static bool is_tap(Fret note)
{
    return note.glide && note.from == note.to;
}

static double onset(Fret note)
{
    return (note.at + note.offset) * beat;
}

static double fret_pitch(Fret note, double t, double left, bool ending)
{
    // Lean into a bend, then widen the vibrato as the note holds.
    double pitch;
    double travel = note.glide;
    if (note.harmonics)
    {
        travel = 2 * beat;
    }
    if (!note.glide && note.from != note.to && !note.harmonics)
    {
        // The pickup leans into the downbeat. Later bends take their time.
        double rise = .22 + .075 * cos(note.at);
        if (note.at < 16)
            rise = note.at < 0 ? .086 : note.at < 4 ? .114
                                    : note.at < 9   ? .146
                                                    : .169;
        double x = t / rise;
        double cents = 1200 * log2(note.to / note.from);
        double reach = .76 * math_smoothstep(x * 1.32) + .24 * math_smoothstep((x - .39) / .61);
        double settle = (9 + 6 * cos(note.at)) * math_smoothstep((x - .68) / .44) * (1 - math_smoothstep((x - 1.12) / .62));
        double v = fmax(0, t - rise - .38);
        double cycles = (4.45 + .31 * cos(note.at)) * v + .69 * v * v + .044 * sin(14 * v);
        double wobble = math_smoothstep(v / .42) * (.86 + .14 * cos(18 * v)) * (10 * sin(2 * PI * cycles) - 2);
        pitch = note.from * exp2((cents * reach + settle + wobble + 9 * exp(-t / .025)) / 1200);
    }
    else
    {
        pitch = travel ? math_lerp(note.from, note.to, math_smoothstep(t / travel)) : note.from;
        double vibrato = sin(2 * PI * ((5.3 + .46 * cos(note.at)) * t + .31 * t * t));
        double width = .007 + .002 * sin(2 * note.at);
        pitch *= 1 + .55 * width * math_smoothstep((t - .58) / .48) * vibrato + .006 * exp(-t / .025);
    }
    // Let the last note slide away as the string goes quiet.
    if (ending)
    {
        pitch *= 1 - .36 * math_smoothstep(1 - left / .32);
    }
    // Move the touch point without picking again. Each harmonic follows the bend.
    if (note.harmonics)
    {
        static const int partials[] = {1, 2, 3, 2, 4, 3, 2, 3, 5, 4, 3, 2,
                                       1, 3, 2, 4, 3, 5, 4, 6, 5, 3, 4, 6};
        pitch *= partials[(size_t)(t * 6 / beat) % ARRAY_SIZE(partials)];
    }
    if (note.glide >= .1)
    {
        double z = 12 * log2(pitch / note.from);
        double fret = floor(z);
        double step = fret + math_smoothstep((z - fret - .38) / .24);
        pitch = note.from * exp2((z + .46 * (step - z)) / 12);
    }

    return pitch;
}

// Picks restart the vibration. Taps renew the attack without pick noise,
// and slurs restore only part of the string's energy.
static void start_fret(Lead *lead, Fret note, double left, bool tapped)
{
    if (!note.glide)
    {
        lead->phase = lead->stroke = 0;
        lead->direction = (lead->strokes++ % 2 || note.from != note.to) ? 1 : -1;
        lead->contact = .0022 + .00065 * cos(note.at * 4) + .0004 * lead->direction;
    }
    else if (!tapped)
    {
        lead->previous = lead->current;
    }
    double position = .192 + .036 * cos(note.at);
    electric_string_shape(ARRAY_ARGS(lead->current.parts), ARGS_TYPE(double, position, .147));
    lead->old_strength = lead->attack;
    if (!note.glide || tapped)
    {
        lead->current.age = 0;
        if (tapped)
            lead->strength = .83;
        else if (note.from != note.to)
            lead->strength = 1.16;
        else
            lead->strength = .64 + .32 * math_smoothstep((left - .08) / .24) + .12 * cos(note.at * 5);
    }
    else if (note.glide < .1)
    {
        lead->current.age *= note.to > note.from ? .65 : .48;
        lead->strength = .48 * lead->strength + (note.to > note.from ? .32 : .42);
    }
}

static double pick_scrape(double u, double direction, double strength, double noise)
{
    double scrape = 2020 + 340 * direction + 420 * strength;
    double tick = sin(2 * PI * scrape * (u + .0016 * (1 - exp(-u / .002))));
    return math_smoothstep(u / .00045) * (.36 * noise * exp(-u / .0048) + .125 * tick * exp(-u / .0028)) * strength * 1.55;
}

static double string_sample(const StringTone *tone, double base_phase)
{
    double string = 0;
    for (size_t i = 0; i < ARRAY_SIZE(tone->parts); i++)
    {
        Partial part = tone->parts[i];
        double n = (double)(i + 1);
        double phase = n * base_phase + (part.ratio - n) * 2 * PI * tone->pitch * tone->age;
        string += part.gain * exp(-tone->age * part.decay) * cos(phase);
    }
    return string;
}

static double lead_eval(__U size_t count, Gen **args, Eval *eval, void *context)
{
    Lead *lead = context;
    bool starting = lead->time == 0;
    double now = lead->time - pickup * beat;
    lead->time += eval->params[EvalParamTempoTick];
    if (now >= onset(solo[ARRAY_SIZE(solo) - 1]))
    {
        return 0;
    }
    while (now >= onset(solo[lead->index + 1]))
    {
        lead->index++;
        starting = true;
    }

    Fret note = solo[lead->index], next = solo[lead->index + 1];
    if (!note.to)
    {
        return 0;
    }
    double t = now - onset(note);
    double left = onset(next) - now;

    double dt = eval->params[EvalParamTempoTick];
    bool ending = lead->index + 2 == ARRAY_SIZE(solo);
    bool tapped = is_tap(note);
    if (starting)
    {
        start_fret(lead, note, left, tapped);
    }

    double pitch = fret_pitch(note, t, left, ending);
    double blend = !note.glide || tapped ? 1 : math_smoothstep(t / .01);
    double strength = note.harmonics ? 1 : lead->old_strength * (1 - blend) + lead->strength * blend;
    lead->attack = strength * (tapped ? .91 * math_smoothstep(t / note.glide) : 1);
    // Advance the scrape noise twice as fast on picked notes.
    if (!note.glide)
        (void)gen_eval(args[0], eval);
    double pick = pick_scrape(lead->stroke, lead->direction, strength, gen_eval(args[0], eval));
    lead->stroke += dt;
    lead->current.pitch = pitch;
    if (note.harmonics)
        lead->current.age = .55 * t;
    double string = string_sample(&lead->current, lead->phase);
    lead->current.age += dt;

    // Renew the upper partials over two milliseconds without interrupting
    // the fundamental or changing the timing of the slide.
    const double transition = .002;
    double tone_pitch = pitch;
    if (note.glide && !tapped && t < transition)
    {
        double amount = math_smoothstep(t / transition);
        double old = string_sample(&lead->previous, lead->phase);
        lead->previous.age += dt;
        string = math_lerp(old, string, amount);
        tone_pitch = math_lerp(lead->previous.pitch, pitch, amount);
    }
    lead->phase += 2 * PI * pitch * eval->params[EvalParamPitchTick];
    string *= math_smoothstep((lead->stroke - lead->contact) / .0009);
    double release = 1;
    if (is_tap(next))
        release = math_smoothstep(left / next.glide);
    else if (!next.glide)
    {
        double fade = next.to ? .006 : .085;
        release = math_smoothstep(left / (ending ? .55 : fade));
    }
    double raw = lead->attack * release * (string + pick);
    double tone = .69 * tanh(5.7 * raw) + .24 * raw;
    double treble = .25 * math_smoothstep((tone_pitch - B5_) / (E6_ - B5_));
    return tone * (1 - treble - .11 * math_smoothstep((tone_pitch - E6_) / (G6_ - E6_)));
}

static func guitar(bool right)
{
    func lead = func_create(NULL, lead_eval, NULL, NULL, sizeof(Lead), NULL, FuncFlagNone, noise_band_(2200, .65));
    func amp = highpass_(148, .73, lead);
    func cab = lowpass_(4100, .72, peak_(3100, 1.3, 1.21, peak_(1450, .85, .84, amp)));
    // Pull the echoes back a little as the runs get faster.
    func echo = add_(.29, mul_(-.14, rounded_env_(14, 17, 63, 66)));
    return reverb(_(right ? .458 : .37), echo, reverb_(right ? .028 : .019, .15, cab));
}

typedef struct
{
    double at, key, touch;
} BassNote;

// Each bar lands on the root. The other notes are replies to the lead.
static func bar(double root_hz, bool right, int energy, size_t count, const BassNote *replies)
{
    func root = _(root_hz);
    func events[1 + 2 * (count + 1)];
    events[0] = param(EvalParamTempoTick);
    for (size_t i = 0; i <= count; i++)
    {
        BassNote note = i ? replies[i - 1] : (BassNote){0, root_hz, .84};
        double end = i < count ? replies[i].at : 4;
        func hit = bass_fingerstyle_at_(_(note.key), note.touch, .30);
        events[1 + 2 * i] = _(note.at * beat);
        events[2 + 2 * i] = fade_out_((end - note.at) * beat, .055 * beat, hit);
    }
    func bass = seq_abs_create(ARRAY_ARGS(events));
    func chord = add(sine(mul_(2, root)), sine(mul_(right ? 2.994 : 3.008, root)), sine(mul_(4, root)));
    func strum = decay_(energy ? .96 : 2, lowpass_(2050, .72, distortion_(1.55, chord)));
    if (energy == 2)
        strum = loop_(2 * beat, fade_out_(2 * beat, .04 * beat, strum));
    return fade_out_(4 * beat, .04 * beat, add(mul_(.79 * pow(10., -3. / 20), bass), mul_(.32, strum)));
}

// Two-bar phrases. Leave room under the harmonics before the last climb.
static func drums(int energy)
{
    const char *kicks[] = {"9     6   7     8     7  6      ", "9     7  7  6   8  5  7   8   5 ", "9  5  8  7  6   9     8  6  7  6"};
    const char *snares[] = {"    7       8       7       8   ", "    8      28       8  2    9   ", "    9  2    8       9     3 8 45"};
    func kick = accents_(kicks[energy], beat / 4, kick_punch_touch);
    func snare = accents_(snares[energy], beat / 4, snare_deep_touch);
    func hat = accents_("7353635473536354", beat / 2, hihat_closed_touch);
    func top = energy == 2 ? accents_("7 5 6 5 8 5 6 5 ", beat / 2, ride_touch) : accents_("       4       5", beat / 2, hihat_open_touch);
    return loop_(8 * beat, add(kick, mul_(.92, snare), mul_(.28, hat), mul_(.23, top)));
}

static func backing(bool right)
{
    // clang-format off
#define BAR(key, energy, ...) bar(key, right, energy, ARGS_TYPE(BassNote, __VA_ARGS__))
    func rhythm = seq_fix_(4 * beat,
        // A rising fifth under the first bend. Walk up to G in the first breath.
        BAR(E2_,0, {1.5,B2_,.61}, {2.75,E2_,.62}),
        BAR(C2_,0, {1.5,G2_,.56}, {2.5,E2_,.65}, {3,Fs2_,.53}),
        BAR(G2_,0, {.75,D2_,.62}, {2.5,G2_,.60}),
        BAR(D2_,0, {.75,A1_,.58}, {2.5,D2_,.68}),
        BAR(A2_,1, {.75,E2_,.57}, {2.5,A2_,.7}, {3.5,B2_,.53}),
        BAR(C2_,1, {.75,G2_,.61}, {2.5,C2_,.68}),
        BAR(D2_,1, {.75,A1_,.63}, {2.25,D2_,.73}),
        BAR(B1_,1, {2.5,B1_,.67}),

        // Answer the sustained high B, then hold the floor under the taps.
        BAR(E2_,1, {.75,B1_,.63}, {1.5,E2_,.74}, {2,B2_,.58}),
        BAR(C2_,1, {.75,G2_,.62}, {2.5,C2_,.67}),
        BAR(A2_,1, {.75,E2_,.62}, {1.5,A2_,.72}),
        BAR(B1_,1, {2.5,B1_,.73}),
        BAR(E2_,2, {.75,B1_,.61}, {2.25,E2_,.72}),
        BAR(C2_,2, {.75,G2_,.64}, {1.75,C2_,.72}),
        BAR(A2_,2, {1.5,A2_,.70}, {3.5,B2_,.58}),
        BAR(B1_,2, {2.25,B1_,.71}),

        // Bring the opening figure back under the higher bend.
        BAR(E2_,1, {.75,B2_,.62}, {1.5,E2_,.7}, {3.25,D2_,.56}),
        BAR(C2_,1, {.75,G2_,.6}, {1.5,E2_,.64}, {2.25,C2_,.68}),
        BAR(G2_,0, {2.5,D2_,.5}),
        BAR(D2_,0, {.75,A1_,.55}, {2.25,D2_,.67}),
        BAR(A2_,2, {2.25,A2_,.70}),
        BAR(C2_,2, {1.75,G2_,.64}, {2.5,C2_,.69}),
        BAR(D2_,2, {.5,A1_,.57}, {1.75,D2_,.73}, {2.5,Fs2_,.57}),
        BAR(B1_,2, {1.5,B1_,.72}),

        // Descend under the last peak and leave the final bend alone.
        BAR(E2_,2, {.5,B2_,.63}, {1,G2_,.61}, {1.75,E2_,.71}),
        BAR(C2_,1, {.75,G2_,.6}, {2.25,C2_,.68}),
        BAR(D2_,1, {.75,A1_,.62}, {1.25,D2_,.66}, {3.5,Ds2_,.56}),
        BAR(E2_,0, {1.5,B1_,.53}, {2,E2_,.66}));
#undef BAR
    // clang-format on
    func kit = seq_abs(_(0), drums(0), _(16 * beat), drums(1), _(48 * beat), drums(2),
                       _(64 * beat), drums(1), _(72 * beat), mul_(.4, drums(0)), _(80 * beat), drums(2),
                       _(96 * beat), drums(1), _(108 * beat), add(kick_punch(), ride()));
    return delay_(pickup * beat, fade_out_(112 * beat, 3 * beat, add(rhythm, mul_(.86, kit))));
}

static func mix(bool right)
{
    return mul_(pow(10., -2.2 / 20), in_room(right, add(mul_(.66173, guitar(right)), mul_(.52, backing(right)))));
}

int main(int argc, char **argv)
{
    return cli_time_stereo(argc, argv, 76, mix(false), mix(true));
}
