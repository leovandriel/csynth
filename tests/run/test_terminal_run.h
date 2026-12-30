#include "../../src/func/control/controls.h"
#include "../../src/run/terminal_run.h"
#include "../util/test.h"

static void test_terminal_recording(void)
{
    char filename[] = "output/track-XXXXXX";
    int fd = mkstemp(filename);
    assert(fd >= 0);
    assert_long_equal(close(fd), 0);

    Keys live = {0};
    TerminalRun reader = {.keys = &live, .recording = fopen_(filename, "w")};
    assert_not_null(reader.recording);
    control_queue_start();
    assert_long_equal(terminal_run_press(&reader, .25, 'x'), csErrorNone);
    keyboard_input_send(&live, 'b');
    assert_long_equal(terminal_run_press(&reader, .75, 'z'), csErrorNone);
    for (int i = 3; i < CONTROL_QUEUE_CAPACITY - CONTROL_QUEUE_RELEASES; i++)
    {
        assert(keyboard_input_send(&live, 'c'));
    }
    // Rejected input never enters the recording.
    assert_long_equal(terminal_run_press(&reader, .9, 'a'), csErrorNone);
    assert_double_equal(live.presses['x'], 0);
    control_queue_drain();
    control_queue_stop();
    assert_double_equal(live.presses['b'], 1);
    assert_long_equal(fclose_(reader.recording), 0);

    KeyList keys = {0};
    assert_long_equal(key_list_read_filename(&keys, filename), csErrorNone);
    Keys playback = {0};
    Func *notes = add(tap(&playback, 'x', _(1)), tap(&playback, 'z', _(2)));
    Gen *song = gen_create(replay(&playback, filename, notes));
    assert_long_equal(unlink(filename), 0);
    Eval eval = {.params = {[EvalParamTempoTick] = .25}};
    assert_double_equal(gen_eval(song, &eval), 0);
    assert_double_equal(gen_eval(song, &eval), 1);
    assert_double_equal(gen_eval(song, &eval), 1);
    assert_double_equal(gen_eval(song, &eval), 3);
    assert_double_equal(live.presses['x'], 1);
    assert_double_equal(live.presses['z'], 1);
    gen_free(song);
    assert_not_null(keys.head);
    assert_not_null(keys.head->next);
    assert_ptr_equal(keys.head->next, keys.tail);
    assert_long_equal(keys.head->key, 'x');
    assert_double_equal(keys.head->time, .25);
    assert_long_equal(keys.tail->key, 'z');
    assert_double_equal(keys.tail->time, .75);
    key_list_clear(&keys);
    func_free();
}

void test_terminal_run(void)
{
    test_terminal_recording();
    // A redirected stream belongs to the caller. Even an optional
    // terminal reader must leave its bytes untouched.
    int fds[2];
    assert_long_equal(pipe(fds), 0);
    assert_long_equal(write(fds[1], "q", 1), 1);
    close(fds[1]);
    assert_long_equal(dup2(fds[0], STDIN_FILENO), STDIN_FILENO);
    close(fds[0]);
    Keys keys = {0};
    RunLoop loop = computer(&keys);
    assert_null(loop.context);
    Terminal fallback = {0};
    assert_long_equal(terminal_poll(&fallback, 'q'), 0);
    terminal_close(&fallback);
    assert_long_equal(getchar(), 'q');
}
