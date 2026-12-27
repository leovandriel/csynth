//usr/bin/gcc "$0" -o bin/undertow_rift -Wall -Wextra -O3 -lm -lportaudio $(command -v sdl2-config >/dev/null && echo -DCSYNTH_CLI_VIZ -lSDL2) && ./bin/undertow_rift "$@"; exit $?
#include "../../src/run/cli.h"
#include "./undertow.h"

// Rift. Use the preceding performance as two reels: the finished stereo
// print and the unprocessed kit. x counts sixteenths at 168 throughout.
enum
{
    SPAN = 1512,
    LENGTH = SPAN * BAR_FRAMES / 16
};
static sample_t rift[2 * LENGTH];

static double reel(double pos, int c)
{
    long frame = lround(pos * (BAR_FRAMES / 16.));
    if (frame < 0 || frame >= CUE + EXTRA)
    {
        return 0;
    }
    return master[2 * frame + c] / 32768.;
}

static double edit(double x, int c, double at, double from, double until)
{
    if (x < at || x >= until)
    {
        return 0;
    }
    return swell(x, at, at + .004, until - .041, until) * reel(x - at + from, c);
}

// Leave the transient at its natural speed even while the pulse changes.
// At y=0 five old subdivisions last as long as three new ones. The area
// under this tempo curve puts the 160th step exactly on the return.
static double clock_curve(double x)
{
    double z = x - 544;
    if (z < 0)
    {
        return z * .6;
    }
    if (z > 200)
    {
        return 160 + z - 200;
    }
    return .8 * z - (40 / M_PI) * sin(M_PI * z / 200);
}

static double time_of(double y)
{
    double a = 543, b = 745;
    for (int n = 0; n < 32; n++)
    {
        double m = (a + b) * .5;
        if (clock_curve(m) < y)
        {
            a = m;
        }
        else
        {
            b = m;
        }
    }
    return .5 * (a + b);
}

static void moving_hit(double when, double src, double span, double speed, double gain)
{
    splice(time_of(when) - 544, src, span, speed, gain);
}

static void score_middle(void)
{
    // One long silence after the impact. The opening 3+5 is now the
    // spacing of three low drums, then the space between their replies.
    moving_hit(0, 0, 4, .69, 1.12);
    moving_hit(3, 10, 2, .74, .75);
    moving_hit(8, 4, 5, .38, .82);
    moving_hit(17, 6, 2, .7, .46);
    moving_hit(20, 6, 1.5, .85, .64);
    moving_hit(25, 6, 1.4, 1, .84);
    moving_hit(27, 6, 3, -.59, .59);
    moving_hit(29, 4, 2.7, .67, .72);
    moving_hit(32, 0, 3, .88, 1);
    moving_hit(35, 10, 2, .91, .78);
    moving_hit(40, 4, 3, .56, 1);
    moving_hit(43, 6, 1.4, .7, .65);
    moving_hit(46, 23, 1.7, 1, .88);
    moving_hit(48, 0, 2.4, .95, 1);
    moving_hit(51, 30, 1, .92, 1);
    moving_hit(54, 10, 2, 1, .93);
    moving_hit(56, 12, 2.5, .72, 1);
    moving_hit(59, 6, 1, .86, .9);
    moving_hit(60.5, 6, 1, 1, .7);
    moving_hit(63, 6, 1, 1.25, .48);
    // The midpoint of the space between each pair of snares gradually
    // takes on the weight of a backbeat.
    for (int i = 34; i < 151; i += 2)
    {
        if (i % 4 == 2 || (i > 81 && i % 8 == 0))
        {
            moving_hit(i, i % 8 == 2 ? 30 : 18, .99, 1, .26 + .64 * glide_at(i, 42, 120));
        }
    }
    static const int feet[] = {64, 70, 74, 80, 83, 90, 95, 99, 106, 112, 118, 121, 128, 134, 138, 143, 146};
    for (size_t j = 0; j < sizeof feet / sizeof *feet; j++)
    {
        moving_hit(feet[j], j % 2 ? 10 : 0, 1.95, 1, j % 3 == 1 ? .8 : 1);
    }
    for (int i = 68; i <= 148; i += 8)
    {
        double v = glide_at(i, 66, 114);
        moving_hit(i, i % 16 == 4 ? 4 : 12, 2, .71 + .29 * v, i % 16 == 4 ? .22 + .78 * v : 1);
    }
    moving_hit(77, 6, 1, .94, .85);
    moving_hit(78.5, 6, 1, 1, .62);
    moving_hit(87, 6, 1, 1, .92);
    moving_hit(93, 6, 1, .94, .81);
    moving_hit(101.5, 6, 1, 1.16, .93);
    moving_hit(109, 4, .8, 1, .42);
    moving_hit(110.5, 6, .96, .93, .78);
    moving_hit(115, 4, .87, 1, .39);
    moving_hit(123, 6, .94, 1.15, .92);
    moving_hit(126, 4, .8, 1.16, .46);
    moving_hit(127, 6, .83, 1.15, .8);
    moving_hit(131, 6, .94, 1.15, .8);
    moving_hit(137, 4, .85, 1, .46);
    moving_hit(141.5, 6, .81, 1, .8);
    moving_hit(145, 4, .95, 1.13, .47);
    moving_hit(149.5, 6, .7, 1, .8);
    moving_hit(151, 4, .72, 1.13, .77);
    moving_hit(152.5, 4, .72, 1.16, .53);
    moving_hit(154, 4, 1, .85, .9);
    moving_hit(156, 4, 2.25, .72, 1);
}

