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
            midi_input_send(&demo->channels, now, MidiTypeController, 0, 70 + j, position * range[j]);
        }
        midi_input_send(&demo->channels, now, MidiTypeNoteOff, 0, melody[(i + 5) % 8], 0);
        midi_input_send(&demo->channels, now, MidiTypeNoteOn, 0, melody[i % 8], 38 + 10 * (i % 3));
        midi_input_send(&demo->channels, now, MidiTypeNoteOn, 9, pads[i % 4], i % 4 ? 75 : 33);
        demo->step = (i + 1) % 32;
        demo->next = now + .24;
    }
    return (csRunOrError){.run = csContinue};
}

int main(int argc, char **argv)
{
    Midi keys = {0}, kit = {0};
    func lpf = label("lowpass", knob_ex_(&keys, 70, 20000, 1));
    func hpf = label("highpass", knob_ex_(&keys, 71, 1, 20000));
    func drive = label("distort", knob_(&keys, 72, 0, 2));
    func level = label("octaves", knob_(&keys, 73, -10, 0));
    func detune = label("detune", knob_ex_(&keys, 74, .001, 1));
    func time = label("rev-time", knob_(&keys, 75, 0, .5));
    func decay = label("rev-decay", knob_ex_(&keys, 76, .01, .99));
    func gain = label("gain", knob_(&keys, 77, 1, 10));

    func note = octaves(-4, share(level), unison(5, share(detune), saw(C4)));
    func synth = notes(&keys, note);
    synth = distortion(drive, bend_(&keys, 1.06, synth));
    synth = highpass(hpf, ONE, synth);
    synth = lowpass(lpf, ONE, synth);
    synth = mul(gain, reverb(time, decay, synth));

    func snare_hit = label("snare", pad(&kit, 40, snare()));
    func kick = label("kick", pad(&kit, 41, bdrum()));
    func hat = label("hat", pad(&kit, 42, hihat()));
    func song = add(mul_(.2, synth), mul_(5, add(snare_hit, kick, hat)));

    VizPanel hits = column(
        row(plot(kick), attack(kick)),
        row(plot(snare_hit), attack(snare_hit)),
        row(plot(hat), attack(hat)));
    VizPanel knobs = column(
        row(gauge_(lpf, 1, 20000), gauge_(hpf, 1, 20000)),
        row(gauge_(drive, 0, 2), gauge_(level, -10, 0)),
        row(gauge_(detune, .001, 1), gauge_(time, 0, .5)),
        row(gauge_(decay, .01, .99), gauge_(gain, 1, 10)));
    RunLoop view = viz(tab("mix", piano_keys(keys.down), scope(viz_mix()), spectrogram(viz_mix())), tab("drums", hits), tab("knobs", knobs, scope(viz_mix())));

    Demo demo = {.channels.channel = {[1] = &keys, [10] = &kit}};
    RunLoop input = argc > 1 && !strcmp(argv[1], "--demo")
                        ? (RunLoop){.tick = demo_tick, .context = &demo}
                        : midi_run(demo.channels);
    return play(song, input, view);
}
