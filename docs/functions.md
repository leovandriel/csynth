# Functions

Functions are the building blocks of CSynth. They can be combined freely,
including nesting of functions in unconventional ways. The
[tutorial](../README.md#tutorial) started with `play(sine(A4))`, but you can also:

```c
    play(sine(mul(A4, sine_(1))));
```

Or even:

```c
    play(sine(mul(A4, sine(sine(sine_(1))))));
```

Audio and control signals use the same `func` type. The helpers
[ar and kr](../src/func/op/ops.h) scale the input between ranges. `kr` maps
[−1, 1] to [0, 1] and `ar` does the reverse. Here `kr_scale` maps the slow
sine wave to a frequency between 0 and 440 Hz.

```c
    play(sine(kr_scale(A4, sine_(1))));
```

The [sine_](../src/func/gen/gens.h) shorthand allows the argument to be a
number instead of a function. Some functions take multiple
arguments in which case you may want to mix functions and numbers. This is done
by wrapping the number in `_(..)`, turning it into a function with that value
(see [const](../src/func/gen/const.h)). This is most often the case with functions
like [mul](../src/func/op/mul.h), which can take any number of function arguments:

```c
    play(mul(sine(A4), sine_(1), _(.5)));
```

In many cases, it is helpful to check the implementation to see the available
variations of a function, including helpful short-hands. Examples for
[mul](../src/func/op/mul.h):

```c
    mul_(.5, sine(A4));
    mul(_(.5), sine(A4));
    mul(_(.5), sine(A4), sine(B4));
    mul_create(3, (func[]){_(.5), sine(A4), sine(B4)});
```

See how to [strum a chord](composition.md#strumming-a-chord) with an array of functions.

## Function categories

[all.h](../src/func/all.h) brings together the function categories.

| Category | Purpose | Examples |
| --- | --- | --- |
| [gen](../src/func/gen) | Generate signals | `sine`, `rand`, `wrap` |
| [op](../src/func/op) | Combine and transform values | `add`, `mul`, `sum` |
| [time](../src/func/time) | Control clocks, starts and resets | `tempo`, `delay`, `loop` |
| [envelope](../src/func/envelope) | Shape a signal over time | `decay`, `glide`, `adsr` |
| [filter](../src/func/filter) | Filter a signal | `lpf`, `hpf`, `resonate` |
| [effect](../src/func/effect) | Apply audio effects | `chorus`, `distortion`, `reverb` |
| [comp](../src/func/comp) | Arrange sounds and phrases | `seq_fix`, `mix_abs`, `cycle` |
| [control](../src/func/control) | Read keyboard and MIDI signals | `tap`, `knob` |
| [bank](../src/func/bank) | Play instruments and model rooms | `piano_electric`, `room` |
| [monitor](../src/func/monitor) | Inspect or record a signal | `label`, `fps`, `record` |

See [Writing your own functions](internals.md#writing-your-own-functions) to extend the library.
