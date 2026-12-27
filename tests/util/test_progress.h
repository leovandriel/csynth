#include <fcntl.h>

#include "../../src/util/progress.h"
#include "../util/test.h"

void test_progress(void)
{
    int output[2];
    assert_long_equal(pipe(output), 0);
    int saved = fcntl(STDERR_FILENO, F_DUPFD_CLOEXEC, 0);
    assert(saved >= 0);
    assert_long_equal(dup2(output[1], STDERR_FILENO), STDERR_FILENO);
    close(output[1]);

    // Redirected runs never emit progress, even after the initial delay.
    Progress progress = progress_begin("Skipping", 4096);
    progress.next = 0;
    progress_update(&progress, 1024);
    progress_finish(&progress);

    // Exercise the terminal path without sleeping or requiring a real TTY.
    progress.label = "Skipping";
    progress_update(&progress, 1024);
    progress.next = 0;
    progress_update(&progress, 1024);
    progress.next = 0;
    progress_update(&progress, 2048);
    progress_finish(&progress);
    assert_long_equal(dup2(saved, STDERR_FILENO), STDERR_FILENO);
    close(saved);

    char text[128] = {0};
    assert(read(output[0], text, sizeof(text) - 1) > 0);
    close(output[0]);
    assert_long_equal(strcmp(text, "\rSkipping  25%\rSkipping  50%\rSkipping 100%\r\e[K"), 0);
}
