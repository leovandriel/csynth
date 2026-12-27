#ifndef CSYNTH_EFFECTS_H
#define CSYNTH_EFFECTS_H

#include "../filter/filters.h"
#include "../gen/gens.h"
#include "../time/times.h"
#include "./chorus.h"
#include "./compressor.h"
#include "./convolve_direct.h"
#include "./convolve_fft.h"
#include "./convolve_hybrid.h"
#include "./distortion.h"
#include "./dynamic_eq.h"
#include "./octaves.h"
#include "./reverb.h"
#include "./unison.h"

Func *convolve(size_t length, Func *response, Func *input) { return convolve_hybrid_create(length, 256, response, input); }

Func *convolve_direct(size_t length, Func *response, Func *input) { return convolve_direct_create(length, response, input); }

/** @brief Offline only. Reads ahead in whole blocks. See convolve_fft_create. */
Func *convolve_fft(size_t length, Func *response, Func *input) { return convolve_fft_create(length, fourier_next_power_of_two(length), response, input); }

static Func *convolve_duration_tick(double duration)
{
    return duration > 0 && isfinite(duration) ? dvd_(param(EvalParamPitchTick), duration) : NULL;
}

/**
 * Capture a duration in pitch time. Sample the pitch tick on the first
 * evaluation and again after each reset. Later modulation still reaches
 * the response and input, but leaves the capture length unchanged.
 * A tick that yields no usable frames gives silence until the next reset.
 */
Func *convolve_seconds(double duration, Func *response, Func *input) { return convolve_hybrid_tick_create(convolve_duration_tick(duration), 256, response, input); }
Func *convolve_direct_seconds(double duration, Func *response, Func *input) { return convolve_direct_tick_create(convolve_duration_tick(duration), response, input); }
/** @brief Offline only. Reads ahead in whole blocks. See convolve_fft_create. */
Func *convolve_fft_seconds(double duration, Func *response, Func *input) { return convolve_fft_tick_create(convolve_duration_tick(duration), response, input); }

/** @brief Create a dynamic range compressor with variable threshold, ratio, attack and release */
Func *compressor(Func *threshold, Func *ratio, Func *attack, Func *release, Func *input) { return compressor_create(threshold, ratio, dvd(param(EvalParamSustainTick), attack), dvd(param(EvalParamSustainTick), release), input); }
/** @brief Create a dynamic range compressor with constant threshold, ratio, attack and release */
Func *compressor_(double threshold, double ratio, double attack, double release, Func *input) { return compressor(const_(threshold), const_(ratio), const_(attack), const_(release), input); }

/** @brief Create a chorus effect with variable modulation, delay and depth */
Func *chorus(Func *modulation, Func *delay, Func *depth, Func *input) { return chorus_create(param(EvalParamPitchTick), modulation, delay, depth, input); }
/** @brief Create a chorus effect with variable modulation but constant delay and depth */
Func *chorus_(Func *modulation, double delay, double depth, Func *input) { return chorus(modulation, const_(delay), const_(depth), input); }

Func *reverb(Func *interval, Func *decay, Func *input) { return reverb_create(dvd(param(EvalParamSustainTick), interval), decay, input); }
Func *reverb_(double interval, double decay, Func *input) { return reverb(const_(interval), const_(decay), input); }

Func *detune(Func *derange, Func *tune, Func *input) { return pitch(add_(1, mul(derange, tune)), input); }
Func *detune_(double derange, Func *tune, Func *input) { return detune(const_(derange), tune, input); }

/** Give each voice its own repeatable detune sequence across note resets. */
Func *unison_seed(size_t seed, size_t count, Func *derange, Func *input)
{
    Func *voices = add_create(count, NULL);
    if (voices)
    {
        Random seeds = random_create(seed);
        for (size_t i = 0; i < count; i++)
        {
            Func *tune = sample(rand_seed_create(random_unsigned_long(&seeds)));
            voices->args[i] = detune(derange, tune, input);
        }
    }
    return avg_sum(voices);
}

Func *unison(size_t count, Func *derange, Func *input) { return unison_seed(0, count, derange, input); }
Func *unison_(size_t count, double derange, Func *input) { return unison(count, const_(derange), input); }

Func *octaves(int range, Func *gain, Func *input) { return octaves_create(range, gain, input); }
Func *octaves_(int range, double gain, Func *input) { return octaves(range, const_(gain), input); }

#endif // CSYNTH_EFFECTS_H