// Three more drum scores share the scratch reel, outside the moving break.
static void score_edges(void)
{
    splice(200, 4, 3, .58, .84);
    splice(203, 6, 2, .68, .55);
    splice(208, 10, 3, .78, 1);
    splice(214, 6, 2, .75, .78);
    splice(217, 6, 2, .86, .6);
    splice(222, 6, 1.1, 1, .96);
    splice(224, 6, 4, -.5, .78);
    splice(229, 30, 1.5, 1, .83);
    splice(231, 6, 1, 1, .88);
    // A break in negative: the bass is audible in the cutouts, the
    // drums are audible whenever the bass closes.
    splice(232, 0, 2, 1, 1);
    splice(235, 6, 1, 1, .73);
    splice(240, 4, 3, .65, .89);
    splice(246, 10, 2, 1, .83);
    splice(250, 6, 2, -1, .61);
    splice(252, 4, 1.9, 1, .92);
    splice(255, 6, 1, 1, .91);
    splice(258, 23, 1.8, 1, 1);
    splice(260, 12, 1.9, 1, 1);
    splice(264, 0, 3, 1, 1);
    splice(267, 10, 1.9, 1, .83);
    splice(272, 4, 2.5, .81, 1);
    splice(276, 12, 1, 1, .68);
    splice(277.5, 6, 1, 1, .8);
    splice(280, 0, 2, 1, .96);
    splice(284, 4, 1.8, 1, 1);
    splice(287, 23, 1.9, 1, 1);
    splice(291, 6, .9, 1, .77);
    // The dry strokes wander out to the sides. Only the sub still
    // completes the pattern. Reassemble at the speed of the last echoes.
    splice(292, 12, 2.6, .75, .81);
    splice(296, 0, 3, 1, 1);
    splice(299, 6, 1, .9, .92);
    splice(304, 6, 1, .77, .82);
    splice(307, 10, 2, 1, .91);
    splice(312, 0, 3, .88, .94);
    splice(315, 6, 1, .92, .79);
    splice(320, 4, 4, .51, .72);
    splice(325, 6, 1, .86, .83);
    splice(328, 0, 2, 1, .89);
    splice(331, 10, 2, 1, .72);
    splice(336, 4, 2, .78, 1);
    splice(339, 6, 1, 1, .77);
    splice(342, 10, 2, 1, .89);
    splice(345, 6, 1, .81, .87);
    splice(348, 4, 1.8, 1, 1);
    splice(351, 6, 1, 1, .9);
    splice(354, 4, 1.5, 1, .72);
    splice(355.5, 6, 1, .94, .63);
    splice(357, 4, 1.25, 1, .62);
    splice(358.5, 6, 1, 1, .94);
    // Ending: the whole first break shrinks to the original three contacts.
    splice(360, 0, 16, 1, 1);
    splice(376, 16, 12, 1, 1);
    splice(388, 4, 3, .64, 1);
    splice(391, 6, 1, 1, .92);
    splice(394, 10, 2, 1, .93);
    splice(396, 4, 2, 1, .94);
    splice(399, 6, 1, 1, .91);
    splice(402, 0, 2, 1, .93);
    splice(405, 6, 1, .97, .8);
    splice(410, 4, 3, .6, .97);
    splice(413, 6, 1, .87, .78);
    splice(418, 0, 3, .77, 1);
}

