# CSynth design principles

## Making music

- **A composition is a C program.** One expression can be a whole piece.
  Use the full language to decide what happens next. Pitch, meter and
  repetition are up to the composer.

- **Keep small ideas small.** Put useful defaults in shorthands. Let the
  composer replace a constant with a changing signal or a built-in sound
  with their own, one choice at a time.

- **Encourage experimentation.** Make it easy to change one detail and
  hear the difference. Give unusual inputs their natural meaning wherever
  possible. Let the composer decide what sounds good.

## Building sounds

- **Compose at every scale.** An instrument is a small composition.
  A composition can itself be an instrument. Use ordinary C functions
  to name and combine sounds, playing techniques and phrases.

- **Treat sound and control alike.** The same signal can be heard
  directly, shape another sound or steer the course of a piece.
  Use the values a function produces without inspecting how it works.

- **Build from fundamental operations.** Try composing existing functions
  first. Keep sample-by-sample math in carefully chosen primitives, each
  useful on its own. Build shorthands and instruments freely, including
  many interpretations of the same instrument.

- **Make time and state explicit.** Show when a function advances, what
  it remembers and when it starts over. Each use has independent state
  by default. Sharing a running signal is a deliberate choice.

## Building CSynth

- **Keep systems independent.** Build small parts that are useful on
  their own. Make their connections explicit. Let complexity emerge
  from the way the composer puts them together.

- **Write code people can learn from.** Write shorthands like compositions.
  A musician who knows a little C should be able to follow a sound down
  to the math behind each sample. Handle errors in the underlying operations.

- **Keep performance understandable.** Make it clear what runs on every
  sample. Measure real pieces and listen. Keep live playback responsive
  and leave room for slower techniques offline. When an optimization
  changes the sound or behavior, let the composer choose.

- **Pay for what you use.** Keep dependencies, state and computation
  with the features that need them. Synthesis and WAV rendering should
  need only a C compiler and standard libraries.

---

**Let the music guide the design.** Try an idea in a sketch. Play it,
change it and listen for what happens. Bring the useful parts back into
the library for the next piece.
