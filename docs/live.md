# Playing live

## Computer keyboard

Include [terminal_run.h](../src/run/terminal_run.h) alongside `play.h` to play
the [computer keyboard](../demo/live/keyboard.c). The bottom row starts at Z.

```c
    Keys keys = {0};
    func melody = typing(&keys, decay_(.5, sine(C4)));
    func kick = tap(&keys, ' ', bdrum());
    return play(add(melody, kick), computer(&keys));
```

`presses(&keys, ' ')` counts space bar presses. Use it as the index in
`pick` to switch sounds. For a drum hit, `tap` uses `changed` to turn each
new count into a pulse and `restart` to start the sound on that pulse.
Both `tap` and `pad` remember the last count across resets. They check it
only when sampled, so one or more hits during a rest trigger once when
the sound resumes.

Use `viz_keys(&keys, ...)` with [visualization panels](../src/run/viz.h)
to read keys from both the window and the terminal. Use `computer(&keys)`
for terminal input alone.

Keep `Keys` and `Midi` alive until `play` returns. Live input goes through
a queue. The audio thread updates only the destination you supplied before
sampling the next block. In your own render loop you can update a variable between samples
and read it with [field](../demo/func/gen/field.c).

Use `presses` as an index. [pick](../demo/func/control/selector.c) wraps around
and advances only the selected input. To [pause](../demo/func/control/pause.c)
a sound, pick between it and silence. To [mute](../demo/func/control/mute.c)
it while it keeps playing, change its gain instead.

```c
    Keys keys = {0};
    func voice = pick(presses(&keys, ' '), sine(A3), sine(A4), sine(A5));
    return play(mute(&keys, 'm', voice), computer(&keys));
```

`toggle(&keys, 'x')` starts at zero and alternates between one and zero.
The [looper](../demo/func/control/looper.c) records while its first input is
positive and plays back otherwise. For example, `looper_(toggle(&keys, '1'), 2, synth)`
records a two-second loop. A new take clears the old one and keeps time.
For [pitch steps](../demo/func/control/stepper.c), subtract the counts of two keys.

## Recording and replay

[Record terminal presses](../demo/func/control/track.c) with
`play(melody, computer_record(&keys, "output/keys.rec"))`. The file contains
only presses accepted by this terminal reader, excluding programmed presses.
[Replay](../demo/func/control/replay.c) the same presses on another instrument
by passing the same `Keys` to the recording and the instrument.

```c
    Keys keys = {0};
    func melody = typing(&keys, decay_(.18, triangle(C4)));
    return play(replay(&keys, "output/keys.rec", melody));
```

For a [programmed press](../demo/func/control/actuate.c), put
`actuate(&keys, 'q')` before `tap(&keys, 'q', drum)` in `add`. The press
fires once and can fire again after a reset. Both `actuate` and `replay`
update the same counts that `presses` reads.

## Terminal input and output

`Keys` counts ASCII characters and ignores escape sequences such as arrow
keys. To inspect the raw codes your terminal sends, run

```shell
./utils/inspect/terminal.c
```

## Visualization

Use [observe](../demo/func/monitor/observe.c) to copy a signal's values and
sampler times into a [Trace](../src/util/trace.h). It passes the signal through
unchanged. A skipped evaluation leaves a gap. Each use writes to the same
trace, so give independent voices separate traces.

Zero-initialize each trace and keep it alive for its writer and reader.
One thread writes and one reads. The buffer holds 4096 points and drops
new arrivals when full so the audio thread never waits for the reader.

For live visualization, include [viz.h](../src/run/viz.h) and link with `-lSDL2`.
Pass the same trace to the composition and its panels. The name belongs to
the panel. The [values demo](../demo/live/values.c) writes points directly
without a sampler or audio device.

```c
    static Trace bass;
    func song = observe(&bass, saw(A2));
    play(mul_(.3, song), viz(row(plot(&bass, "bass"), spectrogram(&bass, "bass"))));
```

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

Panels stack vertically. Use `row(...)` for side-by-side panels and
`tab("name", ...)` for separate layouts, as in the [breakbeat demo](../demo/live/viz.c).
Click a tab or press Tab or Shift+Tab to switch. Closing the window leaves
playback running. Press Esc or Ctrl+C to stop.

In the breakbeat demo, press Shift+Tab from the overview to jump to
[Silk](../demo/live/silk.h). Its custom `draw` function turns the last
bar of the left channel into trails of light.

In the [mixer](../demo/live/mixer.c), each slider sets a number and each
button sends a press to the same `Keys` as the keyboard. Press D or B to
mute the drums or bass while both keep time. Space pauses and resumes both
parts. R restarts the phrase, keeping the levels and mutes. If paused,
the phrase starts over when you resume.

```c
    Keys keys = {0};
    double level = .8;
    func gain = slope_(200, mute(&keys, 'm', field(&level)));
    static Trace mix;
    RunLoop view = viz_keys(&keys, scope(&mix, "mix"),
                            row(slider("level", &level), button("mute [m]", 'm')));
    return play(observe(&mix, mul(gain, music)), view);
```

Initialize the slider value between 0 and 1 before playback and keep it
alive until playback ends. The slider writes in steps of .01 on the audio
thread. Read it with `field`. A slider alone works with `viz`. Buttons
need `viz_keys`.

For a terminal readout, include [report.h](../src/run/report.h). Each
`report_run` reads one trace and prints changes up to ten times per second.
The [filter demo](../demo/func/filter/biquad.c) reports two controls. Give a
terminal report and a visualization separate traces if you need both.

```c
    static Trace level;
    play(observe(&level, song), report_run(stderr, &level, "level"));
```
