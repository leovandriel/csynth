# CSynth <img src="logo.jpg" width="25%" align="right" alt="">

_A simple synth in C._

CSynth is a collection of functions for making music in C. The idea is to
write music much like you'd write a script, using simple mathematical
functions to build sounds, instruments and compositions.<br clear="right">

## Usage

Each C file in [demo](demo) is executable. Try running `beep.c` from the
repository root.

```shell
./demo/tutorial/beep.c
```

This requires GCC (or Clang) and [PortAudio](https://www.portaudio.com/).
You can also use CSynth without PortAudio by replacing [play.h](src/run/play.h)
with [writer.h](src/io/writer.h) and `play(..)` with `write_mono(..)`.
The following example writes to `output/beep.wav`.

```shell
./demo/tutorial/beep_wav.c
```

Play electric piano with `z s x d c v …`. Press `Space` to switch between
piano and saw synth. Use `q w e` for kick, snare and hi-hat, and `Esc` to quit.

```shell
./demo/live/keyboard.c
```

Watch a synth, drum pads and eight knobs in the MIDI demo (requires PortMidi
and SDL2). Omit `--demo` to play it with a MIDI keyboard.

```shell
./demo/live/midi.c --demo
```

Watch a breakbeat as it plays (requires SDL2). Click the Drums tab to compare
one bar of each instrument with the first 40 ms of its latest hit.

```shell
./demo/live/viz.c
```

<img src="demo/live/viz.png" width="560" alt="Kick, snare and hi-hat waveforms with each drum’s latest attack enlarged">

## Tutorial

To make music in CSynth, you can combine basic (mathematical) functions to
create sounds, instruments, and compositions. Let's create a single note with
reverb. 

Start by writing a minimal C program that plays a 440 Hz sine wave:

```c
#include "./src/func/all.h"
#include "./src/run/play.h"

int main(void)
{
    return play(sine(A4));
}
```

Save this as `song.c` in the repository root and run
`gcc song.c -o bin/song -lm -lportaudio && ./bin/song` (Ctrl+C to stop).
Or run the included example.

```shell
./demo/tutorial/tone.c
```

Taking a closer look, there are three pieces here: the `A4` constant represents
440 Hz, `sine` generates a sine wave at that frequency, and `play` samples the
sine function to your speakers.

While experimenting, you can have CSynth recompile and play your song
every time you save.

```shell
./utils/reload.c song.c -lm -lportaudio
```

Try changing `A4` to `C5` in `song.c` and save.

To turn the continuous tone into a 0.3 second note, replace the body of
`main` with the following code to add a rectangular envelope.

```c
    func tone = sine(A4);
    func note = rect_(0, .3, tone);
    play(note);
```

This adds `rect`, which multiplies `tone` by 1 during the interval [0, 0.3] and
0 elsewhere, resulting in a 0.3 second A4 note. We also use `func` to declare
the variables `tone` and `note`, allowing us to split things across two lines.

Notice the underscore `_`. Many functions have a shorthand ending in `_` that
lets you pass in numbers instead of functions. For example, `rect_(0, .3, tone)`
is short for `rect(_(0), _(.3), tone)`.

Next, place the note in a 1.5 second loop:

```c
    func tone = sine(A4);
    func note = rect_(0, .3, tone);
    func looped = loop_(1.5, note);
    play(looped);
```

Finally, add reverb (interval 0.4s, decay 0.2):

```c
    func tone = sine(A4);
    func note = rect_(0, .3, tone);
    func looped = loop_(1.5, note);
    func revved = reverb_(.4, .2, looped);
    play(revved);
```

Or, to make it more compact:

```c
    play(reverb_(.4,.2,loop_(1.5,rect_(0,.3,sine(A4)))));
```

This should sound like
[tutorial.mp3](demo/tutorial/tutorial.mp3).

## Demos

- [tutorial](demo/tutorial) follows the steps above and shows how to write a WAV file.
- [func](demo/func) mirrors [src/func](src/func) with a runnable example for each function header.
- [live](demo/live) lets you play instruments with your computer keyboard or a MIDI controller.
- [sketches](demo/sketches) explores ideas like guitar strumming and stereo panning.
- [pieces](demo/pieces) contains complete compositions such as [Window Seat](demo/pieces/window_seat.c).

If you run into audio issues, run the following to get an overview of all audio
devices:

```shell
./utils/inspect/audio.c
```

## Functions

Functions are the building blocks of CSynth. They can be combined freely,
including nesting of functions in unconventional ways. The tutorial started with
`play(sine(A4))`, but you can also:

```c
    play(sine(mul(A4, sine_(1))));
```

Or even:

```c
    play(sine(mul(A4, sine(sine(sine_(1))))));
```

Audio and control signals use the same `func` type. The helpers
[ar and kr](src/func/op/ops.h) scale the input between ranges. `kr` maps
[−1, 1] to [0, 1] and `ar` does the reverse. Here `kr_scale` maps the slow
sine wave to a frequency between 0 and 440 Hz.

```c
    play(sine(kr_scale(A4, sine_(1))));
```

The [sine_](src/func/gen/gens.h) shorthand allows the argument to be a
number instead of a function. Some functions take multiple
arguments in which case you may want to mix functions and numbers. This is done
by wrapping the number in `_(..)`, turning it into a function with that value
(see [const](src/func/gen/const.h)). This is most often the case with functions
like [mul](src/func/op/mul.h), which can take any number of function arguments:

```c
    play(mul(sine(A4), sine_(1), _(.5)));
```

In many cases, it is helpful to check the implementation to see the available
variations of a function, including helpful short-hands. Examples for
[mul](src/func/op/mul.h):

```c
    mul_(.5, sine(A4));
    mul(_(.5), sine(A4));
    mul(_(.5), sine(A4), sine(B4));
    mul_create(3, (func[]){_(.5), sine(A4), sine(B4)});
```

Once we can pass in an array of functions, we can build a sound with a
plain old `for` loop. Let's strum a G chord on the guitar.

```c
    func chord[] = {G2, B2, D3, G3, B3, G4};
    func notes[6];
    for (int i = 0; i < 6; i++)
    {
        notes[i] = delay_(.1 * i, karplus_strong_(chord[i], .5));
    }
    func strum = add_create(6, notes);
    play(strum);
```

Each pass through the loop creates a string using the
[Karplus–Strong](src/func/gen/karplus_strong.h) method. We pluck each string
a tenth of a second after the previous one and mix all six with
[add_create](src/func/op/add.h). Try leaving out the delay.

What if you'd like to write your own function? The easiest way to get
started is with [wrap](src/func/gen/wrap.h), which passes each sample
to an ordinary C function. Here we round each sample to the nearest tenth.

```c
double phone_filter(double input, void *context)
{
    return round(input * 10) / 10;
}

int main(void)
{
    return play(wrap(phone_filter, sine(A4), NULL));
}
```

With `wrap`, the input has already been sampled for you. If you'd like to
decide when to sample it, or give each generator its own state, you can use
[func_create](src/core/func.h). Here's the same filter calling `gen_eval`
itself.

```c
double phone_filter(size_t count, Gen **args, Eval *eval, void *context)
{
    double input = gen_eval(args[0], eval);
    return round(input * 10) / 10;
}

int main(void)
{
    func tone = sine(A4);
    func phone = func_create(NULL, phone_filter, NULL, NULL, 0, NULL, FuncFlagNone, tone);
    return play(phone);
}
```

While this looks more convoluted, it does come with the full range of available
arguments and configuration. These are all explained in detail in
[func.h](src/core/func.h).

Another way to learn more about `func_create` is to look at the implementation
of basic functions like [saw](src/func/gen/saw.h) and
[lpf](src/func/filter/lpf.h). Some of the notation is slightly different from
the examples, e.g. sources use `Func *` instead of `func` and `const_()` instead
of `_()`. This is because the examples use short-hand helpers, while the source
avoids those. Other than that, there is no specific distinction and example code
can easily make its way into the function library.

## Composition

Remember the loop from the tutorial? What if it played a different note
each time around?

```c
    func notes = cycle(D4, A4, F4, choose(E4, C5, G4));
    func pluck = decay_(.12, triangle(notes));
    play(loop_(.3, pluck));
```

Every 0.3 seconds the loop starts the pluck again and
[cycle](demo/func/comp/cycle.c) moves on to the next note.
The first three notes are always D, A and F. For the fourth,
[choose](demo/func/comp/choose.c) picks a note at random.

You can build a cycle from three operations. In
[`cycle_by`](src/func/comp/comps.h), `sum` counts steps,
[`sample`](demo/func/time/sample.c) advances the counter once per note,
and [`pick`](demo/func/comp/pick.c) plays the selected input.
Wrap a melody in [`continuous`](demo/func/time/continuous.c) to let it
keep playing while the loop restarts the envelope.

## UI

Include [terminal_run.h](src/run/terminal_run.h) alongside `play.h` to play
the [computer keyboard](demo/live/keyboard.c). The bottom row starts at Z.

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

For a visualization window, use `play(song, viz_keys(&keys))` with
[viz.h](src/run/viz.h) and SDL2. This reads keys from both the window
and the terminal. Use `computer(&keys)` for terminal input alone.

Keep `Keys` and `Midi` alive until `play` returns. Live input goes through
a queue. The audio thread updates only the destination you supplied before
sampling the next block. In your own render loop you can update a variable between samples
and read it with [field](demo/func/gen/field.c).

Use `presses` as an index. [pick](demo/func/control/selector.c) wraps around
and advances only the selected input. To [pause](demo/func/control/pause.c)
a sound, pick between it and silence. To [mute](demo/func/control/mute.c)
it while it keeps playing, change its gain instead.

```c
    Keys keys = {0};
    func voice = pick(presses(&keys, ' '), sine(A3), sine(A4), sine(A5));
    return play(mute(&keys, 'm', voice), computer(&keys));
```

`toggle(&keys, 'x')` starts at zero and alternates between one and zero.
The [looper](demo/func/control/looper.c) records while its first input is
positive and plays back otherwise. For example, `looper_(toggle(&keys, '1'), 2, synth)`
records a two-second loop. A new take clears the old one and keeps time.
For [pitch steps](demo/func/control/stepper.c), subtract the counts of two keys.

[Record terminal presses](demo/func/control/track.c) with
`play(melody, computer_record(&keys, "output/keys.rec"))`. The file contains
only presses accepted by this terminal reader, excluding programmed presses.
[Replay](demo/func/control/replay.c) the same presses on another instrument
by passing the same `Keys` to the recording and the instrument.

```c
    Keys keys = {0};
    func melody = typing(&keys, decay_(.18, triangle(C4)));
    return play(replay(&keys, "output/keys.rec", melody));
```

For a [programmed press](demo/func/control/actuate.c), put
`actuate(&keys, 'q')` before `tap(&keys, 'q', drum)` in `add`. The press
fires once and can fire again after a reset. Both `actuate` and `replay`
update the same counts that `presses` reads.

To see a changing value in the terminal, wrap the signal in `label`
and pass [report_run(stderr)](src/run/report.h) to `play`.

`Keys` counts ASCII characters and ignores escape sequences such as arrow
keys. To inspect the raw codes your terminal sends, run

```shell
./utils/inspect/terminal.c
```

## MIDI

CSynth supports MIDI input through
[PortMidi](https://github.com/PortMidi/portmidi). Include
[midi_run.h](./src/run/midi_run.h) and link with `-lm -lportaudio -lportmidi`.

Use one `Midi` per channel. Connect channel 1 to the default device with
`midi(&keys)`. Middle C plays the written pitch. Each note has its own
envelope and velocity.

```c
    Midi keys = {0};
    func tone = decay_(.5, saw(C4));
    return play(notes(&keys, tone), midi(&keys));
```

Two instruments can play the same channel with different voice counts.
Try [voices](demo/live/voices.c) with `./demo/live/voices.c --demo` to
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
you'd pass to `accents_`. The [piano](demo/func/control/midi_keyboard.c)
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

A `key` stops on release and a `pad` rings out. Route the drum pads on
channel 10 separately and share one detune knob across all voices.

```c
    Midi keys = {0}, kit = {0};
    func range = share(knob_(&keys, 70, 0, .02));
    func tone = unison(5, range, saw(C4));
    func drums = pad(&kit, 41, bdrum());
    return play(add(notes(&keys, tone), drums), midi(&keys, [10] = &kit));
```

Here [knob_](./src/func/control/controls.h) maps controller 70 on channel 1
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

The [live demo](demo/live/midi.c) labels the signals going into the synth
so you can watch the knobs and drum attacks with `viz`. Run it with
`--demo` to send simulated messages through the same input queue.

## I/O

Most of the examples above use [player](src/io/player.h) to sample a function to
the system audio buffer. It takes care of setting up 
[PortAudio](https://www.portaudio.com/), the [sampler](src/io/sampler.h), and it
cleans things up before exiting the program. It comes in a few variants:

```c
    play(sine(A4));
    play_time(10, sine(A4)); // 10 seconds
    play_stereo(sine(A4), sine(B4));
    play_time_stereo(10, sine(A4), sine(B4));
    play_channels(4, (func[]){sine(A4), sine(B4), sine(C4), sine(D4)});
```

For live visualization, include [viz.h](src/run/viz.h), link with `-lSDL2`
and call `play(song, viz())`. By default, `viz()` plots each [labeled
signal](src/func/monitor/label.h) over four seconds. With no labels it
shows the stereo output on an oscilloscope and a spectrogram.

```c
    func bass = label("bass", saw(A2));
    play(mul_(.3, bass), viz(row(plot(bass), spectrogram(bass))));
```

Use [gauge](demo/func/monitor/gauge.c) to read a label's latest value.
`gauge_(gain, 0, 1)` adds a bar showing where it falls in the range.
The [MIDI demo](demo/live/midi.c) uses `piano_keys(keys.down)` to show held notes
and their velocities on the Mix tab. The Knobs tab shows all eight controls.

Panels stack vertically. Use `row(...)` for side-by-side panels and
`tab("name", ...)` for separate layouts, as in the [breakbeat demo](demo/live/viz.c).
Click a tab or press Tab or Shift+Tab to switch. Closing the window leaves
playback running. Press Esc or Ctrl+C to stop.

For a terminal readout, include [report.h](src/run/report.h) and use
`play(song, report_run(stderr))`. The [filter demo](demo/func/filter/biquad.c)
prints the latest value of each label when it changes, up to ten times per
second. Repeated instances appear as `gain`, `gain[1]` and so on.

To measure playback, include [perf.h](src/run/perf.h) and use
`play_perf` or `play_perf_stereo`. Both accept the same optional run loops
as `play` and `play_stereo`.

```c
    play_perf(song);
    play_perf_stereo(left, right, time_run(15), viz());
```

The terminal updates once per second. On exit, stderr gets a summary of
the whole performance, including the first and last blocks. Redirect
stderr to keep just the summary.

Load is the time spent rendering divided by the duration of the audio.
The report also shows the longest callback, how many callbacks took longer
than their block of audio, how often PortAudio flagged an output underflow,
and the average number of generator evaluations per frame across all channels.
A slow block can use up some buffered audio without causing an underflow.

Instead of playing the audio, we can also write it to a WAV file using
[writer.h](src/io/writer.h).

```c
    write_mono(10, "output/sine.wav", sine(A4));
    write_mono_(10, sine(A4)); // writes to output/default.wav
    write_stereo(10, "output/stereo.wav", sine(A4), sine(A4));
    write_channels(10, "output/four.wav", 4, (func[]){sine(A4), sine(B4), sine(C4), sine(D4)});
```

Under the hood, `play` and `write_mono` use [sampler](src/io/sampler.h), which
samples functions to an audio buffer. Here's how to generate 512 stereo frames.

```c
    func channels[] = {sine(A4), sine(B4)};
    Sampler *sampler = sampler_create(44100, 2, channels);
    sample_t buffer[512 * 2];
    sampler_sample(sampler, 512, buffer);
    sampler_free(sampler);
    func_free();
```

Lastly, functions that rely on sample data, like [wav](src/func/gen/wav.h), use
[reader](src/io/reader.h) to load WAV data.

## Tooling

The following tools can help you analyze or troubleshoot a sound.

- Logger: To write logs, use `log_info`, `log_warn` or `log_error`, see
  [logger](src/util/logger.h).
- Func: To print the function tree, use `func_print`, see
  [func_tools](src/core/func_tools.h).
- Dump: To print sample stats, use `log20`, `log1k` or `log10sec`, see
  [dump](src/func/monitor/dump.h).
- Print: To print text when the input first becomes nonzero, use `print`, see
  [print](src/func/monitor/print.h).
- Use [fps](demo/func/monitor/fps.c) to count generator evaluations per sample
  or [mem](demo/func/monitor/mem.c) with `-DALLOC_TRACE` to measure allocated
  and freed bytes. Read their values with `report_run(stderr)` or a named
  gauge such as `gauge("alloc")`.
- Use [`scope`](demo/func/monitor/scope.c) or [`spectrogram`](demo/func/monitor/gram.c)
  in a visualization layout to inspect a signal.

## How it works

CSynth represents audio synthesis as a directed acyclic graph (DAG) of
functions. This architecture provides flexibility and composability while
keeping the core implementation minimal and easy to understand.

The function graph is built using `*_create` functions or helper functions like
`sine` and `saw`. This allows for a functional programming style where the audio
composition is separate from the generation. The composition can be programmed
directly in C. See [func.h](src/core/func.h) for details.

[all.h](src/func/all.h) brings together the function categories.

| Category | Purpose | Examples |
| --- | --- | --- |
| [gen](src/func/gen) | Generate signals | `sine`, `rand`, `wrap` |
| [op](src/func/op) | Combine and transform values | `add`, `mul`, `sum` |
| [time](src/func/time) | Control clocks, starts and resets | `tempo`, `delay`, `loop` |
| [envelope](src/func/envelope) | Shape a signal over time | `decay`, `glide`, `adsr` |
| [filter](src/func/filter) | Filter a signal | `lpf`, `hpf`, `resonate` |
| [effect](src/func/effect) | Apply audio effects | `chorus`, `distortion`, `reverb` |
| [comp](src/func/comp) | Arrange sounds and phrases | `seq_fix`, `mix_abs`, `cycle` |
| [control](src/func/control) | Read keyboard and MIDI signals | `tap`, `knob` |
| [bank](src/func/bank) | Play instruments and model rooms | `piano_electric`, `room` |
| [monitor](src/func/monitor) | Inspect or record a signal | `label`, `fps`, `record` |

The [sampler](src/io/sampler.h) builds [generator trees](src/core/gen.h)
from the function graph. By default, each use of a function gets its own
state. Use the same plucked string twice and delay the second one to hear
a new pluck while the first is still ringing.

Use [`share`](src/func/time/share.h) to play a signal once and reuse its
current sample. In [Night Train](demo/pieces/night_train.c), the same
chords feed two different reverbs. The sampler evaluates each source
once per frame, before anything that reads it. A shared source keeps
playing even when its listeners rest or restart.

Use `gen_reset` to return a generator to its initial state. For example,
`restart(hits, sound)` resets the sound on each positive sample of `hits`,
so its envelope starts again. Each function can customize reset behavior
with `FuncFlag` or a reset callback.

While flexible and composable, this architecture has performance implications
since even simple compositions can require hundreds of generators. To manage
this, CSynth uses different evaluation rates:

- `COMPUTE_RATE` sets how often the sampler raises `compute_flag` for
  expensive calculations like updating filter coefficients.

## Dependencies

CSynth is designed to have minimal dependencies, relying primarily on the C
standard library. The core audio synthesis engine, file I/O, and all synth
functions work without any external dependencies.

The optional dependencies are for audio playback, MIDI input and visualization.

- [PortAudio](https://www.portaudio.com/) for audio playback
  ([player.h](src/io/player.h))
- [PortMidi](https://github.com/PortMidi/portmidi) for MIDI input
  ([midi_run.h](src/run/midi_run.h))
- [SDL2](https://www.libsdl.org/) for visualization windows
  ([viz.h](src/run/viz.h))

These dependencies are only included in the relevant device I/O headers and
examples. The rest of the codebase remains dependency-free and can be used
standalone.

## Development

Run `./utils/check.c` before submitting a PR. It checks conventions,
formatting and all available tests. Add `--full` to require the optional
libraries, build every demo and utility, and run clang-tidy. Neither
command plays audio.

- `./utils/test.c [pattern]` to run tests
- `./utils/test.c --coverage` to report source coverage with Clang and LLVM
- `SANITIZE=1 ./utils/test.c` to check memory and undefined behavior
  (use `SANITIZE=undefined` for UBSan alone)
- `./utils/format.c` to format code, or add `--check` to check without edits
- `./utils/lint.c` to lint code, or add `--no-tidy` for conventions alone
- `./utils/build.c` to compile and link available demos and utilities
- `./utils/bench.c` to time three silent stereo renders
- `./utils/leak.c` to run function examples with allocation and file tracing
  (this can overwrite recordings in `output`)
- `./utils/inspect/audio.c` to inspect audio devices
- `./utils/inspect/midi.c` to inspect MIDI devices
- `./utils/inspect/terminal.c` to inspect terminal keys
- `./utils/inspect/alias.c` to compare oscillator harmonics and aliasing
- `./utils/inspect/wav.c info output/beep.wav` to inspect a WAV file
- `./utils/reload.c demo/tutorial/beep.c` to rebuild and run on save

With `src/cleanup.h`, `-DALLOC_TRACE` and `-DFILE_TRACE` report leaks at
program exit and return a failure status. Callers can release their own
buffers and files after `cleanup_all()`.

See also the [design principles](DESIGN.md).

## FAQ

_Why C?_

Cross platform and embedded systems.

## License

MIT