typedef struct
{
    double ping[14000], blur, r[8], q[8], haze, dc, cone, tape[28000];
} Space;

static Space space_pair[2];

// A cloud made from the first 90 milliseconds of the snare, driving
// eight damped resonators. Release the upper partials from the sub, then
// pull them back into tune as the room narrows.
static double glass(Space *s, int c, int i, double tension, double open, double hz)
{
    double air = 0;
    int stride = 827;
    for (int n = i / stride; n >= 0 && n > i / stride - 4; n--)
    {
        int k = i - n * stride;
        double p = 4. * BAR_FRAMES / 16 + 100 + 460 * (1 + sin(n * 18.371 + c * 1.75)) +
                   k * (.3 + .26 * open + .12 * sin(n * 237.82 + c));
        int j = (int)p;
        air += (dry[j][c] + (p - j) * (dry[j + 1][c] - dry[j][c])) * (1 - cos(2 * M_PI * k / (4 * stride)));
    }
    air *= .19;
    s->haze += .036 * (air - s->haze);
    double edge = air - s->haze;
    const double ratio[] = {3, 4.003, 5.99, 8.01, 8.94, 11.98, 15.98, 21.01};
    const double bend[] = {0, .22, -.39, .51, -.32, 1.07, -1.1, .78};
    double chord = 0;
    for (int k = 0; k < 8; k++)
    {
        double f =
            2 * M_PI * hz / SAMPLE_RATE * (ratio[k] + tension * bend[k]) * (1 + (c ? 1 : -1) * (.001 + k * .00029));
        double decay = .99987 - k * .000025;
        s->r[k] += f * s->q[k];
        s->q[k] = decay * (s->q[k] - f * s->r[k]) + .008 * edge;
        chord += s->r[k] * (1 - .06 * k);
    }
    return tanh(1.45 * chord) + .73 * open * edge;
}
// The pitches are continuous across edits. Rhythm moves between the
// pitched body, the suspended snare, and its unprocessed transient.
static void arrange(void)
{
    memset(cuts, 0, sizeof(cuts));
    score_middle();
    score_edges();
    double phase = 0, foot = 0, body = 0;
    const double unit = BAR_FRAMES / 16.;
    Progress progress = progress_begin("Arranging Rift", LENGTH);
    for (int i = 0; i < LENGTH; i++)
    {
        progress_update(&progress, i);
        double x = i / unit;
        double y = clock_curve(x);
        double z = x - 1048;
        double end = x - 1368;
        double mid = swell(x, 543.9, 544, 743.55, 744);
        double gap = swell(z, -.04, 0, 124, 127.9);
        double intro = glide_at(x, 32, 31.6);
        double coda = glide_at(end, -.04, 0);
        int p = 0;
        if (x < 32)
        {
            p = (int)(i + 200 * unit);
        }
        else if (x >= 544 && x < 744)
        {
            p = (int)(i - 544 * unit);
        }
        else if (z >= 0 && z < 128)
        {
            p = (int)(i - 816 * unit);
        }
        else if (end >= 0 && end < 72)
        {
            p = (int)(i - 1008 * unit);
        }
        double raw = p ? .5 * (cuts[p][0] + cuts[p][1]) : 0;
        body += .012 * (raw - body);
        foot = follower(foot, body, .0011);
        double duck = math_clamp(foot * 2.8, 0, 1);
        double descent = swell(x, 0, 13, 21, 34) + swell(x, 496, 545, 577, 631) + swell(x, 989, 1038, 1074, 1143) +
                         glide_at(end, 14, 74);
        double strain = swell(x, 0, 6, 13, 33) + swell(x, 118, 187, 211, 255) + swell(x, 479, 530, 565, 734) +
                        swell(x, 884, 945, 1013, 1094) + swell(x, 1230, 1346, 1384, 1430);
        double open = glide_at(x, 3, 23) * glide_at(x, 35, 29) + swell(x, 144, 206, 234, 258) +
                      swell(x, 547, 642, 691, 748) + swell(z, 0, 66, 90, 130) + swell(end, 0, 32, 46, 88);
        double hz = 46.25 - 11.6 * descent - 5.1 * swell(x, 296, 424, 488, 537) - 5.1 * swell(x, 737, 771, 860, 964);
        phase += 2 * M_PI * hz / SAMPLE_RATE;
        double veil = swell(x, 0, .45, 5, 14) * .87 + swell(x, 7, 24, 26, 31.4) * 1.1 + swell(x, 42, 59, 61, 64) * .29 +
                      swell(x, 70, 84, 85, 94) * .38 + swell(x, 109, 165, 181, 209) * .34 +
                      swell(x, 187, 241, 245, 277) * .81 + swell(x, 288, 330, 336, 387) * .35 +
                      swell(x, 424, 466, 470, 483) * .47 + swell(x, 493, 540, 562, 651) * .9 +
                      swell(x, 578, 628, 664, 743) * .94 + swell(x, 758, 781, 783, 796) * .43 +
                      swell(x, 801, 849, 854, 875) * .52 + swell(x, 886, 929, 939, 997) * .8 +
                      swell(x, 1008, 1047, 1058, 1115) * .79 + swell(x, 1106, 1133, 1139, 1178) * .79 +
                      swell(x, 1238, 1337, 1343, 1367) * .63 + swell(end, 2, 50, 65, 137) * 1.03;
        double gate = swell(y, 0, .05, 11, 17) + swell(y, 20, 32, 150, 157.5);
        double surge = swell(y, 25, 42, 48, 58) + swell(y, 61, 85, 88, 105) + swell(y, 109, 140, 145, 158);
        double throb = swell(fmod(fmax(0, y), 8), 0, .35, 2.9, 7.94);
        double chop = swell(z, 1, 8, 57, 85);
        double hollow = swell(z, 48, 78, 87, 112);
        double period = fmod(fmax(z, 0), 8);
        double cuts_open = swell(period, .05, .2, 1.9, 2.9) + swell(period, 3, 3.1, 5, 7.97);
        double lungs = 1 - chop * (1 - cuts_open);
        double depth = (intro * swell(x, 0, .1, 9, 20) + intro * swell(x, 22, 24, 27, 31) * .8 + mid * gate +
                        gap * swell(z, 0, .1, 114, 126) * lungs * (1 - .83 * hollow) +
                        coda * (swell(end, 0, .1, 43, 53) + .85 * swell(end, 58, 59, 65, 91)));
        double edge = surge * (.3 + .7 * throb) + chop * lungs + swell(end, 5, 26, 32, 49);
        double subwave = .48 * tanh(1.43 * sin(phase));
        double rasp = tanh(2.9 * (sin(phase) + (.31 + edge * .8) * sin(phase * 2.009 + .67 * sin(phase * .012)) +
                                  .38 * sin(phase * 2.986)));
        double lock = swell(y, 25, 54, 128, 158);
        double wet = veil * (1 - .66 * lock * (1 - throb)) * (1 - .51 * duck);
        double inhale = swell(x, 20, 28, 28.5, 31) + swell(x, 218, 246, 250, 256) + swell(y, 143, 153, 154, 159) +
                        swell(z, 103, 122, 123, 127) + swell(end, 24, 38, 45, 60);
        double holes = .75 * swell(x, 81.8, 82, 83.91, 84) + .96 * swell(x, 123.9, 124, 125.92, 126) +
                       .77 * swell(x, 192, 201, 202, 206) + .98 * swell(x, 451.8, 452, 453.9, 454) +
                       .93 * swell(x, 811.9, 812, 815.8, 816) + .74 * swell(x, 916, 924, 927, 936) +
                       .99 * swell(x, 1319.8, 1320, 1321.95, 1322);
        for (int c = 0; c < 2; c++)
        {
            Space *s = &space_pair[c];
            double print = edit(x, c, 32, 0, 96) + edit(x, c, 96, 128, 160) + edit(x, c, 160, 256, 256) +
                           edit(x, c, 256, 1040, 416) + edit(x, c, 416, 576, 544) + edit(x, c, 744, 704, 1048) +
                           edit(x, c, 1176, 1216, 1368);
            // Pull the first missing snare backwards into the next kick.
            if (x > 122 && x < 126)
            {
                print += .76 * swell(x, 122, 124, 125.95, 126) * reel(14 - .5 * (x - 122), c);
            }
            double layer = glass(s, c, i, strain, open, hz);
            double ice = layer * (wet * .39 + .1 * inhale + .2 * hollow);
            double drum = p ? cuts[p][c] : 0;
            double exc = rasp + .29 * sin(phase * 4 + rasp * 3 + (c ? 1 : -1) * sin(phase * .01));
            double g = 1 - exp(-2 * M_PI * (152 + 1480 * edge + 316 * open) / SAMPLE_RATE);
            s->cone += g * (exc - s->cone);
            s->dc += .016 * (s->cone - s->dc);
            double low = depth * (subwave + (.21 + edge * .18) * (s->cone - s->dc)) * (1 - .84 * duck);
            int n = i % 28000;
            double tail = .53 * s->tape[(n + 28000 - (c ? 5107 : 7093)) % 28000] +
                          .31 * space_pair[1 - c].tape[(n + 28000 - 11813) % 28000];
            // Dotted echoes become a short stereo roll. Filter out the
            // kick so the space appears to move without moving the floor.
            int m = i % 14000;
            double pan = c ? .97 : .64;
            s->blur += .067 * (drum - s->blur);
            double scatter = space_pair[1 - c].ping[(m + 14000 - (c ? 11813 : 5906)) % 14000];
            s->ping[m] = pan * hollow * (drum - s->blur) + .76 * scatter;
            double input = drum + .63 * print;
            s->tape[n] = tail + (.16 + .33 * inhale + .2 * descent) * (input - body) + .18 * ice;
            double focus = 1 - .58 * swell(x, 211, 248, 249, 256) - .23 * swell(x, 894, 927, 945, 983);
            double mix = print * (1 - holes) * focus + (.82 * tanh(1.17 * (low + drum + ice + tail + scatter)));
            double cutoff = 1 - swell(y, 157, 158, 159.91, 160) - swell(x, 30, 31, 31.94, 32) -
                            .83 * swell(z, 126.97, 127.22, 127.95, 128);
            mix *= cutoff * glide_at(x, 1509, 1462);
            double peak = fabs(mix);
            if (peak > .72)
            {
                mix = copysign(.72 + .16 * tanh((peak - .72) / .16), mix);
            }
            rift[2 * i + c] = sampler_quantize(mix);
        }
    }
    progress_finish(&progress);
}

int main(int argc, char **argv)
{
    Cli options;
    csError error = cli_parse(argc, argv, &options);
    if (error || options.help)
    {
        return error;
    }

    if (!render_dive().samples)
    {
        return 1;
    }
    arrange();
    return cli_pcm(&options, (PcmBuffer){rift, LENGTH, 2, SAMPLE_RATE});
}
