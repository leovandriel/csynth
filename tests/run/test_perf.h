#include "../../src/func/gen/const.h"
#include "../../src/io/file.h"
#include "../../src/run/perf.h"
#include "../util/test.h"

void test_perf(void)
{
    // A short block can be over budget while a longer block reports an underflow.
    PerfStats stats = {0};
    perf_add(&stats, 100, 200, .125, .25, paInputOverflow);
    perf_add(&stats, 300, 600, .375, .125, paOutputUnderflow);
    char line[256] = {0};
    FILE *out = fmemopen_(line, sizeof(line), "w");
    assert_not_null(out);
    perf_print(out, "test", &stats);
    fclose_(out);
    assert_not_null(strstr(line, "75.0% load"));
    assert_not_null(strstr(line, "250.00 ms max"));
    assert_not_null(strstr(line, "1/2 over budget"));
    assert_not_null(strstr(line, "underflows 1"));
    assert_not_null(strstr(line, "2 evals/frame"));

    // Run the real callback without a sound card. Use a low sample rate to
    // cover the snapshot handoff and partial last interval in a few frames.
    RunLoop loop = perf_run(const_(.5), const_(-.25));
    Perf *run = loop.context;
    assert_not_null(run);
    PlayerRun *player = &run->playback;
    assert_long_equal(player->count, 2);
    assert_long_equal(player->sample_rate, SAMPLE_RATE);
    run->out = fmemopen_(line, sizeof(line), "w");
    assert_not_null(run->out);
    player->player.sampler = sampler_create(4, player->count, player->channels);
    sample_t samples[8];
    assert_long_equal(perf_callback(NULL, samples, 4, NULL, paOutputUnderflow, run), paContinue);
    assert_long_equal(samples[0], sampler_quantize(.5));
    assert_long_equal(samples[1], sampler_quantize(-.25));
    assert(atomic_load(&run->ready));
    assert_long_equal(run->snapshot.evals, 8);
    assert_long_equal(run->snapshot.underflows, 1);
    perf_callback(NULL, samples, 4, NULL, 0, run);
    assert_long_equal(run->snapshot.underflows, 1);
    assert_long_equal(loop.tick(run).run, csContinue);
    assert(!atomic_load(&run->ready));
    perf_callback(NULL, samples, 1, NULL, 0, run);
    assert_long_equal(run->snapshot.frames, 5);
    assert_long_equal(run->snapshot.underflows, 0);
    perf_callback(NULL, samples, 1, NULL, 0, run);
    assert_long_equal(run->total.frames, 10);
    assert_long_equal(run->total.blocks, 4);
    assert_long_equal(run->total.evals, 20);
    sampler_free(player->player.sampler);
    perf_print(run->out, "total", &run->total);
    fclose_(run->out);
    assert_not_null(strstr(line, "total"));
    assert_not_null(strstr(line, "/4 over budget"));
    assert_not_null(strstr(line, "underflows 1"));
    run_loop_free(1, &loop, 0);
    func_free();
}
