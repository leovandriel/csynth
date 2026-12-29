#ifndef CSYNTH_CONTROLS_H
#define CSYNTH_CONTROLS_H

#include <math.h>

#include "../../core/func.h"
#include "../../util/error.h"
#include "../filter/slope.h"
#include "../gen/gens.h"
#include "../op/ops.h"
#include "./actuate.h"
#include "./key.h"
#include "./keyboard.h"
#include "./keys.h"
#include "./looper.h"
#include "./midi_keyboard.h"
#include "./midi_value.h"
#include "./mute.h"
#include "./pad.h"
#include "./pause.h"
#include "./replay.h"
#include "./selector.h"
#include "./stepper.h"
#include "./track.h"
#include "./trigger.h"

#define DEFAULT_REC_FILENAME "output/default.rec"
#define MIDI_KEYBOARD_NOTE_COUNT 10
#define KEYBOARD_SEMITONES 12

/** @brief Shorthand for `trigger_create`. */
Func *trigger(int key, Func *input) { return trigger_create(key, input); }

/** @brief Shorthand for `mute_create`, starting unmuted. */
Func *mute(int key, Func *input) { return mute_create(key, 0, input); }
/** @brief Shorthand for `mute_create`, starting muted. */
Func *unmute(int key, Func *input) { return mute_create(key, 1, input); }

/** @brief Shorthand for `pause_create`, starting paused. */
Func *pause_play(int key, Func *input) { return pause_create(key, 0, 0, input); }
/** @brief Shorthand for `pause_create`, starting playing. */
Func *play_pause(int key, Func *input) { return pause_create(key, 0, 1, input); }
/** @brief Shorthand for `pause_create`, starting paused and reset on play. */
Func *pause_reset(int key, Func *input) { return pause_create(key, 1, 0, input); }
/** @brief Shorthand for `pause_create`, starting playing and reset on pause. */
Func *reset_pause(int key, Func *input) { return pause_create(key, 1, 1, input); }

/** @brief Shorthand for `selector_create`. */
#define selector(key, ...) (selector_create(key, ARGS_FUNC(__VA_ARGS__)))

/** @brief Shorthand for `stepper_create`. */
Func *stepper(int key, double value, double delta) { return stepper_create(key, value, delta, -FLT_MAX, FLT_MAX, 0); }
/** @brief Shorthand for `stepper_create` with relative increments. */
Func *stepper_rel(int key, double value, double perc) { return stepper_create(key, value, perc, -FLT_MAX, FLT_MAX, 1); }

/** @brief Shorthand for `track_create`. */
Func *track(const char *filename, Func *input) { return track_create(filename, input); }
/** @brief Shorthand for `track_create` with default filename. */
Func *track_(Func *input) { return track(DEFAULT_REC_FILENAME, input); }

/** @brief Shorthand for `replay_create` with based on tempo tick. */
Func *replay(const char *filename, Func *input) { return replay_create_filename(filename, param_create(EvalParamTempoTick), input); }
/** @brief Shorthand for `replay_create` with default filename and tempo tick.
 * */
Func *replay_(Func *input) { return replay(DEFAULT_REC_FILENAME, input); }

/** @brief Shorthand for `actuate_create`. */
Func *actuate(int key) { return actuate_create(key); }

/** Limit normalized knob movement to derivative units per second of wall time. */
Func *knob_smooth(int channel, int control, Func *derivative)
{
    return slope_create(mul(param_wall_tick(), derivative), midi_value_create(MidiTypeController, channel, control));
}

/** Seconds for a full turn. Nonpositive durations disable smoothing. */
Func *knob_slew(int channel, int control, double seconds)
{
    return seconds > 0 ? knob_smooth(channel, control, const_(1 / seconds)) : midi_value_create(MidiTypeController, channel, control);
}

/** Map a smoothed controller linearly at audio rate. */
Func *knob_time(int channel, int control, Func *min, Func *max, double seconds)
{
    return lerp(min, max, knob_slew(channel, control, seconds));
}

