#include "../../../src/func/comp/comps.h"
#include "../../../src/func/gen/wrap.h"
#include "../../../src/io/sampler.h"
#include "../../util/test.h"

static double count_reads(double value, void *context)
{
    size_t *reads = context;
    (*reads)++;
    return value;
}

// A parent may keep a reader from init through cleanup.
static int remember_reader(CS_UNUSED size_t count, Gen **args, void *context)
{
    *(Gen **)context = args[0];
    return csErrorNone;
}

static double read_sample(CS_UNUSED size_t count, Gen **args, Eval *eval, CS_UNUSED void *context)
{
    return gen_eval(args[0], eval);
}

static void check_last_sample(CS_UNUSED size_t count, void *context)
{
    Gen *reader = *(Gen **)context;
    assert_double_equal(gen_eval(reader, NULL), .25);
}

void test_share(void)
{
    // Both readers rest on odd frames. The source runs through every rest
    // and neither the loop reset nor the second reader changes its position.
    size_t reads = 0;
    Func *ramp = wrap(count_reads, sum(_(.0625)), &reads);
    Func *source = share(ramp);
    Func *gated = seq_loop_(.125, source, _(0));
    Sampler *a = sampler_create(8, ARGS_FUNC(gated, gated));
    Sampler *b = sampler_create(8, ARGS_FUNC(source));
    sample_t frames[12];
    sampler_sample(a, 6, frames);
    assert_long_equal(reads, 6);
    for (int i = 0; i < 6; i++)
    {
        assert_long_equal(frames[2 * i], i % 2 ? 0 : i * 2048);
        assert_long_equal(frames[2 * i + 1], frames[2 * i]);
    }
    sampler_free(a);
    sampler_skip(b, 2);
    sampler_sample(b, 1, frames);
    assert_long_equal(frames[0], 4096);
    assert_long_equal(reads, 9);
    sampler_free(b);

    // A nested source sees the current frame. A separate share of the
    // same description runs independently, as does an ordinary use.
    reads = 0;
    Func *twice = share(add(source, source));
    a = sampler_create(8, ARGS_FUNC(twice, source, share(ramp), ramp));
    sampler_sample(a, 2, frames);
    assert_long_equal(reads, 6);
    assert_long_equal(frames[4], 4096);
    assert_long_equal(frames[5], 2048);
    sampler_free(a);

    // A shared output is already a source. Ordinary roots remain independent.
    reads = 0;
    a = sampler_create(8, ARGS_FUNC(source, ramp, source, ramp));
    assert_ptr_equal(a->channels[0], a->channels[2]);
    assert_ptr_unequal(a->channels[1], a->channels[3]);
    sampler_next(a);
    sampler_next(a);
    assert_long_equal(reads, 6);
    assert_double_equal(a->channels[2]->value, .0625);
    sampler_free(a);

    Func *probe = func_create(remember_reader, read_sample, check_last_sample, NULL, sizeof(Gen *), NULL, FuncFlagNone, share(_(.25)));
    a = sampler_create(8, ARGS_FUNC(share(probe)));
    sampler_next(a);
    sampler_free(a);

    // Only changes inside share affect the source clock.
    Func *time = timer(EvalParamPitchTick);
    Func *clock = share(time);
    a = sampler_create(8, ARGS_FUNC(pitch_(2, clock), pitch_(.5, clock), share(pitch_(2, time))));
    sampler_sample(a, 2, frames);
    assert_long_equal(frames[3], 4096);
    assert_long_equal(frames[4], 4096);
    assert_long_equal(frames[5], 8192);
    sampler_free(a);

    a = sampler_create(8, ARGS_FUNC(skip_(.25, clock), share(skip_(.25, time))));
    sampler_sample(a, 1, frames);
    assert_long_equal(frames[0], 0);
    assert_long_equal(frames[1], 8192);
    sampler_free(a);

    logger_set_level(LoggerLevelMute);
    assert_null(gen_create(source));
    assert_null(share(NULL));
    // A valid reference can still fail while constructing its producer,
    // after an earlier dependency has already been scheduled.
    Func *broken = share(add(source, NULL));
    assert_not_null(broken);
    assert_null(sampler_create(8, ARGS_FUNC(broken)));
    assert_null(sampler_create(8, ARGS_FUNC(add(source, broken))));
    func_free();
}
