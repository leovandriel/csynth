#ifndef UNDERTOW_H
#define UNDERTOW_H

#include "../../src/func/all.h"
#include "../../src/io/writer.h"
#include "../../src/run/play.h"

// Undertow. 168 bpm. T is a sixteenth. The instruments share a clock, not a phrase length.
#define T (15.0 / 168)
#define PAIR (32 * T)
#define ROUND (4 * PAIR)

// TAPE keeps the busier break for the later cut-up. LIVE_KIT and DUCK
// use the same kick score throughout the first 64 bars.
typedef enum
{
    LIVE_KIT,
    DUCK,
    TAPE
} Part;

// Three attacks, spaced three and then five sixteenths apart.
// The reply enters three beats later, on the other side of the bar line.
static func figure(double start, func a, func b, func c)
{
    return add(delay_(start * T, a), delay_((start + 3) * T, b), delay_((start + 8) * T, c));
}

static func wood_rim(double f)
{
    func wood = add(decay_(.026, sine_(f)), mul_(.46, decay_(.012, sine_(1.64 * f))));
    func edge = decay_(.011, bandpass_(2350, 1.2, white()));
    return add(mul_(.42, wood), edge);
}

// In the second half the backbeat moves. Keep the kick and its gain
// envelope on the same score, including the short pickups before the bass.
static func deep_kicks(accents_voice hit)
{
    // Let the last pickup carry over the missing downbeat.
    return accents_("                "
                    "        8      6"
                    "       8     6  "
                    " 5       8      "
                    "9     6   8     "
                    "  8    6  9    5"
                    "9     7  8    7 "
                    "9    6    9     ",
                    T, hit);
}

static func fast_kicks(accents_voice hit, bool last, Part part)
{
    func trip = accents_("9     6   9  6  "
                         "  8    6  9    5",
                         T, hit);
    // Bars 33–38. The low end repeats the same two hits. Each pair
    // picks up one more offbeat, first in the reply, then in the call.
    func ground = accents_("9         8     "
                           "9         8     ",
                           T, hit);
    func echo = accents_("9         8     "
                         "9     6   8     ",
                         T, hit);
    func both = accents_("9     6   8     "
                         "9     6   8     ",
                         T, hit);
    func fall = accents_("9    6    8   5 "
                         " 9    7  8    6 ",
                         T, hit);
    func rise = accents_("9     7  8      "
                         "9  6      8     ",
                         T, hit);
    func close = accents_("9         8     "
                          "9      6  8     ",
                          T, hit);
    if (!last)
        return seq_fix_(PAIR, ground, echo, both, rise);
    if (part == TAPE)
        return seq_fix_(PAIR, fall, trip, rise, close);
    // Land squarely after the stop. Bring the displaced kick back
    // only after the snare has played the short-long figure in full.
    func lean = accents_("9     6   8     "
                         "9      6  8   5 ",
                         T, hit);
    return seq_fix_(PAIR, echo, lean, rise, close);
}

static func kicks(accents_voice hit, Part part)
{
    func a = accents_("9         8     "
                      "9      5  8     ",
                      T, hit);
    func b = accents_("9         8     "
                      "9  5     8      ",
                      T, hit);
    func opening = seq_fix_(PAIR, a, b, a, b);

    // Anticipate the octave at 6 or 18. Use this score for the bass duck too.
    func lead = accents_("9    6    8     "
                         "9      6  8     ",
                         T, hit);
    func follow = accents_("9         8  6  "
                           " 7      8       ",
                           T, hit);
    func turn = accents_("9    6    8  5  "
                         "9     7  8      ",
                         T, hit);
    func lean = accents_("9         8     "
                         "9     6   8     ",
                         T, hit);
    func exchange = seq_fix_(PAIR, lead, follow, lead, turn);
    // The last 24 sixteenths of bar pair 23–24 are one bar of the incoming beat.
    func pickup = accents_("9       9       "
                           "  6    8        ",
                           T, hit);
    func crossing = seq_fix_(PAIR, a, lean, turn, pickup);
    return seq_fix_(ROUND, opening, exchange, crossing, deep_kicks(hit),
                    fast_kicks(hit, false, part), fast_kicks(hit, true, part));
}

static func dip(func touch)
{
    return mul(touch, rounded_env_(0, .003, .023, .133));
}

// 16 attacks span three bars. The hats accent every fourth attack,
// while the rim keeps marking each one across the bar lines.
static func threes(bool right)
{
    func stick = add(wood_rim(436), mul_(.24, hihat_closed_touch_(.85)));
    func ticks = accents_("9586"
                          "9586"
                          "9586"
                          "9586",
                          3 * T, hihat_closed_touch);
    func wood = loop_(3 * T, smooth_(3 * T, 2.75 * T, stick));
    func line = add(mul_(right ? .33 : .55, wood), mul_(right ? .66 : .40, ticks));
    return smooth_(96 * T, 95 * T, loop_(48 * T, line));
}

// The displaced count trails off. The quick break is audible far away
// before it comes forward, and it overtakes the slow snare mid-phrase.
static func undertow(bool right)
{
    func old = accents_("      6           5           3           6           7           7           4", T, snare_deep_touch);
    func fast = accents_("                "
                         "                "
                         "            5  3"
                         "  3 7  4 3  8  3"
                         "  4 9 5    28   "
                         " 3  9  4  3 8  3"
                         "  4 9  4 3  8  2"
                         "    9   4   8   ",
                         T, snare_crisp_touch);
    func hats = accents_("6 835 745 736 83"
                         "62845 735 7 4 83",
                         T, hihat_closed_touch);
    func flicker = delay_(27 * T, mul_(right ? .58 : .36, loop_(PAIR, hats)));
    func near = add(distortion_(.59, fast), flicker);
    func depth = glide_(26 * T, 83 * T, _(390), _(13900));
    func approach = mul(glide_(28 * T, 78 * T, _(.13), _(1)), lowpass(depth, _(.7), near));
    func beat = mul(smooth_env_(36 * T, 3 * T), loop_(3 * T, wood_rim(391)));
    func taps = delay_(87 * T, accents_("3 57  4  5", T / 2, snare_tight_touch));
    func brush = delay_(115 * T, accents_("4  53  4  6 35 7", T / 2, snare_tight_touch));
    return smooth_(126 * T, 124 * T, add(approach, distortion_(.53, old), mul_(.28, beat), taps, brush));
}

