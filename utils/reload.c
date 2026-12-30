//usr/bin/gcc "$0" -o bin/reload -Wall -Wextra -O3 && exec ./bin/reload "$@"; exit $?
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../src/io/file.h"
#include "../src/util/watch.h"
#include "./shared/compile.h"
#include "./shared/flags.h"

static volatile sig_atomic_t stopping;

static void request_stop(int signum)
{
    (void)signum;
    stopping = 1;
}

// Give play() a chance to release its audio device and restore the terminal.
static void stop_child(pid_t pid)
{
    if (pid <= 0)
    {
        return;
    }
    kill(pid, SIGINT);
    for (int i = 0; i < 50; i++)
    {
        if (waitpid(pid, NULL, WNOHANG) == pid)
        {
            return;
        }
        poll(NULL, 0, 10);
    }
    kill(pid, SIGKILL);
    process_wait(pid);
}

static pid_t build_program(char *source, char *program, char **extra)
{
    FILE *file = fopen_(source, "r");
    if (!file)
    {
        perror(source);
        return -1;
    }
    char line[4096] = {0};
    if (!fgets(line, sizeof(line), file) && ferror(file))
    {
        perror(source);
        fclose_(file);
        return -1;
    }
    fclose_(file);

    char *flags[128];
    if (compile_flags(line, extra, flags, sizeof(flags) / sizeof(*flags), false))
    {
        fprintf(stderr, "Too many compiler flags for %s\n", source);
        return -1;
    }
    return compile_start(source, program, flags);
}

static pid_t restart_player(pid_t player, char *program, const char *next)
{
    if (access(next, X_OK) || rename(next, program))
    {
        perror(next);
        return player;
    }
    stop_child(player);
    return process_start((char *[]){program, NULL}, NULL);
}

static int watch_program(Watch *watch, char *source, const char *directory, char **extra)
{
    char program[PATH_MAX], next[PATH_MAX];
    snprintf(program, sizeof(program), "%s/play", directory);
    snprintf(next, sizeof(next), "%s/next", directory);

    pid_t player = 0, compiler = 0;
    int pending = 1, result = 0;
    while (!stopping)
    {
        int status;
        if (player > 0 && waitpid(player, &status, WNOHANG) == player)
        {
            player = 0;
            // A normal exit ends the session. After a crash, wait for edits.
            if (WIFEXITED(status))
            {
                result = WEXITSTATUS(status);
                break;
            }
        }

        int changed = watch_poll(watch);
        if (changed < 0)
        {
            perror(source);
            result = EXIT_FAILURE;
            break;
        }
        if (changed)
        {
            pending = 1;
        }

        if (compiler > 0 && waitpid(compiler, &status, WNOHANG) == compiler)
        {
            compiler = 0;
            // A newer save supersedes a build that's still in progress.
            if (!stopping && !pending && !watch->missing && WIFEXITED(status) && WEXITSTATUS(status) == 0)
            {
                player = restart_player(player, program, next);
            }
            unlink(next);
        }

        // Let a burst of writes settle for one poll before compiling.
        if (!stopping && pending && !changed && !watch->missing && compiler <= 0)
        {
            compiler = build_program(source, next, extra);
            pending = 0;
        }
        poll(NULL, 0, 50);
    }
    stop_child(compiler);
    stop_child(player);
    unlink(next);
    unlink(program);
    return result;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        fprintf(stderr, "Usage: %s <source.c> [compiler-flags...]\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *source_path = argv[1];
    const char *name = file_name(source_path);
    if (strlen(name) <= 2 || strlen(name) > NAME_MAX || !has_suffix(name, ".c"))
    {
        fprintf(stderr, "Expected a C source file: %s\n", source_path);
        return EXIT_FAILURE;
    }
    Watch watch = {0};
    int error = watch_init(&watch, source_path);
    if (error)
    {
        fprintf(stderr, "Unable to watch '%s': %s\n", source_path, strerror(error));
        return EXIT_FAILURE;
    }

    struct sigaction action = {.sa_handler = request_stop};
    sigfillset(&action.sa_mask);
    if (sigaction(SIGTERM, &action, NULL) || sigaction(SIGINT, &action, NULL))
    {
        perror("sigaction");
        watch_close(&watch);
        return EXIT_FAILURE;
    }

    char directory[] = "./bin/reload-XXXXXX";
    if (!mkdtemp(directory))
    {
        perror(directory);
        return EXIT_FAILURE;
    }
    int status = watch_program(&watch, source_path, directory, argv + 2);
    watch_close(&watch);
    rmdir(directory);
    return status;
}
