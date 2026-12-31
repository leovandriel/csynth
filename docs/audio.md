# Audio

## Playback

[`play`](../src/run/play.h) sends a sound to the default output device
through [PortAudio](https://www.portaudio.com/). Press Ctrl+C to stop,
or use `play_time` to stop after a given number of seconds.

To hear the same tone moving between the left and right speakers, try
this in [tone.c](../demo/tutorial/tone.c).

```c
    func tone = mul_(.3, sine(A4));
    func right = kr(sine_(.25));
    func left = sub(ONE, right);
    return play_time_stereo(8, mul(left, tone), mul(right, tone));
```

One sweep from center to right, left and back to center takes four
seconds. `play_stereo(left, right)` plays indefinitely. For more channels,
use `play_multi(a, b, c, d)` or `play_channels(count, channels)` with an
array of functions. The device needs to support that many outputs.

To list audio devices and their channel counts, run

```shell
./utils/inspect/audio.c
```

## WAV files

You can render a song without an audio device or PortAudio.
[beep_wav.c](../demo/tutorial/beep_wav.c) uses
[writer.h](../src/io/writer.h) in place of `play.h`.

```shell
./demo/tutorial/beep_wav.c
./utils/inspect/wav.c info output/beep.wav
```

To save the stereo example without PortAudio, start from `beep_wav.c`.
Replace the body of `main` with

```c
    func tone = mul_(.3, sine(A4));
    func right = kr(sine_(.25));
    func left = sub(ONE, right);
    return write_stereo(8, "output/pan.wav", mul(left, tone), mul(right, tone));
```

The writers take the duration in seconds. They write 16-bit PCM at
44,100 frames per second by default.

| Output | Call |
| --- | --- |
| Mono | `write_mono(10, "output/song.wav", song)` |
| Mono to `output/default.wav` | `write_mono_(10, song)` |
| Multiple channels | `write_channels(10, "output/song.wav", count, channels)` |

`play` applies a gain of 0.5 by default. `write_mono` and `write_stereo`
use a gain of 1, so a file can sound louder than live playback. Values
outside the range −1 to 1 after gain are clipped. If a mix clips, turn
it down before writing, for example with `mul_(.5, song)`.

[`wav`](../src/func/gen/wav.h) reads the first channel of a 16-bit PCM
WAV file into a signal. The [sample keyboard](../demo/func/gen/wav.c)
plays one recording at different pitches.

## Exporting a piece

The [pieces](../demo/pieces) use a [command-line player](../src/run/cli.h)
that can also write a file. For example, render the first 12 seconds of
a looping piece to `output/night_train.wav`.

```shell
./demo/pieces/night_train.c --duration 12 --wav
```

Use `--start` to skip ahead by a number of seconds or `--write FILE` to
choose a filename. Add `--play` to hear the exported file. The player
applies the same gain to playback and export. These demos link PortAudio
even when you only write a file.

## Sampling

For your own audio loop, use the [sampler](../src/io/sampler.h) directly.
This fills a buffer with 512 stereo frames. Each frame contains a left
sample followed by a right sample.

```c
    func channels[] = {sine(A4), sine(B4)};
    Sampler *sampler = sampler_create(44100, 2, channels);
    sample_t buffer[512 * 2];
    sampler_sample(sampler, 512, buffer);
    sampler_free(sampler);
    func_free();
```

For more audio, repeat the `sampler_sample` call before `sampler_free`.
Each call fills the buffer from the next frame. Call `func_free` once
all samplers have finished using the functions. The playback and
file helpers above take care of cleanup for you.