// The original short–long spacing (3 + 5), now played by the snare
// and rim at half and quarter scale. Interleave the replies in the holes.
static func cell(double at, double unit, double speed, bool right)
{
    func tap = pitch_(speed, snare_tight_touch_(.73));
    func tick = mul_(right ? .46 : .68, wood_rim(518));
    func tail = pitch_(speed * .89, snare_crisp_touch_(.57));
    return delay_(at * T, add(tap, delay_(3 * unit * T, tick), delay_(8 * unit * T, tail)));
}

static func fast_kit(bool right, bool last, Part part)
{
    // A steady backbeat with a different answer in the rests each time.
    func plain = accents_("    9       8   "
                          "    9       9   ",
                          T, snare_crisp_touch);
    func ghost = accents_("       3 2      "
                          "  3    4 2      ",
                          T, snare_tight_touch);
    func drag = delay_(13 * T, accents_("  4 36", T / 2, snare_tight_touch));
    func bounce = delay_(21 * T, accents_("3  5  4 36", T / 2, snare_tight_touch));
    func dry = add(plain, ghost);
    func answer = add(plain, drag, bounce);
    func build = add(plain, drag, delay_(16 * T, drag), delay_(7 * T, accents_(" 3 54 ", T / 2, snare_tight_touch)));
    func a = accents_("    9  3   38  4"
                      " 3  9  3  5 8  3",
                      T, snare_crisp_touch);
    func c = accents_("    9   4  39  4"
                      "  5  8  3   9   ",
                      T, snare_crisp_touch);
    func d = accents_("   39   5  38   "
                      " 4  9       8   ",
                      T, snare_crisp_touch);
    func sn = last ? seq_fix_(PAIR, c, a, d, a) : seq_fix_(PAIR, dry, answer, build, d);
    if (last && part == LIVE_KIT)
        sn = seq_fix_(PAIR, plain, dry, d, a);
    func h = accents_("6 847 536 835 73"
                      "5 736 845 637   ",
                      T, hihat_closed_touch);
    func hat = add(mul_(right ? .59 : .33, h), delay_(29 * T, mul_(right ? .32 : .57, hihat_open_touch_(.74))));
    func kit = add(distortion_(.58, sn), loop_(PAIR, smooth_(PAIR, PAIR - .012, hat)));

    func l = cell(6, .5, 1, right);
    func r = cell(21, .5, 1.15, !right);
    func s = cell(13, .25, 1.27, right);
    func t = cell(29, .25, .93, !right);
    func doublet = add(cell(6, .25, 1.13, right), cell(9, .25, .88, !right));
    func flurry = delay_(22 * T, accents_("635 746 5", 6 * T / 9, snare_tight_touch));
    if (!last)
    {
        // The hats cut out with the bass for one eighth. The second
        // time through, let the snare take the space they leave.
        func gate = loop_(16 * T, smooth_(14 * T, 13.75 * T, ONE));
        func stop = seq_fix_(PAIR, gate, ONE, ONE, ONE);
        func body = accents_("    6       5   "
                             "    6       6   ",
                             T, snare_deep_touch);
        func weight = seq_fix_(PAIR, body, body, body, ZERO);
        func back = add(mul(stop, kit), mul_(.51, weight));
        func ending = delay_(3 * PAIR, add(s, flurry));
        return smooth_(125.5 * T, 125 * T, add(back, ending));
    }
    if (part == LIVE_KIT)
    {
        // First just the rim between beats. The next rim has a snare on
        // either side of it, then that whole gesture contracts in time.
        func rim = delay_(7.5 * T, mul_(right ? .44 : .68, wood_rim(518)));
        func replies = seq_fix_(PAIR, add(rim, r), add(l, t), add(doublet, flurry), l);
        // Hand the pulse to the sticks in threes and back to the snare
        // before the roll. Leave the backbeat audible through both.
        func sticks = mul(rounded_env_(26 * T, 42 * T, 67 * T, 85 * T), threes(right));
        func deep = delay_(42 * T, accents_("6   5       7", 3 * T, snare_deep_touch));
        return add(kit, replies, mul_(.64, sticks), mul_(.64, deep));
    }
    func second = seq_fix_(PAIR, add(l, s, r, t), add(doublet, r, t), add(doublet, s, flurry, t), l);

    // The deep drum from the slow break against the faster backbeat.
    // The last two bars shed the extra layers.
    func low = accents_("  8   6 "
                        "  8   7 "
                        "  9   7 "
                        "  8   8 ",
                        3 * T, snare_deep_touch);
    return add(kit, second, threes(right), mul_(.78, low));
}

