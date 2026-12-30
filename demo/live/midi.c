//usr/bin/gcc "$0" -o bin/demo_midi -Wall -Wextra -O3 -lm -lportaudio -lportmidi -lSDL2 && ./bin/demo_midi "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/midi_run.h"
#include "../../src/run/play.h"
#include "../../src/run/viz.h"

// Feed the same queue as the MIDI device when no keyboard is handy.
typedef struct
{
    MidiChannels channels;
    double next;
    int step;
} Demo;

static csRunOrError demo_tick(void *context)
{
    static const int pads[] = {41, 42, 40, 42};
    static const int melody[] = {60, 64, 67, 71, 69, 66, 62, 57};
    static const int range[] = {62, 66, 105, 115, 96, 110, 112, 16};
    Demo *demo = context;
    double now = time_sec();
    if (now >= demo->next)
    {
        int i = demo->step;
        for (int j = 0; j < 8; j++)
        {
            double position = .5 + .45 * sin(.18 * i + j);
            midi_input_send(&demo->channels, MidiTypeController, 0, 70 + j, (uint8_t)(position * range[j]));
        }
        midi_input_send(&demo->channels, MidiTypeNoteOff, 0, melody[(i + 5) % 8], 0);
        midi_input_send(&demo->channels, MidiTypeNoteOn, 0, melody[i % 8], 38 + 10 * (i % 3));
        midi_input_send(&demo->channels, MidiTypeNoteOn, 9, pads[i % 4], i % 4 ? 75 : 33);
        demo->step = (i + 1) % 32;
        demo->next = now + .24;
    }
    return (csRunOrError){.run = csContinue};
}

int main(int argc, char **argv)
{
    static Trace lpf_trace, hpf_trace, drive_trace, level_trace;
    static Trace detune_trace, time_trace, decay_trace, gain_trace;
    static Trace snare_trace, kick_trace, hat_trace, mix;
    Midi keys = {0}, kit = {0};
    func lpf = observe(&lpf_trace, knob_ex_(&keys, 70, 20000, 1));
    func hpf = observe(&hpf_trace, knob_ex_(&keys, 71, 1, 20000));
    func drive = observe(&drive_trace, knob_(&keys, 72, 0, 2));
    func level = observe(&level_trace, knob_(&keys, 73, -10, 0));
    func detune = observe(&detune_trace, knob_ex_(&keys, 74, .001, 1));
    func time = observe(&time_trace, knob_(&keys, 75, 0, .5));
    func decay = observe(&decay_trace, knob_ex_(&keys, 76, .01, .99));
    func gain = observe(&gain_trace, knob_(&keys, 77, 1, 10));

    func note = octaves(-4, share(level), unison(5, share(detune), saw(C4)));
    func synth = notes(&keys, note);
    synth = distortion(drive, bend_(&keys, 1.06, synth));
    synth = highpass(hpf, ONE, synth);
    synth = lowpass(lpf, ONE, synth);
    synth = mul(gain, reverb(time, decay, synth));

    func snare_hit = observe(&snare_trace, pad(&kit, 40, snare()));
    func kick = observe(&kick_trace, pad(&kit, 41, bdrum()));
    func hat = observe(&hat_trace, pad(&kit, 42, hihat()));
    func song = add(mul_(.2, synth), mul_(5, add(snare_hit, kick, hat)));

    VizPanel hits = column(
        row(plot(&kick_trace, "kick"), attack(&kick_trace, "kick")),
        row(plot(&snare_trace, "snare"), attack(&snare_trace, "snare")),
        row(plot(&hat_trace, "hat"), attack(&hat_trace, "hat")));
    VizPanel knobs = column(
        row(gauge_(&lpf_trace, "lowpass", 1, 20000), gauge_(&hpf_trace, "highpass", 1, 20000)),
        row(gauge_(&drive_trace, "distort", 0, 2), gauge_(&level_trace, "octaves", -10, 0)),
        row(gauge_(&detune_trace, "detune", .001, 1), gauge_(&time_trace, "rev-time", 0, .5)),
        row(gauge_(&decay_trace, "rev-decay", .01, .99), gauge_(&gain_trace, "gain", 1, 10)));
    RunLoop view = viz(tab("mix", piano_keys(keys.down), scope(&mix, "mix"), spectrogram(&mix, "mix")), tab("drums", hits), tab("knobs", knobs, scope(&mix, "mix")));

    Demo demo = {.channels.channel = {[1] = &keys, [10] = &kit}};
    RunLoop input = argc > 1 && !strcmp(argv[1], "--demo")
                        ? (RunLoop){.tick = demo_tick, .context = &demo}
                        : midi_run(demo.channels);
    return play(observe(&mix, song), input, view);
}
