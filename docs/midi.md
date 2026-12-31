# MIDI

The [voices demo](../demo/live/voices.c) plays four notes one at a time
and holds them to build a chord. The bass follows the last key pressed.
The piano plays all four.

```shell
./demo/live/voices.c --demo
```

`--demo` supplies the key presses, so you can try this without a keyboard.
The demo uses PortAudio for sound, PortMidi for MIDI support and SDL2
for the display. Drop `--demo` to play it from the default MIDI input.

## Connecting a keyboard

Run the inspector, then press a key or turn a knob.

```shell
./utils/inspect/midi.c
```

The inspector lists devices and prints events from the default input.
For each control you want to use, note the channel and `data1`.
Press Ctrl+C to exit.

| Event | `data1` | `data2` |
| --- | --- | --- |
| Note on | Note number | Velocity |
| Controller | Controller number | Value |

For a song without a display, add
[midi_run.h](../src/run/midi_run.h) to the [basic program](development.md#compiling-a-song)
and link with `-lm -lportaudio -lportmidi`. Use this as the body of `main`.

```c
    Midi keys = {0};
    func tone = decay_(.5, saw(C4));
    return play(mul_(.2, notes(&keys, tone)), midi(&keys));
```

`midi(&keys)` routes channel 1 to `keys`. Pass the same `Midi` to the
instrument and keep it alive until `play` returns. Middle C (note 60)
plays the written pitch. A note one octave higher doubles the frequency.

## Voices and velocity

Two instruments can follow the same channel with different voice counts.
Here's the sound from the voices demo.

```c
    Midi keys = {0};
    func bass = mono(&keys, bass_sub_color_(C2, 0));
    func piano = poly(&keys, 4, piano_electric(C4));
    return play(add(mul_(.4, bass), mul_(.25, piano)), midi(&keys));
```

[`poly`](../src/func/control/midi_keyboard.h) keeps the most recently
pressed keys that are still down. `mono` plays one and `notes` plays up
to ten. Hold two keys, then release the newer one. The bass returns
to the first key with a fresh attack. The piano's first note keeps its
envelope. All three shorthands use velocity as gain.

## Pads and knobs

For a single note number, `key` stops on release and `pad` rings out.
Here a pad triggers a kick on channel 10 while a knob on channel 1
controls how far the saw waves drift apart.

```c
    Midi keys = {0}, kit = {0};
    func range = share(knob_(&keys, 70, 0, .02));
    func tone = unison(5, range, saw(C4));
    func drums = pad(&kit, 41, bdrum());
    func song = add(mul_(.2, notes(&keys, tone)), drums);
    return play(song, midi(&keys, [10] = &kit));
```

Replace `70` and `41` with the controller and note numbers from the
inspector. [`share`](composition.md#sharing-a-signal) keeps one detune
setting running across all voices, even while no keys are down.

[`knob_`](../src/func/control/controls.h) maps the controller to the range
0 to 0.02. A full sweep takes 20 ms by default. Smaller moves take
proportionally less time. Use `knob_time(&keys, 70, _(0), _(.02), .05)`
for a 50 ms sweep. Zero or a negative duration disables smoothing.

For a filter cutoff, `knob_ex_(&keys, 70, 100, 10000)` puts 1,000 Hz
halfway through the knob's travel. Both endpoints must be positive.
`knob_ex_time` sets the sweep time. The target changes exponentially
with knob position, and the signal ramps linearly to that target.

The [MIDI demo](../demo/live/midi.c) shows the held notes, drum attacks
and eight knobs in separate [views](live.md#visualization). Run it with
simulated input to see how the controls affect the sound.

```shell
./demo/live/midi.c --demo
```