// A drummer's count-in. Let the lower snare echo the last bright backbeat,
// then arrive two sixteenths early in place of the next one.
static func pivot(bool right)
{
    func fast = accents_("    9       7   "
                         "    8           ",
                         T, snare_crisp_touch);
    func deep = accents_("              6 "
                         "          9     ",
                         T, snare_deep_touch);
    func ticks = accents_("5 7 4 635 7 4 63"
                          "5 734 6         ",
                          T, hihat_closed_touch);
    func hand = add(wood_rim(518), delay_(3 * T, wood_rim(436)), delay_(6 * T, wood_rim(391)));
    func count = add(loop_(3 * T, wood_rim(391)), accents_("63758396", 3 * T, hihat_closed_touch));
    func sticks = seq_abs(_(0), hand, _(8 * T), mul(add_(.53, mul_(.47, smooth_env_(0, 12 * T))), count));
    func brush = delay_(23 * T, accents_("3 245 ", T / 2, snare_tight_touch));
    func open = delay_(29 * T, hihat_open_touch_(.62));
    func kit = add(distortion_(.55, add(fast, deep)), mul_(right ? .60 : .38, ticks),
                   mul_(right ? .40 : .58, sticks), mul_(right ? .28 : .56, open), brush);
    return smooth_(PAIR, PAIR - .015, kit);
}

static func breakbeat(bool right, Part part)
{
    func sn = accents_("    9       8   "
                       "    9       9   ",
                       T, snare_crisp_touch);
    func body = accents_("    6       6   "
                         "    6       6   ",
                         T, snare_deep_touch);
    func back = distortion_(.54, add(sn, delay_(.003, mul_(.47, body))));
    func hats = accents_("5 7 4 635 7 4 63"
                         "5 734 635 7 4   ",
                         T, hihat_closed_touch);
    func open = smooth_(2 * T, 1.35 * T, hihat_open_touch_(.67));
    func kit = add(mul_(.91, back), mul_(right ? .60 : .38, hats), mul_(right ? .30 : .53, delay_(30 * T, open)));
    func main = loop_(PAIR, smooth_(PAIR, PAIR - .01, kit));
    func lead_in = seq_abs(_(0), main, _(96 * T), pivot(right));
    func drums = seq_fix_(ROUND, main, main, lead_in, undertow(right), fast_kit(right, false, part), fast_kit(right, true, part));
    // Back away from the dry kit while the rim continues to ring.
    func veil = rounded_env_(338 * T, 387 * T, 395 * T, 457 * T);
    // A little of the receding snare still crosses the gap. Later
    // let the tail of the fill carry the rhythm through the last stop.
    func send = add(rounded_env_(317 * T, 371 * T, 400 * T, 442 * T),
                    rounded_env_(566 * T, 623 * T, 631 * T, 648 * T));
    func echo = reverb_(3 * T, .44, bandpass_(1860, .71, mul(send, drums)));
    func dry = add(mul(sub(ONE, mul_(.63, veil)), drums),
                   delay_(3 * T, mul_(right ? .32 : .46, echo)));
    func base = add(mul_(.86, kicks(kick_punch_touch, part)), dry);

    func stick = figure(6, wood_rim(518), mul_(.74, wood_rim(436)), wood_rim(391));
    func answer = figure(18, wood_rim(391), mul_(.72, wood_rim(436)), wood_rim(518));
    func call = mul_(right ? .40 : .61, stick);
    func reply = mul_(right ? .55 : .34, answer);
    func light = accents_("       3       2"
                          "  3   3    3   3",
                          T, snare_tight_touch);
    func ghosts = accents_("  3    4   3   2"
                           "      4 3  3  4 ",
                           T, snare_tight_touch);
    func pickup = accents_("  4 35 6", T / 2, snare_tight_touch);
    func lift = add(ghosts, delay_(28 * T, pickup));
    func first = seq_fix_(PAIR, call, add(call, light), add(ghosts, reply), add(lift, reply));

    // Bars 9–16. The same three hits change hands every two bars.
    func taps = figure(0, snare_tight_touch_(.71), snare_tight_touch_(.53), snare_tight_touch_(.68));
    func ask = add(call, delay_(6 * T, taps));
    func respond = add(reply, delay_(18 * T, taps));
    func thread = accents_("  3     2  3   3"
                           "      4    3  3 ",
                           T, snare_tight_touch);
    func split = accents_("  3    3 6 3   3"
                          "  6   4 3  3  4 ",
                          T, snare_tight_touch);
    func exchange = seq_fix_(PAIR, add(thread, respond), add(thread, ask),
                             add(split, reply), add(ask, thread, delay_(28 * T, pickup)));

    // Bars 17–22. Keep the backbeat fixed while the rim travels.
    // The last pair is scored separately in pivot().
    func rolls = accents_("4 35 6", T / 2, snare_tight_touch);
    func weave = seq_fix_(PAIR, light, add(thread, delay_(13 * T, rolls)),
                          add(ghosts, delay_(21 * T, rolls)), ZERO);
    func crossing = add(weave, threes(right));
    func detail = seq_fix_(ROUND, first, exchange, crossing, ZERO);
    return smooth_(6 * ROUND, 6 * ROUND - .022, add(base, delay_(.004, detail)));
}

// Bars 49–64. Every row lasts two beats, whether divided into eight
// sixteenths or six triplets. Beat two always starts with the same snare.
// Keep the kick accents and the triplet handoffs.
typedef struct
{
    const char *kick, *hats, *ghosts;
    int fill; // number of strokes in the last beat, including the backbeat
} HalfBar;

