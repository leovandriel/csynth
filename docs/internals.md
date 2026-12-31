# How it works

## Functions and generators

Consider two plucks, one starting a quarter of a second after the other.

```c
    func string = karplus_strong_(A3, .8);
    func duet = add(string, delay_(.25, string));
    return play_time(3, mul_(.3, duet));
```

The C code builds a graph of [functions](../src/core/func.h). There's
one `string` in that graph, used twice. Each `func` (an alias for `Func *`)
describes a calculation, its inputs and any initial state.

When playback starts, the [sampler](../src/io/sampler.h) builds a tree
of [generators](../src/core/gen.h) for each output. Each use of `string`
gets a separate buffer for the vibrating string. The first string keeps
ringing while the second waits for the delay to elapse.

To generate a sample, `gen_eval` calls the generator's evaluation
function. That function decides which inputs to read. `add` reads all
its inputs. `pick` reads the index, then only the selected sound.
The other sounds keep their place.

[`share`](../src/func/time/share.h) gives the sampler a separate source
to evaluate once per frame, before its readers. The readers all get the
same value. Change the first line to
`func string = share(karplus_strong_(A3, .8));` and the second voice
joins the first mid-note. To hear this in stereo, see
[Sharing a signal](composition.md#sharing-a-signal).

[`let`](../src/func/time/let.h) reuses a sample locally. When building
the generator tree, CSynth connects each reference to a value held by
the enclosing `let`. Each time that `let` runs, it evaluates its inputs
in order and returns the last value. A `share` source runs on the
sampler's clock, outside the surrounding `let`.

Some effects, such as [`convolve_fft`](../src/func/effect/convolve_fft.h),
read ahead of the sampler. A shared source only has the current frame
available, so the sampler rejects `share` inside these effects. You can
share the output of the effect.

## Time

`Eval` carries the sampler clock and the time steps used by the graph.
At 44,100 frames per second, one step is initially 1/44100 of a second.

[`sine(frequency)`](../src/func/gen/gens.h) multiplies hertz by the pitch
step. The result is cycles per sample, the input to
[`sine_create`](../src/func/gen/sine.h). At 440 Hz that's 440/44100 of
a cycle per sample.

[`pitch_(2, sound)`](../src/func/time/times.h) doubles the pitch step
while evaluating `sound`, then restores it. `tempo_(2, sound)` doubles
the tempo step used by loops and sequences. Each function chooses which
clock to follow. For example, `decay` follows pitch, `loop` follows tempo
and the string above uses the sustain step for its decay.

Some calculations can run less often. By default the sampler sets
`compute_flag` about 200 times per second. The sine oscillator updates
its frequency coefficient on those frames and advances the waveform
on every sample.

## Generators and resets

At the end of each period, [`loop`](../src/func/time/loop.h) calls
`gen_reset` on its input. By default a reset travels down to the inputs
first, then restores the generator's own initial state. A function can
provide a reset callback with `func_with_reset`.

- `FuncFlagStopReset` stops the reset at this generator. Its own state
  still resets. [`sample`](../src/func/time/sample.h) forgets the value
  it held, leaving its input ready to produce the next one.
- `FuncFlagSkipReset` preserves the generator's own state. The reset
  still reaches its inputs unless `FuncFlagStopReset` is also set.

This is how [`cycle`](../src/func/comp/comps.h) advances inside a loop.
`sample(sum(_(1)))` reads the counter once and holds it through the
note. On reset, `sample` lets go of that index and `sum` keeps its count.

## Writing your own functions

For a change you can express in terms of existing functions, start with
a [C function that returns a `func`](functions.md#combining-sounds).

For a calculation on each sample, [`wrap`](../src/func/gen/wrap.h)
passes the input value to an ordinary C function. This example rounds
the amplitude to the nearest tenth. Replace `main` in
[tone.c](../demo/tutorial/tone.c) with the following functions.

```c
double quantize(double input, CS_UNUSED void *context)
{
    return round(input * 10) / 10;
}

int main(void)
{
    return play(mul_(.3, wrap(quantize, sine(A4), NULL)));
}
```

`CS_UNUSED` marks an unused parameter. Here `quantize` only needs the sample.
The [wrap demo](../demo/func/gen/wrap.c) uses `context` to pass in the
number of steps. Each call receives the same pointer.

For state that belongs to each generator, specify how many bytes to
allocate with `func_create`. This filter averages the current sample
with the previous one. The average softens the high frequencies in
white noise.

```c
double average_pair(CS_UNUSED size_t count, Gen **args, Eval *eval, void *context)
{
    double *previous = context;
    double input = gen_eval(args[0], eval);
    double output = (*previous + input) / 2;
    *previous = input;
    return output;
}

int main(void)
{
    func noise = white();
    func filtered = func_create(NULL, average_pair, NULL, NULL,
                                sizeof(double), NULL, FuncFlagNone, noise);
    return play(mul_(.2, filtered));
}
```

Here `sizeof(double)` reserves one sample. The following `NULL` gives
it an initial value of zero. Each call reads the input once and saves
it for next time. A reset puts the saved value back to zero.

[func.h](../src/core/func.h) describes the callbacks. For other examples
with a small amount of state, see the [sawtooth oscillator](../src/func/gen/saw.h)
and the [low-pass filter](../src/func/filter/lpf.h).
