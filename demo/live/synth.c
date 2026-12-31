//usr/bin/gcc "$0" -o bin/demo_synth -Wall -Wextra -O3 -lm -lportaudio -lSDL2 && ./bin/demo_synth "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/perf.h"
#include "../../src/run/viz.h"

// Mix a sub-octave, two close fundamentals and nine upper partials.
static const struct
{
    const char *name;
    double ratio, gain;
} glass[] = {
    {"sub", .5, 0},
    {"root", 1, .7},
    {"twin", 1.004, .3},
    {"2x", 2.01, .26},
    {"3x", 3, 0},
    {"4x", 4.03, .14},
    {"5x", 5, 0},
    {"6x", 6, 0},
    {"7x", 6.98, .07},
    {"8x", 8, 0},
    {"9x", 9, 0},
    {"10x", 10, 0},
};

static void glass_shape(size_t count, Partial *parts, CS_UNUSED size_t controls, const double *gains)
{
    for (size_t i = 0; i < count; i++)
    {
        parts[i] = (Partial){.ratio = glass[i].ratio, .gain = gains[i]};
    }
}

int main(int argc, char **argv)
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--perf")))
    {
        fprintf(stderr, "Usage: %s [--perf]\n", argv[0]);
        return 1;
    }

    // C4 to B4 on the lower row, C5 to C6 on the upper row.
    static const char keymap[] = "zsxdcvgbhnjmq2w3er5t6y7ui";
    Keys keys = {0};
    static Trace mix;
    double wheel = 0, rise = .16, fall = .42, tone = .58, resonance = .25;
    double vibrato = 0, vib_rate = .5, tremolo = 0, trem_rate = .35;
    double drive = 0, echo = .36, volume = .55;

    double gains[ARRAY_SIZE(glass)];
    VizPanel levels[ARRAY_SIZE(glass)];
    func angle = phase(C4);
    func inputs[2 + ARRAY_SIZE(glass)] = {angle, ZERO};
    for (size_t i = 0; i < ARRAY_SIZE(glass); i++)
    {
        gains[i] = glass[i].gain;
        levels[i] = dial(glass[i].name, &gains[i]);
        // Smooth each dial once, at the same speed for every pitch.
        inputs[i + 2] = share(slope_(80, field(&gains[i])));
    }
    func sound = partials_at_create(ARRAY_SIZE(glass), glass_shape, ARRAY_ARGS(inputs));
    func onset = lerp_(.003, .25, sq(field(&rise)));
    func release = lerp_(.012, .8, sq(field(&fall)));
    func notes[sizeof(keymap) - 1];
    for (size_t i = 0; i < ARRAY_SIZE(notes); i++)
    {
        unsigned char key = (unsigned char)keymap[i];
        // Give even a press and release in the same audio block a short attack.
        func gate = max(field(&keys.down[key]), tap(&keys, key, rect_env_(0, .04)));
        func level = lag(onset, release, gate);
        // Keep phase running through rests. Skip the partials once the release fades out.
        func wave = pick(step_op_(1e-7, level), ZERO, mul(level, sound));
        notes[i] = let(level, pitch_shift_(i / 12., let(angle, wave)));
    }

    func bend_amount = mul_(2. / 12, slope_(60, field(&wheel)));
    func vibrato_wave = sine(lerp_(1, 10, field(&vib_rate)));
    func wobble = mul(_(.04), slope_(20, field(&vibrato)), vibrato_wave);
    func chord = let(onset, release, add_create(ARRAY_ARGS(notes)));
    func voices = pitch_shift(add(bend_amount, wobble), chord);
    func cutoff = lerp_(350, 5200, sq(slope_(12, field(&tone))));
    func q = lerp_(.6, 3.8, sq(slope_(12, field(&resonance))));
    func filtered = lowpass(cutoff, q, voices);
    func tremolo_wave = sine(lerp_(.5, 12, field(&trem_rate)));
    func pulse = lerp(ONE, lerp_(.5, 1, tremolo_wave), slope_(20, field(&tremolo)));
    func echoes = reverb(_(.28), mul_(.7, slope_(10, field(&echo))), mul(pulse, filtered));
    func gain = lerp_(.48, 4, sq(slope_(20, field(&drive))));
    func output = mul(slope_(60, field(&volume)), tanh_fast(mul(gain, echoes)));

    VizPanel partial_mix = viz_group(true, ARRAY_ARGS(levels));
    VizPanel controls = row(bend_wheel(&wheel), dial("attack", &rise), dial("release", &fall),
                            dial("tone", &tone), dial("reso", &resonance),
                            dial("vibrato", &vibrato), dial("v rate", &vib_rate),
                            dial("tremolo", &tremolo), dial("t rate", &trem_rate),
                            dial("drive", &drive), dial("echo", &echo), dial("volume", &volume));
    VizPanel magnitude = spectrum_(&mix, "dB", 5200);
    magnitude.color = 0xffb39fff;
    RunLoop view = viz_keys(&keys,
                            row(scope(&mix, "glass"), magnitude, spectrogram_(&mix, "notes", 5200)),
                            column(partial_mix, controls),
                            keybed(keymap));
    func song = observe(&mix, output);
    return argc == 2 ? play_perf(song, view) : play(song, view);
}