static const HalfBar turns[] = {
    // Let the snare introduce triplets in the rests from bar 33.
    {"9       ", "6 835 74", "   3    ", 0},
    {"  8     ", "6 735   ", " 3      ", 3},
    {"9       ", "6 835 74", "   3  4 ", 0},
    {"  8     ", "6 735   ", " 3      ", 3},
    {"9     6 ", "6 835 74", "   3    ", 0},
    {"  8     ", "6 735   ", " 3      ", 3},
    {"9     6 ", "6 835 74", " 3 2   3", 0},
    {"  6     ", "6 735   ", " 3      ", 6},

    // Turn the isolated fill into the whole second half of the bar.
    {"9     6 ", "6 835 74", "   3    ", 0},
    {"  8   ", "6385 8", " 3  4 ", 0},
    {"9     6 ", "6 835 74", " 2 3    ", 0},
    {"  6  6", "6385 8", " 3    ", 3},
    {"9   6 ", "6 85 7", "  3   ", 0},
    {"  8   ", "6285 7", " 3    ", 0},
    {"9   6 ", "6 85 7", "  3   ", 0},
    {"  6   ", "6 85  ", "      ", 3},

    // Bars 57–60. Leave space after the backbeat.
    {"9     ", "6 75  ", " 3    ", 0},
    {"  6   ", "  75 6", "      ", 0},
    {"6     ", "6  5 7", "      ", 0},
    {"9     ", "6 75  ", " 3    ", 0},
    {"6   6 ", "   5 7", "      ", 0},
    {"  8   ", "6 75  ", " 3    ", 0},
    {"9     ", "6 75  ", " 3    ", 0},
    {"  6   ", "  75  ", "      ", 4},

    // Return to straight time in the second half of each bar.
    {"9   6 ", "7 85 7", " 3    ", 0},
    {"  8   6 ", "6 835 74", " 3   4  ", 0},
    {"9   6 ", "7 85 7", "  3   ", 0},
    {"  6     ", "6 735   ", " 3      ", 4},
    {"9     6 ", "6 835 73", "   3   4", 0},
    {"  8     ", "5 735 74", " 3    4 ", 0},
    {"9       ", "6 835 74", "   3  4 ", 0},
    {"  6     ", "5 835   ", " 3      ", 0},
};

// Unfasten the wires in the exposed triplet passage.
static func palm(double force)
{
    func head = damped_sine(decay_from_env_(.008, 242, 158), _(.055));
    func edge = damped_sine_(277, .024);
    func brush = damped_noise_band_(1290, .88, .019);
    return mul_(force, add(mul_(.53, head), mul_(.17, edge), mul_(.67, brush)));
}

static func backbeat(int i, Part part)
{
    func snare = add(snare_crisp_touch_(i % 2 ? 1 : .92), delay_(.003, mul_(.45, snare_deep_touch_(.76))));
    func hit = delay_(4 * T, distortion_(.59, snare));
    if (part == TAPE || i < 12 || i > 25)
        return hit;

    // Move the accent off the backbeat a triplet at a time. The quiet
    // double just before the empty beat becomes the pickup on the way out.
    double t = 4 * T / 3;
    switch (i)
    {
    case 12:
        return mul_(.88, hit);
    case 13:
        return add(mul_(.52, hit), delay_(3 * t, palm(.65)));
    case 14:
        return add(delay_(3 * t, palm(.83)), delay_(5 * t, palm(.33)));
    case 15:
        return mul_(.65, lowpass_(3100, .71, hit));
    case 16:
        return add(delay_(3 * t, palm(.91)), delay_(4.5 * t, palm(.39)), delay_(5 * t, palm(.25)));
    case 17:
        return ZERO;
    case 18:
        return add(delay_(2 * t, palm(.62)), delay_(3 * t, mul_(.68, wood_rim(370))));
    case 19:
        return delay_(3 * t, lowpass_(2450, .72, snare_deep_touch_(.86)));
    case 20:
        return add(delay_(1.5 * t, palm(.32)), delay_(2 * t, palm(.55)));
    case 21:
        return add(delay_(3 * t, palm(.9)), delay_(5 * t, mul_(.48, wood_rim(370))));
    case 22:
        return add(mul_(.31, hit), delay_(3 * t, palm(.71)), delay_(5 * t, palm(.31)));
    case 23:
        return add(mul_(.57, hit), delay_(3 * t, palm(.58)));
    case 24:
        return mul_(.72, hit);
    default:
        return mul_(.89, hit);
    }
}

static func half_bar(int i, bool right, Part part)
{
    const HalfBar *bar = &turns[i];
    int count = strlen(bar->kick);
    double step = 8 * T / count;
    if (part == DUCK)
        return accents_(bar->kick, step, dip);
    func low = mul_(.88, accents_(bar->kick, step, kick_punch_touch));
    func back = backbeat(i, part);
    func hats = mul_(right ? .61 : .39, accents_(bar->hats, step, hihat_closed_touch));
    func taps = accents_(bar->ghosts, step, snare_tight_touch);
    func detail = ZERO;
    if (bar->fill)
    {
        double gap = 4 * T / bar->fill;
        func drum = pitch_(.88, snare_tight_touch_(.76));
        func wood = mul_(right ? .49 : .74, wood_rim(436));
        func notes = add(delay_(gap, wood), delay_((bar->fill - 1) * gap, drum));
        if (bar->fill == 6)
            notes = add(notes, delay_(2 * gap, accents_("635", gap, snare_tight_touch)));
        if (bar->fill == 4)
            notes = add(notes, delay_(2 * gap, snare_tight_touch_(.5)));
        detail = delay_(4 * T, notes);
    }
    // The hats pick the triplet pulse back up.
    if (i == 12 || i == 14 || i == 24 || i == 26)
        detail = add(detail, delay_(2 * step, mul_(right ? .29 : .54, hihat_open_touch_(.69))));
    if (i == 24 || i == 26)
        detail = add(detail, delay_(5 * step, mul_(right ? .45 : .59, wood_rim(436))));
    return smooth_(8 * T, 7.93 * T, mul_(i >= 12 && i < 28 ? 1.15 : 1.07, add(low, back, hats, taps, detail)));
}