Func *knob(int channel, int control, Func *min, Func *max) { return knob_time(channel, control, min, max, .02); }
Func *knob_(int channel, int control, double min, double max) { return knob(channel, control, const_(min), const_(max)); }

/** Map each controller change exponentially and ramp to the target at audio rate. */
Func *knob_ex_time(int channel, int control, Func *min, Func *max, double seconds)
{
    return midi_value_ex_create(channel, control, min, max, seconds);
}

Func *knob_ex(int channel, int control, Func *min, Func *max) { return knob_ex_time(channel, control, min, max, .02); }
Func *knob_ex_(int channel, int control, double min, double max) { return knob_ex(channel, control, const_(min), const_(max)); }

/** @brief Note velocity from zero to one, local to the current voice. */
Func *velocity(void) { return param(EvalParamVelocity); }
/** @brief Play a single key with velocity as gain. Use key_create for a custom response. */
Func *key(int channel, int pitch, Func *input) { return key_create(channel, pitch, mul(velocity(), input)); }
/** @brief Shorthand for `pad_create`. */
Func *pad(int channel, int pad, Func *input) { return pad_create(channel, pad, input); }
/** @brief Shorthand for `midi_value_create`, using pitch bend and pitch tick.
 * */
Func *bend(int channel, Func *factor, Func *input) { return scale(EvalParamPitchTick, pow_op(factor, midi_value_create(MidiTypePitchBend, channel, 0)), input); }
/** @brief Shorthand for `bend`, using double arguments. */
Func *bend_(int channel, double factor, Func *input) { return bend(channel, const_(factor), input); }

/** @brief Shorthand for `keyboard_create`, using KEYBOARD_SEMITONES. */
Func *keyboard(keyboard_control_func control, Func *input) { return keyboard_create(KEYBOARD_SEMITONES, control, input); }
/** @brief Shorthand for `keyboard_create`, using pitch shift. */
Func *keyboard_shift(keyboard_control_func control, Func *semitones, Func *input) { return keyboard(control, pitch_shift_ratio(semitones, const_(KEYBOARD_SEMITONES), input)); }
/** @brief Shorthand for `keyboard_shift`, using double arguments. */
Func *keyboard_shift_(keyboard_control_func control, double semitones, Func *input) { return keyboard_shift(control, const_(semitones), input); }
/** @brief Play an instrument that handles velocity itself. */
Func *midi_keyboard_voice(int channel, Func *input) { return midi_keyboard_count(channel, KEYBOARD_SEMITONES, MIDI_KEYBOARD_NOTE_COUNT, input); }
/** @brief Play each voice with velocity as gain. */
Func *midi_keyboard(int channel, Func *input) { return midi_keyboard_voice(channel, mul(velocity(), input)); }
/** @brief Shorthand for `midi_keyboard_count`, using pitch shift. */
Func *midi_keyboard_shift(int channel, Func *semitones, Func *input) { return midi_keyboard(channel, pitch_shift_ratio(semitones, const_(KEYBOARD_SEMITONES), input)); }
/** @brief Shorthand for `midi_keyboard_shift`, using double arguments. */
Func *midi_keyboard_shift_(int channel, double semitones, Func *input) { return midi_keyboard_shift(channel, const_(semitones), input); }

Func *looper_keyboard(int key, Func *interval, Func *input) { return looper_keyboard_create(key, dvd(param(EvalParamTempoTick), interval), input); }
Func *looper_keyboard_(int key, double interval, Func *input) { return looper_keyboard(key, const_(interval), input); }
Func *looper_midi(int channel, int control, Func *interval, Func *input) { return looper_midi_create(channel, control, dvd(param(EvalParamTempoTick), interval), input); }
Func *looper_midi_(int channel, int control, double interval, Func *input) { return looper_midi(channel, control, const_(interval), input); }

#endif // CSYNTH_CONTROLS_H
