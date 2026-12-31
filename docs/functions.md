# Functions

A CSynth function produces one value at a time. `A4` always returns
440, the frequency of concert A in hertz. `sine(A4)` produces the
samples of a tone.

Both have type `func`. Anywhere a function takes a `func`, you can pass
a constant, a changing signal or a whole composition.

## From tremolo to vibrato

Try each example in place of the body of `main` in
[tone.c](../demo/tutorial/tone.c). Start with a tone that swells and fades
twice a second.

```c
    func wave = sine_(2);
    func volume = kr_range_(.1, .5, wave);
    return play(mul(volume, sine(A4)));
```

`wave` swings between −1 and 1. `kr_range_` maps that to a gain between
0.1 and 0.5. Multiplying the tone by this changing gain gives it tremolo.

Use the same wave to move the pitch a few hertz either side of A4.
This time the volume stays steady.

```c
    func wave = sine_(2);
    func frequency = kr_range_(435, 445, wave);
    return play(mul_(.3, sine(frequency)));
```

Change `2` to `5` for a faster vibrato. For a wider sweep, change the
range to `220, 440`. You can also [plot the frequency](../demo/func/monitor/gauge.c)
as you listen.

In the tremolo example, change `sine_(2)` to `sine_(110)`. The pulses
blend into a new tone. Alongside the original 440 Hz, the multiplication
produces two more frequencies, 330 Hz and 550 Hz.

## Numbers and signals

`sine` takes a function. [`sine_`](../src/func/gen/gens.h) takes a number.
`sine(A4)`, `sine_(440)` and `sine(_(440))` all give you the same tone.

[`_(440)`](../src/func/gen/const.h) makes a constant function. Many
shorthands ending in `_` do this for you. It's handy to write `mul_(.5, tone)`
for half gain, then switch to `mul(volume, tone)` when the gain varies.

[`mul`](../src/func/op/mul.h) multiplies any number of signals.
`add` mixes them by adding their samples. When building a mix in a C
loop, pass the count and an array to `add_create`, as in
[Strumming a chord](composition.md#strumming-a-chord).

`kr` maps the range [−1, 1] to [0, 1]. `ar` reverses that mapping.
Use [`kr_range_`](../src/func/op/ops.h) to choose your own endpoints.

## Combining sounds

An ordinary C function can put a sound together and return it as a `func`.
Here a second oscillator plays just above the first. Keep the two
`#include` lines in `tone.c` and replace `main` with these two functions.

```c
func pair(func pitch)
{
    return add(sine(pitch), sine(add_(2, pitch)));
}

int main(void)
{
    return play(mul_(.2, pair(A4)));
}
```

The two waves drift in and out of phase, so you hear two swells per
second. Change `2` to `.5` for a slower pulse. To hear the pair play a
[sequence of pitches](composition.md), replace `pair(A4)` with
`pair(seq_loop_(1, D4, F4, A4, E4))`.

## Function categories

[all.h](../src/func/all.h) includes the whole library. The
[function demos](../demo/func) follow the same directory structure.

| Category | Purpose | Examples |
| --- | --- | --- |
| [gen](../src/func/gen) | Generate signals | `sine`, `white`, `wrap` |
| [op](../src/func/op) | Combine and transform values | `add`, `mul`, `sum` |
| [time](../src/func/time) | Control clocks, starts and resets | `tempo`, `delay`, `loop` |
| [envelope](../src/func/envelope) | Shape a signal over time | `decay`, `glide`, `adsr` |
| [filter](../src/func/filter) | Filter a signal | `lpf`, `hpf`, `resonate` |
| [effect](../src/func/effect) | Apply audio effects | `chorus`, `distortion`, `reverb` |
| [comp](../src/func/comp) | Arrange sounds and phrases | `seq_fix`, `mix_abs`, `cycle` |
| [control](../src/func/control) | Read keyboard and MIDI signals | `tap`, `knob` |
| [bank](../src/func/bank) | Play instruments and model rooms | `piano_electric`, `room` |
| [monitor](../src/func/monitor) | Inspect or record a signal | `observe`, `fps`, `record` |

See [Writing your own functions](internals.md#writing-your-own-functions) to extend the library.