static func turnarounds(bool right, Part part)
{
    func bars[34] = {dvd(param(EvalParamTempoTick), _(8 * T))};
    for (int i = 0; i < 32; i++)
        bars[i + 1] = half_bar(i, right, part);
    bars[33] = part == DUCK ? dip(_(.77)) : mul_(.77, kick_punch());
    if (part == DUCK)
        return seq_fix_create(34, bars);
    func stick = figure(6, wood_rim(518), mul_(.74, wood_rim(436)), wood_rim(391));
    return add(seq_fix_create(34, bars), delay_(14 * 16 * T, mul_(right ? .40 : .61, stick)));
}

// A single continuous sub. The register shifts slowly, independent of
// the accents. Only its overtones are gated by the break.
static func arc(double a, double b, double c, double d)
{
    return rounded_env_(a, b, c, d);
}

static func pressure(func duck)
{
    func fall = arc(32.4, 35.3, 42.9, 45.94);
    func shift = arc(55.61, 56.97, 72.4, 81.35);
    func hz = add_(46.25, add(mul_(-9.54, fall), mul_(-5.1, shift)));
    func subline = mul_(.50, distortion_(.49, sine(hz)));
    func drift = add_(.99, mul_(.008, sine_(.137)));
    func fold = add(saw(mul(hz, drift)), saw(mul_(1.013, hz)), mul_(.31, triangle(mul_(3.013, hz))));
    func push = arc(9.5, 29.9, 33.16, 36.4);
    func rise = arc(36.7, 44.83, 45.08, 45.79);
    func burn = arc(47.04, 61.7, 63.76, 79.3);
    func sweep = add_(167, add(mul_(427, push), mul_(1450, rise), mul_(960, burn), mul_(590, arc(79.33, 83.1, 84.6, 91.27))));
    func motion = kr_range_(.58, 1.15, sine_(.63));
    func low = lowpass(mul(sweep, motion), _(1.14), distortion_(1.9, fold));
    func dirt = highpass_(90, .72, low);
    func rough = mul(add_(.21, mul_(.13, rise)), dirt);
    func breathe = sub(ONE, mul_(.82, duck));
    // Let the opening vacuum and the last kick ring by themselves.
    func weight = add_(.96, add(mul_(-.72, arc(31.11, 33.77, 34.48, 36.4)),
                                mul_(-.95, arc(44.5, 45.25, 45.71, 45.77)),
                                mul_(-.91, arc(56.41, 56.8, 57.13, 57.23)),
                                mul_(-.44, arc(77.35, 81.71, 83.12, 86.32))));
    return rounded_(0, .08, 91.51, 92.54, mul(weight, breathe, add(subline, rough)));
}

// Stretch the noise off the snare in two unequal feedback paths.
// The returns grow wider as the kit recedes, then close down again.
static func reflections(bool right, func kit)
{
    func send = add_(.09, add(mul_(.47, arc(16, 32.9, 34.2, 41.35)),
                              mul_(.21, arc(42.2, 45.0, 45.66, 48.1)),
                              mul_(.36, mul(arc(68.03, 79.7, 82.6, 90.42), sub(ONE, mul_(.68, arc(76.1, 78.96, 82.1, 86.4)))))));
    func edge = mul(send, highpass_(580, .74, kit));
    func tail = reverb_(right ? .053 : .043, .81, reverb_(right ? .071 : .079, .74, edge));
    func bloom = delay_(right ? .067 : .052, lowpass_(3200, .73, tail));
    return reverb_(3 * T, .33, bloom);
}

static func channel(bool right)
{
    func kit = seq_abs(_(0), breakbeat(right, LIVE_KIT), _(6 * ROUND), turnarounds(right, LIVE_KIT));
    func duck = seq_abs(_(0), kicks(dip, DUCK), _(6 * ROUND), turnarounds(false, DUCK));
    func depth = sub(ONE, mul_(.27, arc(29.74, 34.72, 36.26, 42.54)));
    func mix = add(mul(depth, kit), pressure(duck), reflections(right, kit));
    return smooth_(8 * ROUND + 1.5, 8 * ROUND + .36, mul_(.81, tanh_fast(mul_(1.15, mix))));
}

// Recoil. Print the first 64 bars dry as well as mixed, then play the dry
// performance back through the bass. All edit points refer to sixteenths.
enum
{
    BAR_FRAMES = SAMPLE_RATE * 60 * 4 / 168,
    CUE = 64 * BAR_FRAMES,
    EXTRA = 27 * BAR_FRAMES
};
static float dry[CUE][2], cuts[EXTRA][2], chamber[EXTRA][2];
static sample_t master[2 * (CUE + EXTRA)];

static double glide_at(double x, double from, double to)
{
    double u = math_clamp((x - from) / (to - from), 0, 1);
    return u * u * (3 - 2 * u);
}

static double swell(double x, double a, double b, double c, double d)
{
    return glide_at(x, a, b) * glide_at(x, d, c);
}

static void splice(double at, double source, double length, double speed, double gain)
{
    const double unit = BAR_FRAMES / 16.;
    int start = lround(at * unit), end = lround((at + length) * unit);
    for (int i = start; i < end; i++)
    {
        double pos = source * unit + (i - start) * speed;
        int j = (int)pos;
        if (pos < 0 || j + 1 >= CUE || i >= EXTRA)
            break;
        double w = gain * glide_at(i, start, start + 14) * glide_at(i, end, end - 120);
        for (int c = 0; c < 2; c++)
            cuts[i][c] += w * (dry[j][c] + (pos - j) * (dry[j + 1][c] - dry[j][c]));
    }
}

