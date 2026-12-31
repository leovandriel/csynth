# Development

Run commands from the repository root. The [demos](../demo) are
executable C files. Their first line compiles the program into `bin`,
then runs it.

## Dependencies

We chose C for portability, including on embedded systems. Synthesis
and WAV file handling only need the standard C and math libraries.
For an example that only needs a compiler and `-lm`, run
[beep_wav.c](../demo/tutorial/beep_wav.c).

| Feature | Library | Link flag |
| --- | --- | --- |
| [Playback](audio.md) | [PortAudio](https://www.portaudio.com/) | `-lportaudio` |
| [MIDI input](midi.md) | [PortMidi](https://github.com/PortMidi/portmidi) | `-lportmidi` |
| [Visualization](live.md#visualization) | [SDL2](https://www.libsdl.org/) | `-lSDL2` |

Each library is optional. On macOS with Homebrew, install just the ones
you want. For playback alone, run

```shell
brew install portaudio
```

## Compiling a song

To make your own version of the [tutorial](../README.md#tutorial), save
this program as `song.c` in the repository root.

```c
#include "./src/func/all.h"
#include "./src/run/play.h"

int main(void)
{
    return play(sine(A4));
}
```

Compile and play it from the same directory. Press Ctrl+C to stop.

```shell
gcc song.c -o bin/song -lm -lportaudio
./bin/song
```

To write a [WAV file](audio.md#wav-files) without PortAudio, change
the second include to `#include "./src/io/writer.h"` and replace the
body of `main` with

```c
    func tone = mul_(.5, sine(A4));
    return write_mono(3, "output/song.wav", tone);
```

The factor `.5` matches the default playback gain. Link with `-lm` alone.

```shell
gcc song.c -o bin/song -lm
./bin/song
```

## Play on save

To rebuild and play the original `song.c` every time you save it, run

```shell
./utils/reload.c song.c -lm -lportaudio
```

For the bundled demos, `reload.c` reads the compiler flags from the first
line of the file.

```shell
./utils/reload.c demo/tutorial/tone.c
```

Save a change to `tone.c` to hear the new version from the start.
If compilation fails, the old version keeps playing. The watcher follows
the named C file. After editing an included header, save the C file too.

Press Ctrl+C to stop watching. A program that exits normally also ends
the session.

## Inspecting a sound

- Use [`func_print`](../src/core/func_tools.h) to print the function tree.
- Wrap a signal in [`log20`](../src/func/monitor/monitors.h) to inspect
  the first 20 samples. `log1k` prints 1,000 and `log10sec` prints ten
  samples spaced 0.1 seconds apart.
- [`print`](../src/func/monitor/print.h) prints a message when a signal
  first becomes nonzero. For general logging, use [`log_info`, `log_warn`
  or `log_error`](../src/util/logger.h).
- Use a [scope](../demo/func/monitor/scope.c) or
  [spectrogram](../demo/func/monitor/gram.c) to see a signal as it plays.

## Measuring playback

To measure playback, include [perf.h](../src/run/perf.h) and use
`play_perf` or `play_perf_stereo`. Both accept the same optional run loops
as `play` and `play_stereo`. This example measures 15 seconds of playback.

```c
    func song = loop_(.5, piano_electric(cycle(E4, G4, B4, D5)));
    return play_perf(song, time_run(15));
```

The terminal updates once per second. On exit, stderr gets a summary of
the whole performance, including the first and last blocks. Redirect
stderr to keep just the summary.

Load is the time spent rendering divided by the duration of the audio.
The report also shows the longest callback, how many callbacks took longer
than their block of audio, how often PortAudio flagged an output underflow,
and the average number of generator evaluations per frame across all channels.
A slow block can use up some buffered audio without causing an underflow.

For a closer look at one part of a composition, [`fps`](../demo/func/monitor/fps.c)
counts generator evaluations per sample. [`mem`](../demo/func/monitor/mem.c)
tracks allocation and release with `-DALLOC_TRACE`. Read their traces
with [`report_run` or a gauge](live.md#visualization).

## Checks and tests

Run `./utils/check.c` before submitting a PR. It checks conventions,
runs `clang-format` in check mode and runs the tests available with your
installed libraries. Add `--full` to require all three optional libraries,
build every demo and utility, and run `clang-tidy`. Neither command plays
audio.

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

With `src/cleanup.h`, `-DALLOC_TRACE` and `-DFILE_TRACE` report leaks at
program exit and return a failure status. Callers can release their own
buffers and files after `cleanup_all()`.

## Inspection tools

- `./utils/inspect/audio.c` to inspect audio devices
- `./utils/inspect/midi.c` to inspect MIDI devices
- `./utils/inspect/terminal.c` to inspect terminal keys
- `./utils/inspect/alias.c` to compare oscillator harmonics and aliasing
- `./utils/inspect/wav.c info output/beep.wav` to inspect a WAV file
