# Playing live

## Computer keyboard

Run the [keyboard demo](../demo/live/keyboard.c) from the repository root.

```shell
./demo/live/keyboard.c
```

Play notes with `z s x d c v …`. Space switches between electric piano
and saw synth. Use `q w e` for kick, snare and hi-hat. Esc quits.

To make your own keyboard, add [terminal_run.h](../src/run/terminal_run.h)
to the [basic program](development.md#compiling-a-song). In this version
Space plays a kick.

```c
    Keys keys = {0};
    func melody = typing(&keys, decay_(.5, sine(C4)));
    func kick = tap(&keys, ' ', bdrum());
    return play(add(mul_(.3, melody), kick), computer(&keys));
```

`computer` reads presses from the terminal. `typing` starts on the
written pitch at Z and goes up a semitone per key. Each press starts
a sound, so give it an envelope if you want it to die away. The [window](#playing-held-notes)
can also track releases. For velocity, see [MIDI](midi.md).

## Switching sounds

`presses(&keys, ' ')` counts space bar presses. Here each press moves
to the next octave and `m` mutes the sound.

```c
    Keys keys = {0};
    func voice = pick(presses(&keys, ' '), sine(A3), sine(A4), sine(A5));
    return play(mute(&keys, 'm', voice), computer(&keys));
```

[`pick`](../demo/func/control/selector.c) wraps around and advances only
the selected input. To [pause](../demo/func/control/pause.c) a sound,
pick between it and silence. To [mute](../demo/func/control/mute.c)
it while it keeps playing, change its gain.
For [pitch steps](../demo/func/control/stepper.c), subtract the counts of two keys.

For a drum hit, `tap` uses `changed` to turn each new count into a pulse
and `restart` to start the sound on that pulse. Both `tap` and MIDI `pad`
remember the last count across resets. One or more hits during a rest
trigger once when the sound resumes.

Keep `Keys` and `Midi` alive until `play` returns. Input goes through a
queue. The audio thread applies the changes before sampling the next
block. In your own render loop you can update a number between samples
and read it with [`field`](../demo/func/gen/field.c).

## Recording and replay

Record a few notes, press Esc, then replay them on a different instrument.

```shell
./demo/func/control/track.c
./demo/func/control/replay.c output/keys.rec
```

[`computer_record(&keys, "output/keys.rec")`](../demo/func/control/track.c)
saves the presses accepted by the terminal reader. It leaves out programmed
presses. To [replay](../demo/func/control/replay.c) the timing and keys,
pass the same `Keys` to `replay` and the new instrument.

```c
    Keys keys = {0};
    func melody = typing(&keys, decay_(.18, triangle(C4)));
    return play(replay(&keys, "output/keys.rec", melody));
```

For a [programmed press](../demo/func/control/actuate.c), put
`actuate(&keys, 'q')` before `tap(&keys, 'q', drum)` in `add`. The press
fires once and can fire again after a reset.

To loop the audio itself, use
[`looper_(toggle(&keys, '1'), 2, synth)`](../demo/func/control/looper.c).
`toggle` starts at zero. Press `1` to record into a two-second loop. The next
press switches to playback. A new take clears the old one and keeps time.

## Terminal input

The terminal reader counts ASCII key presses and ignores escape sequences
such as arrow keys. To inspect the raw codes your terminal sends, run

```shell
./utils/inspect/terminal.c
```

## Visualization

The [breakbeat demo](../demo/live/viz.c) shows the mix and its individual
parts. It uses SDL2 for the window and PortAudio for sound.

```shell
./demo/live/viz.c
```

Panels stack vertically. Use `row(...)` for side-by-side panels and
`tab("name", ...)` for separate layouts.
Click a tab or press Tab or Shift+Tab to switch. Closing the window leaves
playback running. Press Esc or Ctrl+C to stop.

In the breakbeat demo, press Shift+Tab from the overview to jump to
[Silk](../demo/live/silk.h). Its custom `draw` function turns the last
bar of the left channel into trails of light.

### Watching a signal

Use [observe](../demo/func/monitor/observe.c) to copy a signal's values and
sampler times into a [Trace](../src/util/trace.h). It passes the signal through
unchanged. A skipped evaluation leaves a gap.
Place `observe` after effects that read ahead. Give independent voices
separate traces.

Zero-initialize each trace and keep it alive for its writer and reader.
Here `static` does the initialization and keeps the buffer off the stack.
One thread writes and one reads. When the buffer fills up, it drops
new points so the audio thread can keep playing.

For live visualization, include [viz.h](../src/run/viz.h) and link with `-lSDL2`.
Pass the same trace to the composition and its panels. The name belongs to
the panel. The [values demo](../demo/live/values.c) writes points directly
without a sampler or audio device.

```c
    static Trace bass;
    func song = observe(&bass, saw(A2));
    RunLoop view = viz(row(plot(&bass, "bass"), spectrogram(&bass, "bass")));
    return play(mul_(.3, song), view);
```

Panels sharing a trace use the same color by default. To give one panel
a different color, set its `color` before passing it to `viz`, as in
`magnitude.color = 0xffb39fff;` in the [synth](../demo/live/synth.c).

Each view drains its traces once for all tabs. Plots show four seconds by
default and follow the newest point. When all writers rest, the view holds
still. Use `tab_time("drums", BAR, ...)` to change the duration for one tab.
Scopes and frequency panels expect evenly spaced samples. Give each stereo
channel its own trace. To see a mix, observe the sum at the desired gain.
The demo pieces accept `--viz` when built with SDL2. It shows each
channel before the player applies output gain or clipping.

Use [gauge](../demo/func/monitor/gauge.c) to read a trace's latest value.
`gauge_(&gain, "gain", 0, 1)` adds a bar showing where it falls in the range.
The [MIDI demo](../demo/live/midi.c) uses `piano_keys(keys.down)` to show held notes
and their velocities on the Mix tab. The Knobs tab shows all eight controls.

### Sliders, buttons and dials

```shell
./demo/live/mixer.c
```

In the [mixer](../demo/live/mixer.c), each slider sets a number and each
button sends a press to the same `Keys` as the keyboard. Press D or B to
mute the drums or bass while both keep time. Space pauses and resumes both
parts. R restarts the phrase, keeping the levels and mutes. If paused,
the phrase starts over when you resume.

Here's a smaller version with one slider and a mute button. `slope_`
smooths the gain changes to avoid clicks.

```c
    Keys keys = {0};
    double level = .8;
    func music = loop_(.5, decay_(.12, sine(A3)));
    func gain = slope_(200, mute(&keys, 'm', field(&level)));
    static Trace mix;
    RunLoop view = viz_keys(&keys, scope(&mix, "mix"),
                            row(slider("level", &level), button("mute [m]", 'm')));
    return play(observe(&mix, mul(gain, music)), view);
```

Initialize sliders and dials between 0 and 1 and keep their values alive
until playback ends. Both write in steps of .01 on the audio thread.
Read them with `field`. Drag a `dial("level", &level)` up or right to
increase it. A `bend_wheel(&wheel)` starts at zero, moves vertically
from -1 to 1 and returns to zero on release.

Sliders, dials and bend wheels work with `viz`. Buttons need `viz_keys`,
which reads presses from both the terminal and the window.

### Playing held notes

Pass `keybed(KEYBOARD_KEYS)` to `viz_keys` to play the same notes as
`typing`. Drag across the keys or hold several letters for a chord.
You can supply your own key map with one character per semitone starting
on C. Keep the map alive until playback ends.

The window counts each press once and keeps `keys.down['z']` at 1 while
Z is held. Use `field(&keys.down['z'])` to read it. Terminal input only
sends presses.

Try the [synth](../demo/live/synth.c) with the window focused.

```shell
./demo/live/synth.c
```

If playback crackles, run `./demo/live/synth.c --perf`. Press Esc to
see the totals. The [playback report](development.md#measuring-playback)
shows how much time the synth spent rendering each block and whether
PortAudio reported output underflows.

Play the white keys with `Z X C V B N M` then `Q W E R T Y U I`. The black
keys are `S D G H J` and `2 3 5 6 7`. Z, Q and I play C4, C5 and C6.
The synth combines each held value with a short `tap` so a press and
release between audio blocks still makes a sound.

The upper row of dials mixes individual tones. Hold Z and turn up `sub`
to add an octave below the note. Turn down `twin` to hear the slow
beating disappear. On the lower row, bend changes pitch by up to two
semitones each way. Raise `vibrato` or `tremolo` before trying the speed
dials, `v rate` and `t rate`.

### Terminal readout

For a readout without SDL2, add [report.h](../src/run/report.h) to the
[basic program](development.md#compiling-a-song). `report_run` reads
one trace and prints changes up to ten times per second.
The [filter demo](../demo/func/filter/biquad.c) reports two controls. Give a
terminal report and a visualization separate traces if you need both.

```c
    static Trace pitch;
    func hz = observe(&pitch, kr_range_(220, 440, sine_(.25)));
    return play(mul_(.3, sine(hz)), report_run(stderr, &pitch, "Hz"));
```