static void recut(void)
{
    // Let the last kick of the first break ring. Pull the skin of the
    // first snare backwards into the slower clock.
    splice(3, 6, 3, -2. / 3, .64);
    splice(6, 4, 3, 2. / 3, .96);
    splice(9, 6, 1.5, 2. / 3, .73);
    splice(12, 12, 2.5, 2. / 3, .47);
    splice(14, 30, 2, 1, 1);
    splice(16, 0, 48, 2. / 3, 1.0);
    splice(64, 544, 48, 2. / 3, 1.0);
    // Openings in the slow beat let the original hats through.
    for (int i = 34; i < 112; i += 4)
        if (i % 6 != 4)
            splice(i, i % 8 == 2 ? 18 : 30, 1.5, 1, .28 + .011 * (i - 34));
    splice(58, 7, 2, -.5, .56);
    splice(60, 4, 1.75, 1, .55);

    // The kit is almost gone here. The filter plays the next break
    // first. Keep the previous snare spacing across the change of speed.
    splice(112, 512, 32, 1, 1);
    splice(114, 6, 1, .7, .83);
    splice(118, 4, 2, 2. / 3, .81);
    splice(130, 4, 1.7, 2. / 3, .71);
    splice(142, 4, 1.85, 2. / 3, .8);
    splice(144, 544, 27, 1, 1);
    splice(171, 5, 1, -1, .64);
    splice(172, 524, 2, 1, 1);
    splice(174, 6, 1, .87, .9);
    splice(175, 6, 1, 1.25, .53);
    splice(176, 576, 16, 1, 1);
    splice(192, 640, 29, 1, .97);
    // Squeeze the space between the snare and its reflection.
    splice(221, 30, 2, 1, 1);
    splice(223, 10, 2, 1, .91);
    splice(226, 6, 2, -1, .62);
    splice(228, 4, 2, 1, 1);
    splice(231, 4, 1.65, .83, .79);
    splice(234, 10, 2, 1, 1);
    splice(236, 4, 1, 1, 1);
    splice(237.5, 4, .92, .92, .74);
    splice(239, 4, .8, .82, .64);
    splice(240, 0, 2, 1, 1);
    splice(243, 6, 1, 1, .95);
    splice(246, 4, 1.5, .7, 1);
    splice(249, 0, 1.8, 1, .9);
    splice(252, 4, 2, 1, 1);
    splice(255, 6, 1, 1, 1);

    // Six triplet strokes now fit in six straight slots. Bring back the
    // downbeat mid-phrase, with the triplet snare still crossing it.
    for (int n = 0; n < 7; n++)
    {
        splice(259 + 6 * n, 4, 1.8, .93 + n * .012, .58 - .043 * n);
        if (n > 1)
            splice(257 + 6 * n, 30, 1, 1, .68);
    }
    splice(256, 864, 42, 4. / 3, .9);
    splice(298, 10, 2, 1, 1);
    splice(300, 28, 4, 1, 1);
    splice(304, 576, 32, 1, 1);
    splice(307, 6, 1, 1.25, .82);
    splice(313, 6, 1, 1.25, .67);
    splice(319, 6, 1, 1.25, .74);
    splice(325, 6, 1, 1.25, .78);
    splice(331, 6, 1, 1.25, .72);
    splice(336, 704, 30, 1, .98);
    splice(366, 6, 2, -1, .77);
    splice(368, 0, 28, 1, 1);
    splice(382, 6, 1, 1.25, .37);
    splice(385, 6, 1, 1.25, .69);
    splice(388, 6, 1, 1.25, .34);
    splice(393, 6, 1, 1.25, .83);
    splice(396, 4, 3, 2. / 3, 1);
    splice(399, 6, 1.5, 2. / 3, .94);
    splice(402, 10, 2, 1, .86);
    splice(404, 4, 2, 1, 1);
    splice(407, 6, 1, 1, .92);
    splice(410, 0, 3, .8, 1);
}

static double follower(double last, double signal, double release)
{
    return last + (fabs(signal) - last) * (fabs(signal) > last ? .023 : release);
}

// Dive. Catch the snare at bar 42 and let its tail outlive the beat.
// Positions count sixteenths from the downbeat after the stop at 0:57.
static void sink_break(void)
{
    splice(16, 0, 4, 1, 1);
    splice(20, 4, 3, .64, 1.04);
    splice(23, 6, 2, .74, .72);
    splice(26, 10, 2, 1, .94);
    splice(28, 12, 4, .5, .76);
    splice(32, 0, 3, .92, 1);
    splice(35, 10, 2.5, .88, .84);
    splice(38, 6, 1.4, .79, .58);
    splice(40, 4, 5, .41, 1.04);
    splice(46, 6, 2, -.66, .43);
    splice(48, 0, 2, 1, 1);
    splice(51, 10, 1.8, .98, .82);
    splice(56, 4, 2, .94, .8);
    splice(59, 6, 1, 1, .66);
    splice(60, 6, 2, -1, .44);
    // Straight at first, then the half-bar of triplets from later in the piece.
    splice(64, 512, 14, 1, 1);
    splice(75, 5, 1, -1, .48);
    splice(78, 6, 1, 1.05, .72);
    splice(79, 30, 1, 1, .87);
    splice(80, 544, 8, 1, 1);
    splice(88, 872, 8, 1, .95);
    splice(96, 0, 6, 1, 1);
    splice(100 + 4. / 3, 6, 1, 1, .52);
    splice(100 + 8. / 3, 30, 1, 1, 1);
    splice(103, 23, 2, 1, .88);
    splice(104, 6, 1, 1, .67);
    splice(106, 10, 2, 1, 1);
}

// Overlap tiny windows from one snare. Let the read position drift away
// from the transient and back. The two ears follow different paths.
static void hold_snare(void)
{
    const int radius = 1654;
    for (int c = 0; c < 2; c++)
    {
        for (int mid = BAR_FRAMES; mid < 108 * BAR_FRAMES / 16; mid += 599)
        {
            double x = mid * 16. / BAR_FRAMES;
            double reach = swell(x, 17, 44, 49, 64);
            double rate = .76 - .49 * reach + .064 * sin(mid * .0037 + c);
            double start = 4. * BAR_FRAMES / 16 + 100 + 1750 * reach + 490 * (1 + sin(mid * .041 + c * 7.9));
            for (int j = -radius; j < radius; j++)
            {
                double read = start + (j + radius) * rate;
                int k = (int)read;
                double v = dry[k][c] + (read - k) * (dry[k + 1][c] - dry[k][c]);
                chamber[mid + j][c] += .34 * (1 + cos(M_PI * j / radius)) * v;
            }
        }
    }
}

