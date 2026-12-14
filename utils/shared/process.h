#ifndef CSYNTH_SHARED_PROCESS_H
#define CSYNTH_SHARED_PROCESS_H

#include <errno.h>
#include <spawn.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

// Pass arguments directly to the program, including paths containing spaces.
static inline pid_t process_start(char *const argv[], const posix_spawn_file_actions_t *actions)
{
    pid_t pid;
    int error = posix_spawnp(&pid, argv[0], actions, NULL, argv, environ);
    if (error)
    {
        fprintf(stderr, "%s: %s\n", argv[0], strerror(error));
        return -1;
    }
    return pid;
}

static inline int process_wait(pid_t pid)
{
    if (pid < 0)
    {
        return 1;
    }
    int status;
    while (waitpid(pid, &status, 0) < 0)
    {
        if (errno != EINTR)
        {
            perror("waitpid");
            return 1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

#define process_run(...) process_wait(process_start((char *[]){__VA_ARGS__, NULL}, NULL))

#endif // CSYNTH_SHARED_PROCESS_H
