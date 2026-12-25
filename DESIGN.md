# CSynth design principles

- **A composition is a C program.** It can be as simple as an expression
  or use the full language to decide what happens next.

- **Leave musical form to the composer.** The core should work equally
  well for a single sound, a scored performance or a process that evolves
  indefinitely. Pitch, meter and repetition are choices a program can make.

- **Keep the common case brief.** A few lines of ordinary C should be
  enough to hear an idea. Put sensible defaults in shorthand functions
  so the underlying operations remain general.

- **Offer finer control a step at a time.** Let a composer replace a
  constant with a changing signal or a built-in function with a custom
  one without rewriting the rest of the composition.

- **Treat sound and control alike.** A function's role comes from
  where it is used. The same signal can be heard directly, shape another
  sound or control how a composition unfolds.

- **Build from fundamental operations.** Look for the smallest parts that
  have meaning on their own. Keep the sample-by-sample math in carefully
  chosen primitives. Compose functions freely into shorthands, instruments
  and whole pieces. The way the functions fit together should show how
  the sound is made.

- **Welcome different interpretations.** Make room for many versions of
  the same instrument, from a few simple operations to a detailed model.
  Each is a function someone can play, adapt or build on.

- **Write code people can learn from.** A reader should be able to follow a sound
  from the composition down to the math that produces each sample.
  Prefer straightforward code, even when that means a little repetition.

- **Shorten the path from edit to sound.** Make it easy to run a sketch,
  change one detail and hear the difference. Keep examples short and
  playable. Test the behavior in code and judge the sound by ear.

- **Make room for offline rendering.** Live playback gives immediate
  feedback. Rendering to a file lets a composition take as much time as
  it needs. Keep both paths open to the same musical ideas.

- **Keep the core self-contained.** Synthesis and WAV rendering should
  need only a C compiler and standard libraries. Keep device and platform
  dependencies with the features that use them.
