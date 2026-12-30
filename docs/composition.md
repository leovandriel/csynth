# Composition

## Cycling through notes

The [duet](../README.md#composition) uses a second `cycle` to alternate
between two endings. To vary the ending at random, use
[`choose`](../demo/func/comp/choose.c) in the same spot.

```c
    func notes = cycle(D4, A4, F4, choose(E4, C5, G4));
    func pluck = decay_(.12, triangle(notes));
    play(loop_(.3, pluck));
```

Each phrase starts with D4, A4 and F4. For the fourth note, `choose`
picks E4, C5 or G4. It can pick the same note twice in a row.

You can build a cycle from three operations. In
[`cycle_by`](../src/func/comp/comps.h), `sum` counts steps,
[`sample`](../demo/func/time/sample.c) advances the counter once per note,
and [`pick`](../demo/func/comp/pick.c) plays the selected input.
Wrap a melody in [`continuous`](../demo/func/time/continuous.c) to let it
keep playing while the loop restarts the envelope.

## Strumming a chord

With an [array of functions](functions.md), we can build a sound with a
plain old `for` loop. Let's strum a G chord on the guitar.

```c
    func chord[] = {G2, B2, D3, G3, B3, G4};
    func notes[6];
    for (int i = 0; i < 6; i++)
    {
        notes[i] = delay_(.1 * i, karplus_strong_(chord[i], .5));
    }
    func strum = add_create(6, notes);
    play(strum);
```

Each pass through the loop creates a string using the
[Karplus–Strong](../src/func/gen/karplus_strong.h) method. We pluck each string
a tenth of a second after the previous one and mix all six with
[add_create](../src/func/op/add.h). Try leaving out the delay.

## Sharing a signal

By default, each use of a function gets its own state. Use the same plucked
string twice and delay the second one to hear a new pluck while the first
is still ringing.

Use [`let`](../demo/func/time/let.c) to reuse a sample inside an expression.
For example, `let(x, lerp(x, distortion_(2, x), _(.4)))` plays `x` once
and mixes its clean and distorted sound. Each use of the expression
has its own input and follows the surrounding pitch, timing and resets.
Inside the expression, each use of the same `x` reads its current sample.
To transpose the sound, put `pitch` around the whole `let` or in `x` itself.

Use [`share`](../src/func/time/share.h) to play a signal once and reuse its
current sample. In [Night Train](../demo/pieces/night_train.c), the same
chords feed two different reverbs. The sampler evaluates each source
once per frame, before anything that reads it. A shared source keeps
playing even when its listeners rest or restart.
