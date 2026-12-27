# CSynth design principles

- **A composition is a C program.** It can be as simple as an expression
  or use the full language to decide what happens next.

- **Compose at every scale.** An instrument is a small composition.
  A composition can itself be an instrument. Use the same vocabulary
  to build sounds, playing techniques, phrases and whole pieces. Let
  ordinary C functions give musical ideas names and structure.

- **Leave musical form to the composer.** The core should work equally
  well for a single sound, a scored performance or a process that evolves
  indefinitely. Pitch, meter and repetition are choices a program can make.

- **Leave room for experimentation.** Give unusual inputs their natural
  meaning wherever possible. Let the composer decide which results are
  musically interesting.

- **Keep the common case brief.** A few lines of ordinary C should be
  enough to hear an idea. Put sensible defaults in shorthand functions
  so the underlying operations remain general.

- **Offer finer control a step at a time.** Let a composer replace a
  constant with a changing signal or a built-in function with a custom
  one without rewriting the rest of the composition.

- **Treat sound and control alike.** A function's role comes from
  where it is used. The same signal can be heard directly, shape another
  sound or control how a composition unfolds.

- **Make time and state easy to understand.** A composer should be able
  to tell when a function advances, when it starts over and what it
  remembers. Reusing a function gives each use independent state.
  Make sharing a running signal an explicit choice. Let the composer
  control how time passes in different parts of a composition.

- **Build from fundamental operations.** Try expressing a new idea with
  existing functions first. If that proves difficult, look for the
  smallest operation that has meaning on its own and makes other ideas
  easier to express. Keep the sample-by-sample math in carefully chosen
  primitives. A function should depend on the values its inputs produce
  without inspecting how they are implemented. The way the functions
  fit together should show how the sound is made.

- **Write shorthands like compositions.** A musician who knows a little C
  should be able to read the definition of a shorthand or instrument,
  see how the parts fit together and try changing one. Handle errors in
  the underlying operations so the music stays easy to follow.

- **Welcome different interpretations.** Make room for many versions of
  the same instrument, from a few simple operations to a detailed model.
  Each is a function someone can play, adapt or build on.

- **Let the music guide the design.** Develop new ideas in sketches and
  pieces. Look for useful operations and techniques as they emerge
  from making music.

- **Write code people can learn from.** A reader should be able to follow a sound
  from the composition down to the math that produces each sample.
  Prefer straightforward code, even when that means a little repetition.

- **Leave room for live composition.** A small cost per sample adds up
  across voices, partials and channels. Move expensive calculations out
  of the sample loop where possible. Update slow controls at compute
  rate. For audio-rate signals, try a recurrence or a cheap approximation
  and check how it sounds.

- **Keep performance easy to reason about.** Choose simple, efficient
  algorithms. A reader should be able to tell which operations run for
  each sample. Measure performance on real pieces before adding complexity.
  When a faster approach changes the sound or behavior, let the composer
  choose.

- **Shorten the path from edit to sound.** Make it easy to run a sketch,
  change one detail and hear the difference. Keep examples short and
  playable. Test the behavior in code and judge the sound by ear.

- **Make room for offline rendering.** Live playback gives immediate
  feedback. Rendering to a file lets a composition take as much time as
  it needs. Keep both paths open to the same musical ideas.

- **Keep the core self-contained.** Synthesis and WAV rendering should
  need only a C compiler and standard libraries. Keep device and platform
  dependencies with the features that use them.
