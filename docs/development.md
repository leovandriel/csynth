# Development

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

With `src/cleanup.h`, `-DALLOC_TRACE` and `-DFILE_TRACE` report leaks at
program exit and return a failure status. Callers can release their own
buffers and files after `cleanup_all()`.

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

To write a WAV file without PortAudio, replace [play.h](../src/run/play.h)
with [writer.h](../src/io/writer.h) and `play(..)` with `write_mono(..)`.
See [beep_wav.c](../demo/tutorial/beep_wav.c) for a complete example.

## Play on save

To rebuild and play your song every time you save it, run

```shell
./utils/reload.c song.c -lm -lportaudio
```

For the bundled demos, `reload.c` reads the compiler flags from the first
line of the file.

```shell
./utils/reload.c demo/tutorial/tone.c
```

Press Ctrl+C to stop watching.

## Dependencies

We chose C for portability, including on embedded systems. CSynth keeps
dependencies to a minimum. The synth and WAV file support only need the
C standard library.

Playback, MIDI and visualization each use an optional library.

- [PortAudio](https://www.portaudio.com/) for audio playback
  ([player.h](../src/io/player.h))
- [PortMidi](https://github.com/PortMidi/portmidi) for MIDI input
  ([midi_run.h](../src/run/midi_run.h))
- [SDL2](https://www.libsdl.org/) for visualization windows
  ([viz.h](../src/run/viz.h))

These dependencies are only included in the relevant device I/O headers and
examples. The rest of the codebase remains dependency-free and can be used
standalone.

## Tooling

The following tools can help you analyze or troubleshoot a sound.

- Logger: To write logs, use `log_info`, `log_warn` or `log_error`, see
  [logger](../src/util/logger.h).
- Func: To print the function tree, use `func_print`, see
  [func_tools](../src/core/func_tools.h).
- Dump: To print sample stats, use `log20`, `log1k` or `log10sec`, see
  [dump](../src/func/monitor/dump.h).
- Print: To print text when the input first becomes nonzero, use `print`, see
  [print](../src/func/monitor/print.h).
- Use [fps](../demo/func/monitor/fps.c) to count generator evaluations per sample
  or [mem](../demo/func/monitor/mem.c) with `-DALLOC_TRACE` to measure allocated
  and freed bytes. Read their values with `report_run(stderr)` or a named
  gauge such as `gauge("alloc")`.
- Use [`scope`](../demo/func/monitor/scope.c) or [`spectrogram`](../demo/func/monitor/gram.c)
  in a visualization layout to inspect a signal.

## Measuring playback

To measure playback, include [perf.h](../src/run/perf.h) and use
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