static void dive(void)
{
    sink_break();
    hold_snare();
    double band[2] = {0}, lowpass_body[2] = {0};
    double phase = 0, foot = 0, body = 0;
    double edge[2] = {0}, soft[2] = {0}, bass_dc[2] = {0}, mist[2] = {0};
    for (int i = 0; i < 112 * BAR_FRAMES / 16; i++)
    {
        double x = i * 16. / BAR_FRAMES;
        double down = swell(x, 10, 39, 43, 62);
        double lift = swell(x, 40, 51, 59, 64);
        double accent = swell(x, 47.9, 48.1, 49, 50.5) + swell(x, 50.9, 51.1, 51.6, 52.5) + swell(x, 55.9, 56.1, 57, 58.5);
        double pull = swell(x, 15, 15.97, 104.25, 107.95);
        // Triplets come into focus in the noise, disappear on impact,
        // then cut into the bass and finally come out on the snare.
        double t = fmod(.75 * x, 1.);
        double pulse = swell(t, 0, .036, .13, .89);
        double teeth = swell(x, 43, 55, 61.5, 64) + swell(x, 73, 85, 89, 96);
        double bloom = swell(x, 17, 24, 29, 42) * .87 + swell(x, 34, 45, 47, 64) * 1.51 + swell(x, 55, 61.7, 62, 62.7) * 1.6;
        double fog = bloom * (1 - teeth * (1 - pulse)) + .68 * teeth * pulse;
        double split = swell(x, 61.7, 61.95, 63.86, 64);
        double wake = swell(x, 64, 64.12, 77, 101);
        double drag = swell(x, 29, 35, 38, 41);
        double attack = swell(x, 64, 64.1, 66, 66.68) + swell(x, 66.97, 67.05, 68, 68.36) + swell(x, 71.95, 72.1, 75, 76) + swell(x, 79.87, 80.1, 81, 82.55) + swell(x, 83, 83.1, 84, 84.3);
        double power = (1 - .96 * swell(x, 38, 46, 60, 63.94)) + .66 * accent;
        phase += 2 * M_PI * (41.15 - 8.46 * down + 5.1 * lift + 5.1 * swell(x, 63, 64, 69, 82)) / SAMPLE_RATE;
        double hit = .5 * (cuts[i][0] + cuts[i][1]);
        body += .012 * (hit - body);
        foot = follower(foot, body, .0012);
        double duck = 1 - .82 * math_clamp(2.7 * foot, 0, 1);
        double subwave = .5 * tanh(1.44 * sin(phase));
        double drive = .43 + .49 * down + .74 * attack + .49 * teeth * pulse + .36 * drag;
        double throat = sin(phase * 2.004 + drive * sin(phase * 3)) + sin(phase * 1.993 + 1.7 * sin(phase * .011));
        double grain = tanh(2.4 * (sin(phase) + drive * throat));
        for (int c = 0; c < 2; c++)
        {
            double scrape = sin(4 * phase + (c ? 1 : -1) * 1.9 * sin(.014 * phase) + 3.5 * grain);
            double opening = 240 + 830 * drag + 1460 * swell(x, 9, 18, 19, 37) + 960 * accent + 1940 * attack + 1390 * teeth * pulse + 1060 * glide_at(x, 90, 104);
            double a = 1 - exp(-2 * M_PI * opening / SAMPLE_RATE);
            edge[c] += a * (grain + .33 * scrape - edge[c]);
            soft[c] += a * (edge[c] - soft[c]);
            bass_dc[c] += .015 * (soft[c] - bass_dc[c]);
            double grit = (.24 + .25 * attack + .17 * down + .056 * wake) * (soft[c] - bass_dc[c]);
            double low = power * duck * (subwave + grit) * (1 - .46 * teeth * (1 - pulse) - .35 * swell(x, 76, 76.3, 78, 78.4));
            mist[c] += (.11 + .56 * lift) * (chamber[i][c] - mist[c]);
            // Open a narrow band in the held snare with each bass accent.
            // The filter closes into the body of the drum as the line falls.
            double mouth = 330 + 840 * attack + 600 * drag + 170 * sin(phase * .012 + .67 * c);
            double f = 2 * sin(M_PI * mouth / SAMPLE_RATE);
            lowpass_body[c] += f * band[c];
            double air = mist[c] + .11 * grit + .045 * scrape;
            band[c] += f * (air - lowpass_body[c] - .15 * band[c]);
            double catch_hit = drag * .31 + wake * (.075 + .35 * attack) + accent * .18;
            double haze = mist[c] * (fog * .8 + .16 * wake) + catch_hit * tanh(3 * band[c]);
            int j = 2 * (40 * BAR_FRAMES + i) + c;
            double old = master[j] / 32768.;
            double cut = .81 * tanh(1.16 * (cuts[i][c] + low + haze));
            double join = .081 * swell(x, 7.4, 14, 15, 15.96) * scrape;
            master[j] = sampler_quantize((1 - split) * ((1 - pull) * old + pull * cut + join));
        }
    }
    memset(cuts, 0, sizeof(cuts));
    memset(chamber, 0, sizeof(chamber));
}

