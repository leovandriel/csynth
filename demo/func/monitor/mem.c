//usr/bin/gcc "$0" -o bin/mem -Wall -Wextra -O3 -lm -lportaudio -DALLOC_TRACE && ./bin/mem "$@"; exit $?
#include "../../../src/func/all.h"
#include "../../../src/run/play.h"
#include "../../../src/run/report.h"

int main(void)
{
    // The launch line enables ALLOC_TRACE for allocation totals.
    func pluck = karplus_strong_(C4, .2);
    return play(mem(mul_(.4, loop_(1, pluck))), report_run(stderr));
}
