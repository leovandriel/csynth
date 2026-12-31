# Composition

The [duet](../demo/tutorial/duet.c) plays two loops at once. Each loop
sets the pace for one instrument, and `cycle` supplies the pitches.
You can change any of those parts independently.

To try an example, replace the body of `main` in `duet.c` and run it again.

## Cycling through notes

The piano in the duet alternates between two endings. Replace the inner
`cycle` with [`choose`](../demo/func/comp/choose.c) to pick the last note
at random. Here's the same idea with a short plucked sound.

```c
    func notes = cycle(D4, A4, F4, choose(E4, C5, G4));
    func pluck = decay_(.12, triangle(notes));
    return play(loop_(.3, pluck));
```

Each phrase starts with D4, A4 and F4. The last note can repeat from one
phrase to the next. Use `choose_seed(42, E4, C5, G4)` to try a different,
repeatable sequence.

[`cycle_by`](../src/func/comp/comps.h) lets you set the step size. Try
`cycle_by(_(-1), D4, A4, F4, E4)` to start on D4 and go backwards.
Underneath, `sum` counts steps, [`sample`](../demo/func/time/sample.c)
reads the counter once per note, and [`pick`](../demo/func/comp/pick.c)
selects the input at that index.

## Letting notes overlap

Play the same three piano notes twice. The first time, each note stops
when the next one starts. The second time, all three notes ring together.

```c
    func low = piano_electric(D3);
    func mid = piano_electric(A3);
    func high = piano_electric(E4);

    func separate = seq_fix_(.3, low, mid, high);
    func together = mix_fix_(.3, low, mid, high);
    return play_time(4, mul_(.35, seq_fix_(2, separate, together)));
```

`seq_fix_` gives each input a fixed duration, including the last one.
[`mix_fix_`](../demo/func/comp/mix.c) uses that interval between starts
and lets each sound run. `add(low, mid, high)` starts all three at once.

For uneven spacing, give each note a start time in seconds from the
beginning of the phrase. Replace the `together` line above with

```c
    func together = mix_abs(ZERO, low, _(.12), mid, _(.65), high);
```

`seq_abs` takes the same pairs of times and sounds, switching to each
new sound at its start time. The last sound continues until you stop it.

## Strumming a chord

A C loop can arrange the notes too. Here each pass adds another string,
starting a tenth of a second after the previous one.

```c
    func chord[] = {G2, B2, D3, G3, B3, G4};
    func notes[6];
    for (int i = 0; i < 6; i++)
    {
        notes[i] = delay_(.1 * i, karplus_strong_(chord[i], .5));
    }
    return play_time(4, mul_(.2, add_create(6, notes)));
```

[Karplus–Strong](../src/func/gen/karplus_strong.h) models a plucked string.
Change `.1 * i` to `.02 * (5 - i)` for a quick upstroke.
The [guitar sketch](../demo/sketches/guitar.c) combines strokes into a rhythm.

## Rhythm and accents

Each character below lasts an eighth of a second. A dot starts a kick
and a space lets the previous hit ring. The snare takes a touch value from
`1` (light) to `9` (full).

```c
    func kick = pattern_(".   .   .   .   ", .125, 0, bdrum());
    func snare = accents_("    9  3    8  2", .125, snare_crisp_touch);
    func beat = loop_(2, add(kick, snare));
    return play(mul_(.4, beat));
```

The loop repeats all 16 steps. The third argument to
[`pattern_`](../demo/func/comp/pattern.c) adds random timing offsets.
Zero keeps the kicks on the grid. [`accents_`](../demo/func/comp/accents.c)
calls the instrument once for each digit to build the different strokes.

Wrap `beat` in [`tempo_(1.5, beat)`](../demo/func/time/tempo.c) to play
the pattern 50% faster at the same pitch.

## Rests and resets

A rest can change what you hear when the music resumes.
The [rests sketch](../demo/sketches/rests.c) plays a six-note phrase
in pairs, with half a second of silence between pairs.

```shell
./demo/sketches/rests.c
```

| How the rest works | Pairs you hear |
| --- | --- |
| `seq_loop_(.5, phrase, ZERO)` starts the phrase over | Low, low, low |
| `seq_loop_(.5, continuous(phrase), ZERO)` pauses it | Low, middle, high |
| `mul(seq_loop_(.5, ONE, ZERO), phrase)` mutes it | Low, high, middle |

`seq_loop_` repeats a sequence with a fixed time per step.
[`continuous`](../demo/func/time/continuous.c) blocks resets, so the
phrase keeps its place until the next step that plays it. In the muted
version, `mul` reads both inputs even when one of them is zero. The
phrase keeps advancing in silence.

## Sharing a signal

Using the same `func` twice normally gives you two independent performances.

Use [`let`](../demo/func/time/let.c) to reuse a sample inside an expression.
For example, `let(x, lerp(x, distortion_(2, x), _(.4)))` mixes clean and
distorted versions of the same sound. Each time `let` runs, it reads `x`
once. Both uses of `x` in `lerp` get that sample.

Each copy of the expression follows its own timing and resets. To
transpose the sound, put `pitch` around the whole `let` or in `x` itself.

Use `share` when a signal should keep playing independently of its
listeners. Here the right channel drops in and out of the melody
playing on the left.

```c
    func notes = seq_loop_(.25, D4, F4, A4, C5, E5, G5);
    func pluck = decay_(.07, sine(continuous(notes)));
    func melody = share(mul_(.3, loop_(.25, pluck)));
    return play_stereo(melody, seq_loop_(.25, ZERO, melody));
```

The left channel plays every note. The right joins on the second note
of each pair. [`share`](../demo/func/time/share.c) keeps one source
running even when the right channel rests. Both channels read its
current sample. Remove `share` and the right side plays its own melody,
starting on D4 and advancing only while you hear it.

## Without a beat

A composition can change continuously. Here two slow waves move the
pitches of a pair of tones independently.

```c
    func a = sine(kr_range_(219, 221, sine_(.07)));
    func b = sine(kr_range_(220, 224, sine_(.113)));
    return play(mul_(.2, add(a, b)));
```

As the pitches approach each other, the beating slows down. Change
either range to move the tones further apart.
