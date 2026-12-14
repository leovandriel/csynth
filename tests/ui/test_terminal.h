#include <unistd.h>

#include "../../src/event/control_event.h"
#include "../../src/ui/terminal.h"
#include "../util/test.h"

void test_terminal(void)
{
    // A pipe lets us test escape sequences and EOF without a live terminal.
    int keys[2];
    assert_long_equal(pipe(keys), 0);
    const char bytes[] = "a\033[A\033[Bq\033";
    assert_long_equal(write(keys[1], bytes, sizeof(bytes) - 1), sizeof(bytes) - 1);
    close(keys[1]);
    assert_long_equal(dup2(keys[0], STDIN_FILENO), STDIN_FILENO);
    close(keys[0]);

    assert_long_equal(terminal_read('q'), 'a');
    assert_long_equal(terminal_read('q'), KEYBOARD_EVENT_UP);
    assert_long_equal(terminal_read('q'), KEYBOARD_EVENT_DOWN);
    assert_long_equal(terminal_read('q'), -1);
    assert_long_equal(terminal_read(EXIT_KEY), -1);
    assert_long_equal(terminal_read(EXIT_KEY), 0);
    assert(!feof(stdin));
}
