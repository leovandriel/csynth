#ifndef CSYNTH_GENS_H
#define CSYNTH_GENS_H

#include "../op/ops.h"
#include "../time/times.h"
#include "./bandlimited.h"
#include "./const.h"
#include "./crack.h"
#include "./field.h"
#include "./gauss.h"
#include "./harmonics.h"
#include "./impulse.h"
#include "./karplus_strong.h"
#include "./notes.h"
#include "./param.h"
#include "./partials.h"
#include "./pink.h"
#include "./rand.h"
#include "./saw.h"
#include "./sine.h"
#include "./square.h"
#include "./triangle.h"
#include "./uniform.h"
#include "./wav.h"
#include "./waveguide.h"
#include "./wrap.h"

#define ZERO_ (0.0)
#define ZERO (const_(ZERO_))

#define ONE_ (1.0)
#define ONE (const_(ONE_))

/** Accumulate pitch in radians at audio rate. Keep full turns for fractional ratios. */
Func *phase(Func *frequency)
{
    return sum(mul(_(2 * PI), frequency, param(EvalParamPitchTick)));
}

/** Audio rate. Rebuild the spectrum when any trailing control changes. */
#define partials_at(__frequency, __count, __shape, ...) (partials_at_create(__count, __shape, ARGS_FUNC(phase(__frequency), timer(EvalParamSustainTick), __VA_ARGS__)))

/** Audio rate. Copy the spectrum at construction and sum one damped cosine per partial. */
Func *partials(Func *frequency, size_t count, const Partial *parts)
{
    return partials_create(phase(frequency), timer(EvalParamSustainTick), count, parts);
}

/** @brief Audio rate. Advance every sample and update frequency on compute ticks. */
Func *sine(Func *frequency) { return sine_create(mul(param(EvalParamPitchTick), frequency)); }
/** @brief Audio rate. Sine oscillator with constant frequency. */
Func *sine_(double frequency) { return sine(const_(frequency)); }
/** @brief Create a sawtooth wave oscillator with variable frequency */
Func *saw(Func *frequency) { return saw_create(mul(param(EvalParamPitchTick), frequency)); }
/** @brief Create a sawtooth wave oscillator with constant frequency */
Func *saw_(double frequency) { return saw(const_(frequency)); }
/** @brief Create a square wave oscillator with variable frequency */
Func *square(Func *frequency) { return square_create(mul(param(EvalParamPitchTick), frequency)); }
/** @brief Create a square wave oscillator with constant frequency */
Func *square_(double frequency) { return square(const_(frequency)); }

/** Audio rate. One recurrence step per harmonic below Nyquist, up to max_harmonic. */
Func *harmonics(Func *frequency, size_t max_harmonic, harmonics_weight weight) { return harmonics_create(mul(param(EvalParamPitchTick), frequency), max_harmonic, weight); }
Func *harmonics_(double frequency, size_t max_harmonic, harmonics_weight weight) { return harmonics(const_(frequency), max_harmonic, weight); }

// Leave headroom for both waveforms. The Fourier sum can exceed ±1 near a jump.
Func *bandlimited_square(Func *frequency) { return harmonics(frequency, BANDLIMITED_MAX_HARMONIC, bandlimited_square_weight); }
Func *bandlimited_square_(double frequency) { return bandlimited_square(const_(frequency)); }
Func *bandlimited_saw(Func *frequency) { return harmonics(frequency, BANDLIMITED_MAX_HARMONIC, bandlimited_saw_weight); }
Func *bandlimited_saw_(double frequency) { return bandlimited_saw(const_(frequency)); }

/** @brief Create a triangle wave oscillator with variable frequency */
Func *triangle_skew(Func *frequency, Func *skew) { return triangle_create(mul(param(EvalParamPitchTick), frequency), skew); }
/** @brief Create a triangle wave oscillator with variable frequency */
Func *triangle_skew_(Func *frequency, double skew) { return triangle_skew(frequency, const_(skew)); }
/** @brief Create a triangle wave oscillator with variable frequency */
Func *triangle(Func *frequency) { return triangle_skew(frequency, const_(0)); }
/** @brief Create a triangle wave oscillator with constant frequency */
Func *triangle_(double frequency) { return triangle(const_(frequency)); }

/** @brief Create a Karplus-Strong string model with variable frequency and decay */
Func *karplus_strong(Func *frequency, Func *decay) { return karplus_strong_create(mul(param(EvalParamPitchTick), frequency), dvd(param(EvalParamSustainTick), decay)); }
/** @brief Create a Karplus-Strong string model with variable frequency and constant decay */
Func *karplus_strong_(Func *frequency, double decay) { return karplus_strong(frequency, const_(decay)); }

/** @brief Create a WAV file player with custom filename */
Func *wav(const char *filename) { return wav_filename(filename, 0, param_create(EvalParamPitchTick)); }
/** @brief Create a WAV file player with default filename */
Func *wav_(void) { return wav(DEFAULT_WAV_FILENAME); }

/** @brief Roll a zero-based die on every sample. */
Func *roll_seed(size_t seed, size_t sides) { return rand_roll_create(seed, sides); }
Func *roll(size_t sides) { return roll_seed(0, sides); }

/** @brief Create a white noise generator */
Func *white(void) { return uniform_create(); }
/** @brief Create a pink noise generator */
Func *pink(void) { return pink_create(); }
/** @brief Create a Gaussian noise generator */
Func *gauss(void) { return gauss_create(); }
/** @brief Create a crackle generator with variable frequency */
Func *crack(Func *frequency) { return crack_create(mul(param(EvalParamPitchTick), frequency)); }
/** @brief Create a crackle generator with constant frequency */
Func *crack_(double frequency) { return crack(const_(frequency)); }

#endif // CSYNTH_GENS_H
