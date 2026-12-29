//usr/bin/gcc "$0" -o bin/demo_midi -Wall -Wextra -O3 -lm -lportaudio -lportmidi -lSDL2 && ./bin/demo_midi "$@"; exit $?
#include "../../src/func/all.h"
#include "../../src/run/midi_run.h"
#include "../../src/run/play.h"
#include "../../src/run/viz.h"

#define PITCH_SHIFT_SEMITONES (-12)

int main(void)
{
    Midi keys = {0}, kit = {0};
    func lpf_knob = gauge("lpf", knob_ex_(&keys, 70, 20000, 1));
    func hpf_knob = gauge("hpf", knob_ex_(&keys, 71, 1, 20000));
    func distortion_knob = gauge("distort", knob_(&keys, 72, 0, 2));
    func octaves_knob = gauge("octaves", knob_(&keys, 73, -10, 0));
    func detune_knob = gauge("detune", knob_ex_(&keys, 74, .001, 1.0));
    func reverb_time = gauge("rev-time", knob_(&keys, 75, 0, .5));
    func reverb_decay = gauge("rev-decay", knob_ex_(&keys, 76, .01, .99));
    func post_gain = gauge("gain", knob_(&keys, 77, 1, 10));
    func note = saw(C0);
    note = unison(5, detune_knob, note);
    note = octaves(-4, octaves_knob, note);
    func synth = midi_keyboard_shift_(1, PITCH_SHIFT_SEMITONES, note);
    synth = bend_(&keys, 1.06, synth);
    synth = distortion(distortion_knob, synth);
    synth = highpass(hpf_knob, _(1), synth);
    synth = lowpass(lpf_knob, _(1), synth);
    synth = reverb(reverb_time, reverb_decay, synth);
    synth = mul(post_gain, synth);
    func drums = add(pad(&kit, 40, snare()), pad(&kit, 41, bdrum()), pad(&kit, 42, hihat()));
    func all = add(mul_(.2, synth), mul_(5, drums));
    return play(all, midi(&keys, [10] = &kit), viz());
}
