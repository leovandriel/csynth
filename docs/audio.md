# Audio

## Playback

Most of the [examples](../demo) use [player](../src/io/player.h) to sample a function to
the system audio buffer. It takes care of setting up
[PortAudio](https://www.portaudio.com/), the [sampler](../src/io/sampler.h), and it
cleans things up before exiting the program. It comes in a few variants:

```c
    play(sine(A4));
    play_time(10, sine(A4)); // 10 seconds
    play_stereo(sine(A4), sine(B4));
    play_time_stereo(10, sine(A4), sine(B4));
    play_channels(4, (func[]){sine(A4), sine(B4), sine(C4), sine(D4)});
```

If you run into audio issues, run the following to get an overview of all audio
devices:

```shell
./utils/inspect/audio.c
```

## WAV files

Instead of playing the audio, we can also write it to a WAV file using
[writer.h](../src/io/writer.h).

```c
    write_mono(10, "output/sine.wav", sine(A4));
    write_mono_(10, sine(A4)); // writes to output/default.wav
    write_stereo(10, "output/stereo.wav", sine(A4), sine(A4));
    write_channels(10, "output/four.wav", 4, (func[]){sine(A4), sine(B4), sine(C4), sine(D4)});
```

Functions that rely on sample data, like [wav](../src/func/gen/wav.h), use
[reader](../src/io/reader.h) to load WAV data.

## Sampling

Under the hood, `play` and `write_mono` use [sampler](../src/io/sampler.h), which
samples functions to an audio buffer. Here's how to generate 512 stereo frames.

```c
    func channels[] = {sine(A4), sine(B4)};
    Sampler *sampler = sampler_create(44100, 2, channels);
    sample_t buffer[512 * 2];
    sampler_sample(sampler, 512, buffer);
    sampler_free(sampler);
    func_free();
```
