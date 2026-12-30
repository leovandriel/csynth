#include "../../src/run/report.h"
#include "../util/test.h"

void test_report(void)
{
    Trace gain = {0};
    char output[128] = {0};
    FILE *file = fmemopen_(output, sizeof(output), "w");
    assert_not_null(file);
    RunLoop loop = report_run(file, &gain, "gain");
    Report *report = loop.context;
    assert_long_equal(loop.init(report), csErrorNone);
    assert_long_equal(loop.tick(report).run, csContinue);
    trace_write(&gain, 0, 0);
    trace_write(&gain, .1, .25);
    assert_long_equal(loop.tick(report).run, csContinue);

    // Drain the queue between reports. The last value remains pending
    // even if the signal stops producing samples before the next report.
    report->next = INFINITY;
    trace_write(&gain, .2, .5);
    trace_write(&gain, .3, NAN);
    assert_long_equal(loop.tick(report).run, csContinue);
    TracePoint p;
    assert(!trace_read(&gain, &p));
    assert_double_equal(report->last, .25);
    report->next = 0;
    assert_long_equal(loop.tick(report).run, csContinue);
    trace_write(&gain, .4, .5);
    report->next = 0;
    assert_long_equal(loop.tick(report).run, csContinue);
    assert_long_equal(fclose_(file), 0);
    assert_string_equal(output, "gain 0.25\ngain 0.5\n");
    run_loop_free(1, &loop, 1);
}