static void recoil(void)
{
    recut();
    double body = 0, wire = 0, skin = 0, foot = 0, snap = 0, air = 0, phase = 0;
    double band[2] = {0}, low[2] = {0};
    double cone[2] = {0}, pole[2] = {0}, dc[2] = {0}, dust[2] = {0};
    for (int i = 0; i < EXTRA; i++)
    {
        double x = i * 16. / BAR_FRAMES;
        double d = .5 * (cuts[i][0] + cuts[i][1]);
        body += .012 * (d - body);
        skin += .055 * (d - skin);
        wire += .33 * (d - wire);
        foot = follower(foot, body, .0012);
        snap = follower(snap, skin - body, .00076);
        air = follower(air, d - wire, .0017);
        double duck = math_clamp(2.6 * foot, 0, 1);
        double crack = math_clamp(5.8 * snap - 1.65 * foot, 0, 1);
        double hiss = math_clamp(13 * air, 0, 1);
        double hollow = swell(x, 55, 95, 122, 148);
        double bite = swell(x, 27, 116, 139, 182) + swell(x, 216, 260, 308, 396);
        double hz = 46.25 - 9.54 * swell(x, 13, 68, 96, 146) - 5.1 * swell(x, 203, 252, 291, 344) - 16 * glide_at(x, 395, 414);
        phase += 2 * M_PI * hz / SAMPLE_RATE;
        double subwave = .49 * tanh(1.5 * sin(phase)) * (1 - .87 * duck);
        double accent = .77 * crack + .43 * hiss;
        double throat = sin(2 * phase + .7 * sin(.013 * phase)) + .52 * sin(3 * phase);
        double driven = tanh(2.7 * (sin(phase) + (.49 + .81 * accent) * throat));
        double weight = swell(x, 10, 16, 409.9, 412.5) * (1 - .94 * swell(x, 237, 240, 254, 256));
        double send = .09 + .43 * hollow + .39 * swell(x, 203, 232, 239, 257) + .44 * glide_at(x, 366, 404);
        for (int c = 0; c < 2; c++)
        {
            double tint = sin(5 * phase + (c ? 1 : -1) * 1.8 * sin(.017 * phase) + 3.2 * driven);
            double excite = driven + .38 * tint;
            double freq = 148 + 117 * bite + (670 + 1770 * bite) * accent;
            double g = 1 - exp(-2 * M_PI * freq / SAMPLE_RATE);
            cone[c] += g * (excite - cone[c]);
            pole[c] += g * (cone[c] - pole[c]);
            dc[c] += .016 * (pole[c] - dc[c]);
            // As the kit vanishes, run its noise through the same moving
            // resonance as the bass. Let the two sides open at different rates.
            double mouth = 390 + 1000 * accent + 240 * sin(phase * .009 + c * .88);
            double f = 2 * sin(M_PI * mouth / SAMPLE_RATE);
            low[c] += f * band[c];
            double breath = cuts[i][c] - wire + .14 * (pole[c] - dc[c]);
            band[c] += f * (breath - low[c] - .19 * band[c]);
            double rasp = (.18 + .075 * bite + .20 * accent) * (pole[c] - dc[c]) + (.13 * bite + .52 * hollow) * tanh(2.4 * band[c]);
            double bass = weight * (subwave + rasp * (1 - .55 * duck));
            double hit = cuts[i][c];
            dust[c] += .071 * (hit - dust[c]);
            int a = i - (c ? 3263 : 2347), b = i - 11813;
            double tail = (a >= 0 ? .62 * chamber[a][c] : 0) + (b >= 0 ? .29 * chamber[b][1 - c] : 0);
            chamber[i][c] = send * (hit - dust[c]) + .047 * rasp * weight + tail;
            double mix = (1 - hollow) * hit + bass + tail;
            int k = 2 * (CUE + i) + c;
            double result = master[k] / 32768. + .81 * tanh(1.15 * mix);
            master[k] = sampler_quantize(result * glide_at(x, 431, 418));
        }
    }
}

// Render the mix and the dry stems on the same clock. Both arrangements
// reuse earlier hits, so finish the score before opening the audio device.
static PcmBuffer render_dive(void)
{
    func parts[4] = {channel(false), channel(true)};
    for (int c = 0; c < 2; c++)
        parts[2 + c] = seq_abs(_(0), breakbeat(c, TAPE), _(6 * ROUND), turnarounds(c, TAPE));
    Sampler *s = sampler_create(SAMPLE_RATE, 4, parts);
    if (!s)
    {
        cleanup_all();
        return (PcmBuffer){0};
    }
    for (int i = 0; i < CUE + SAMPLE_RATE * 3 / 2; i++)
    {
        sampler_eval_next(&s->eval);
        for (int c = 0; c < 2; c++)
        {
            master[2 * i + c] = sampler_quantize(gen_eval(s->channels[c], &s->eval));
            if (i < CUE)
                dry[i][c] = gen_eval(s->channels[c + 2], &s->eval);
        }
    }
    sampler_free(s);
    cleanup_all();
    dive();
    recoil();
    return (PcmBuffer){master, CUE + EXTRA, 2, SAMPLE_RATE};
}

static int perform(int argc, char **argv, const char *filename, PcmBuffer (*score)(void))
{
    if (argc > 2 || (argc == 2 && strcmp(argv[1], "--wav")))
    {
        fprintf(stderr, "usage: %s [--wav]\n", argv[0]);
        return 1;
    }
    fprintf(stderr, "Rendering Undertow before %s...\n", argc == 2 ? "writing the WAV" : "playback");
    PcmBuffer song = score();
    if (!song.samples)
        return 1;
    if (argc == 2)
        return writer_write_filename(&song, filename);

    func tick = _(1.0 / song.sample_rate);
    func left = wav_create(song, false, 0, tick);
    func right = wav_create(song, false, 1, tick);
    return play_time_stereo((double)song.sample_count / song.sample_rate, left, right);
}

#endif // UNDERTOW_H
