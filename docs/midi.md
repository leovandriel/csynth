# MIDI

CSynth supports MIDI input through
[PortMidi](https://github.com/PortMidi/portmidi). Include
[midi_run.h](../src/run/midi_run.h) and link with `-lm -lportaudio -lportmidi`.

Use one `Midi` per channel. Connect channel 1 to the default device with
`midi(&keys)`. Middle C plays the written pitch. Each note has its own
envelope and velocity.

```c
    Midi keys = {0};
    func tone = decay_(.5, saw(C4));
    return play(notes(&keys, tone), midi(&keys));
```

## Voices and velocity

Two instruments can play the same channel with different voice counts.
Try [voices](../demo/live/voices.c) with `./demo/live/voices.c --demo` to
watch the bass follow one key while the piano builds a chord.

```c
    Midi keys = {0};
    func bass = mono(&keys, bass_sub_color_(C2, 0));
    func piano = poly(&keys, 4, piano_electric(C4));
    return play(add(mul_(.4, bass), mul_(.25, piano)), midi(&keys));
```

`poly` plays the most recently pressed keys that are still down. `mono`
plays one and `notes` plays up to ten. Releasing a key can bring back an
older held note with a fresh attack. Notes that keep playing retain their
envelopes. These shorthands apply velocity as gain.

When velocity shapes the tone, give `notes_voice` the same kind of function
you'd pass to `accents_`. The [piano](../demo/func/control/midi_keyboard.c)
controls its own volume. Each voice gets its own `touch` signal from 0 to 1.
Keep that signal inside the voice, since `share` runs outside the voices.

```c
static func piano(func touch)
{
    return piano_electric_touch(C4, touch);
}

int main(void)
{
    Midi keys = {0};
    func live = notes_voice(&keys, piano);
    func backing = accents_("9 3 6 3 ", .125, piano);
    return play(add(live, backing), midi(&keys));
}
```

## Pads and knobs

A `key` stops on release and a `pad` rings out. Route the drum pads on
channel 10 separately and share one detune knob across all voices.

```c
    Midi keys = {0}, kit = {0};
    func range = share(knob_(&keys, 70, 0, .02));
    func tone = unison(5, range, saw(C4));
    func drums = pad(&kit, 41, bdrum());
    return play(add(notes(&keys, tone), drums), midi(&keys, [10] = &kit));
```

Here [knob_](../src/func/control/controls.h) maps controller 70 on channel 1
to the range 0 to 0.02. By default, a full turn takes 20 ms to smooth out,
regardless of note pitch. Smaller moves take proportionally less time.
Use `knob_time(&keys, 70, _(0), _(.02), .05)` for a 50 ms sweep. A duration of
zero or less disables smoothing. `knob_ex_time` maps each controller
value to an exponential target between two positive endpoints, then
ramps linearly to that target.

In the above example, you might need to use a different channel or control
number. To get an overview of available MIDI devices and mapping of every key,
knob, or pad, run:

```shell
./utils/inspect/midi.c
```

The [live demo](../demo/live/midi.c) labels the signals going into the synth
so you can watch the knobs and drum attacks with `viz`. Run it with
`--demo` to send simulated messages through the same input queue.
