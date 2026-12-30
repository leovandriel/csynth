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

## Demos

- [tutorial](demo/tutorial) follows the steps above and shows how to write a WAV file.
- [func](demo/func) mirrors [src/func](src/func) with a runnable example for each function header.
- [live](demo/live) lets you play instruments with your computer keyboard or a MIDI controller.
- [sketches](demo/sketches) explores ideas like guitar strumming and stereo panning.
- [pieces](demo/pieces) contains complete compositions such as [Window Seat](demo/pieces/window_seat.c).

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

## Learn more

- [Functions](docs/functions.md) — signals, shorthands and the function library
- [Composition](docs/composition.md) — cycles, chords and shared signals
- [Live](docs/live.md) — keyboard input, recording and visualization
- [MIDI](docs/midi.md) — notes, voices, pads and knobs
- [Audio](docs/audio.md) — playback, WAV files and sampling
- [Internals](docs/internals.md) — generators, resets and writing your own functions
- [Development](docs/development.md) — dependencies, tests, tools and profiling

See also the [design principles](DESIGN.md).

## FAQ

_Why C?_

Cross platform and embedded systems.

## License

MIT
