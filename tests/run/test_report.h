#include "../../src/func/gen/field.h"
#include "../../src/func/monitor/label.h"
#include "../../src/run/report.h"
#include "../util/test.h"

void test_report(void)
{
    double gain = .25;
    Func *f = label("gain", field(&gain));
    Sampler *offline = sampler_create(48000, ARGS_FUNC(f));
    Sampler *live = trace_buffer_sampler(48000, ARGS_FUNC(f, f));
    char output[128] = {0};
    FILE *file = fmemopen_(output, sizeof(output), "w");
    assert_not_null(file);
    RunLoop loop = report_run(file);
    assert_long_equal(loop.init(loop.context), csErrorNone);
    Report *report = loop.context;
    assert_long_equal(report->count, 2);
    sampler_next(offline);
    // Nothing has played. The first report must wait for a real value.
    assert_long_equal(loop.tick(report).run, csContinue);
    sampler_next(live);
    for (int i = 0; i < 3; i++)
    {
        report->next = 0;
        assert_long_equal(loop.tick(report).run, csContinue);
        gain = .5;
        sampler_next(live);
    }
    assert_long_equal(fclose_(file), 0);
    assert_string_equal(output, "gain 0.25\ngain[1] 0.25\ngain 0.5\ngain[1] 0.5\n");
    assert_null(trace_buffer_captures);
    sampler_free(live);
    sampler_free(offline);
    run_loop_free(1, &loop, 1);
    func_free();
}
