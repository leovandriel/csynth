# How it works

CSynth represents audio synthesis as a directed acyclic graph (DAG) of
functions. This architecture provides flexibility and composability while
keeping the core implementation minimal and easy to understand.

The function graph is built using `*_create` functions or helper functions like
`sine` and `saw`. This allows for a functional programming style where the audio
composition is separate from the generation. The composition can be programmed
directly in C. See [func.h](../src/core/func.h) for details.

## Generators and resets

The [sampler](../src/io/sampler.h) builds [generator trees](../src/core/gen.h)
from the function graph.

Use `gen_reset` to return a generator to its initial state. For example,
`restart(hits, sound)` resets the sound on each positive sample of `hits`,
so its envelope starts again. Each function can customize reset behavior
with `FuncFlag` or a reset callback.

While flexible and composable, this architecture has performance implications
since even simple compositions can require hundreds of generators. To manage
this, CSynth uses different evaluation rates:

- `COMPUTE_RATE` sets how often the sampler raises `compute_flag` for
  expensive calculations like updating filter coefficients.

## Writing your own functions

What if you'd like to write your own function? The easiest way to get
started is with [wrap](../src/func/gen/wrap.h), which passes each sample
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
[func_create](../src/core/func.h). Here's the same filter calling `gen_eval`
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
[func.h](../src/core/func.h).

Another way to learn more about `func_create` is to look at the implementation
of basic functions like [saw](../src/func/gen/saw.h) and
[lpf](../src/func/filter/lpf.h). Some of the notation is slightly different from
the examples, e.g. sources use `Func *` instead of `func` and `const_()` instead
of `_()`. This is because the examples use short-hand helpers, while the source
avoids those. Other than that, there is no specific distinction and example code
can easily make its way into the function library.
