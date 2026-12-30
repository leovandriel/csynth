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
Press Ctrl+C to stop playback.

Without PortAudio, you can write the same sound to `output/beep.wav`.

```shell
./demo/tutorial/beep_wav.c
```

## Tutorial

The beep starts with a 440 Hz sine wave. To hear the tone on its own, run

```shell
./demo/tutorial/tone.c
```

Here's the body of `main` in [tone.c](demo/tutorial/tone.c).

```c
    func tone = sine(A4);
    return play(tone);
```

`A4` is 440 Hz, `sine` generates a sine wave at that frequency, and `play`
sends it to your speakers. Try changing `A4` to `C5` and running it again.

To turn the tone into a 0.3 second note, add a rectangular envelope.
Replace the body of `main` in `tone.c` with the following code.

```c
    func tone = sine(A4);
    func note = rect_(0, .3, tone);
    play(note);
```

`rect` passes the tone through for the first 0.3 seconds, then outputs
silence. Both `tone` and `note` have type `func`, so you can pass either
one to `play`.

Many functions have a shorthand ending in `_` that lets you pass in numbers.
For example, `rect_(0, .3, tone)` is short for `rect(_(0), _(.3), tone)`.

Next, place the note in a 1.5 second loop.

```c
    func tone = sine(A4);
    func note = rect_(0, .3, tone);
    func looped = loop_(1.5, note);
    play(looped);
```

Finally, add reverb with an interval of 0.4 seconds and a decay of 0.2.

```c
    func tone = sine(A4);
    func note = rect_(0, .3, tone);
    func looped = loop_(1.5, note);
    func revved = reverb_(.4, .2, looped);
    play(revved);
```

You can also write the whole thing in one line.

```c
    play(reverb_(.4, .2, loop_(1.5, rect_(0, .3, sine(A4)))));
```

This should sound like [tutorial.mp3](demo/tutorial/tutorial.mp3).

## Composition

You can use the same loop to play a melody. In [duet.c](demo/tutorial/duet.c),
an electric piano plays four notes for every note on the bass.

```shell
./demo/tutorial/duet.c
```

```c
    func notes = cycle(E4, B4, G4, cycle(D5, A4));
    func piano = fade_out_(.3, .12, piano_electric(notes));
    func bass = bass_fingerstyle(cycle(E2, C2, G2, A2));

    func keys = reverb_(.45, .35, loop_(.3, piano));
    func song = add(keys, loop_(1.2, bass));
    return play(mul_(.4, song));
```

Each time the piano loop starts over, [`cycle`](demo/func/comp/cycle.c)
moves to the next note. The first three are always E4, B4 and G4.
The inner `cycle` alternates the last note between D5 and A4.

Change the bass loop from `1.2` to `.9` seconds. The bass now plays once
every three piano notes, so each bass note lands on a different step of the
four-note phrase.

## Demos

- [tutorial](demo/tutorial) follows the steps above and shows how to write a WAV file.
- [func](demo/func) mirrors [src/func](src/func) with a runnable example for each function header.
- [live](demo/live) lets you play instruments with your computer keyboard or a MIDI controller.
- [sketches](demo/sketches) explores ideas like guitar strumming and stereo panning.
- [pieces](demo/pieces) contains complete compositions.

Play electric piano with your [computer keyboard](demo/live/keyboard.c),
try the [MIDI demo](demo/live/midi.c) without a controller (`--demo`,
PortMidi and SDL2), or watch a [breakbeat](demo/live/viz.c) as it plays
(SDL2).

<img src="demo/live/viz.png" width="560" alt="Kick, snare and hi-hat waveforms with each drum’s latest attack enlarged">

## Learn more

- [Functions](docs/functions.md) — signals, shorthands and the function library
- [Composition](docs/composition.md) — cycles, chords and shared signals
- [Live](docs/live.md) — keyboard input, recording and visualization
- [MIDI](docs/midi.md) — notes, voices, pads and knobs
- [Audio](docs/audio.md) — playback, WAV files and sampling
- [Internals](docs/internals.md) — generators, resets and writing your own functions
- [Development](docs/development.md) — compiling a song, play on save, tools and tests

See also the [design principles](DESIGN.md).

## License

MIT
