/*
 * runcmd.h - run a program with its arguments, with no shell between (house standard 8.4:
 * no system()).
 *
 * The program and each argument are separate strings and the child gets them as they are:
 * a path with a blank, a quote, a dollar sign or a backtick is not read by a shell.
 *
 * What a shell line is written as here:
 *   cmd > file 2>&1         io.out_path = file, io.err_to_out = 1   (or runcmd_to_log)
 *   cmd < in > out 2> err   io.in_path, io.out_path, io.err_path
 *   cmd >> file 2>&1        io.out_path = file, io.append_out = 1, io.err_to_out = 1
 *   NAME=value cmd          io.env_assign = "NAME=value"
 *   ulimit -f N; cmd        io.fsize_limit = N * 512 (POSIX only)
 *   timeout N cmd           io.time_limit = N (POSIX only; the program is killed with
 *                           SIGKILL after N seconds, WIFSIGNALED is then true)
 *   command -v name         have_program(name)
 * Exit status: on POSIX the wait status of the program (test it with WIFEXITED and
 * WEXITSTATUS), on Windows its exit code. A program that cannot be started gives status 127
 * (POSIX: exit code 127); -1 means the helper itself failed.
 *
 * This is the only copy; every test program finds it through the include directory
 * tests/common set in the top CMakeLists.txt.
 *
 * The POSIX part uses fork and execvp: a test .c file that includes this must define
 * _POSIX_C_SOURCE 200809L before its first include (strict C99 hides them).
 * The Windows part (_spawnvp) is written from the C runtime documentation. It has been
 * parsed with stand-in headers only, never built with MinGW and never run; the tests run
 * in WSL / Linux (docs/handoff-2026-10-13.md).
 */
#ifndef RUNCMD_H
#define RUNCMD_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <process.h>
#else
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#endif

/* Where the child's standard streams go. All members NULL / 0: the child shares the
 * parent's. */
typedef struct runcmd_io
{
    const char *in_path;    /* standard input is read from this file */
    const char *out_path;   /* standard output is written to this file (cut to zero) */
    const char *err_path;   /* standard error is written to this file (cut to zero) */
    int err_to_out;         /* standard error goes where standard output goes */
    int append_out;         /* out_path is added to at its end instead of cut to zero */
    const char *env_assign; /* "NAME=value": set in the child's environment */
    uint64_t fsize_limit;   /* POSIX only: the child may not write a file larger than this */
    const char *work_dir;   /* the child starts with this as its current directory (the
                               redirect paths above are opened first, from the parent's) */
    unsigned time_limit;    /* POSIX only: seconds the child may run before it is killed;
                               0 = no limit. This replaces the GNU `timeout` program,
                               which macOS does not have. */
} runcmd_io;

#ifndef _WIN32

/* A regular file the caller may run: what `command -v` accepts for a path. */
static inline int runcmd_is_program(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode) && access(path, X_OK) == 0;
}

/* In the child: open `path` and put it on descriptor `target`. Returns 0 or -1. */
static inline int runcmd_redirect(const char *path, int flags, int target)
{
    int fd = open(path, flags, 0666);
    if (fd < 0)
    {
        return -1;
    }
    if (fd != target)
    {
        if (dup2(fd, target) < 0)
        {
            close(fd);
            return -1;
        }
        close(fd);
    }
    return 0;
}

/* The program argv[0] (looked up on PATH when it has no slash) with the arguments
 * argv[1..], the array ended by NULL. `io` may be NULL. */
static inline int runcmd(const char *const argv[], const runcmd_io *io)
{
    pid_t pid;
    int status;

    pid = fork();
    if (pid < 0)
    {
        return -1;
    }
    if (pid == 0)
    {
        /* the child; only _exit leaves it, so the parent's stdio buffers are not
         * written a second time */
        if (io != NULL)
        {
            if (io->in_path != NULL && runcmd_redirect(io->in_path, O_RDONLY, 0) != 0)
            {
                _exit(1);
            }
            if (io->out_path != NULL &&
                runcmd_redirect(io->out_path,
                                O_WRONLY | O_CREAT | (io->append_out ? O_APPEND : O_TRUNC), 1) != 0)
            {
                _exit(1);
            }
            if (io->err_to_out)
            {
                if (dup2(1, 2) < 0)
                {
                    _exit(1);
                }
            }
            else if (io->err_path != NULL &&
                     runcmd_redirect(io->err_path, O_WRONLY | O_CREAT | O_TRUNC, 2) != 0)
            {
                _exit(1);
            }
            if (io->env_assign != NULL)
            {
                char name[128];
                const char *eq = strchr(io->env_assign, '=');
                size_t n = eq != NULL ? (size_t)(eq - io->env_assign) : 0;
                if (eq == NULL || n == 0 || n >= sizeof name)
                {
                    _exit(1);
                }
                memcpy(name, io->env_assign, n);
                name[n] = '\0';
                if (setenv(name, eq + 1, 1) != 0)
                {
                    _exit(1);
                }
            }
            if (io->work_dir != NULL && chdir(io->work_dir) != 0)
            {
                _exit(1);
            }
            if (io->fsize_limit != 0)
            {
                struct rlimit rl;
                rl.rlim_cur = (rlim_t)io->fsize_limit;
                rl.rlim_max = (rlim_t)io->fsize_limit;
                if (setrlimit(RLIMIT_FSIZE, &rl) != 0)
                {
                    _exit(1);
                }
            }
        }
        /* execvp takes char *const[] for historical reasons and does not write the
         * strings */
        execvp(argv[0], (char *const *)argv);
        _exit(127);
    }
    if (io != NULL && io->time_limit != 0)
    {
        /* Look every 10 ms whether the child has ended; past the limit it is killed and
         * the wait below collects it, so its status says "killed by SIGKILL". */
        struct timespec start;
        struct timespec now;
        struct timespec tick = { 0, 10 * 1000 * 1000 };
        if (clock_gettime(CLOCK_MONOTONIC, &start) != 0)
        {
            return -1;
        }
        for (;;)
        {
            pid_t r = waitpid(pid, &status, WNOHANG);
            if (r == pid)
            {
                return status;
            }
            if (r < 0 && errno != EINTR)
            {
                return -1;
            }
            if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
            {
                return -1;
            }
            /* whole nanoseconds: comparing tv_sec alone fired up to one second early (a
             * start at 10.95 s and a look at 11.00 s counted as one second) */
            if ((int64_t)(now.tv_sec - start.tv_sec) * 1000000000 + (now.tv_nsec - start.tv_nsec) >=
                (int64_t)io->time_limit * 1000000000)
            {
                (void)kill(pid, SIGKILL);
                break;
            }
            (void)nanosleep(&tick, NULL);
        }
    }
    while (waitpid(pid, &status, 0) < 0)
    {
        if (errno != EINTR)
        {
            return -1;
        }
    }
    return status;
}

/* 1 when `name` is a program that runcmd can start: a path with a slash is checked as it
 * is, a plain name is looked for in the PATH directories (an empty one means the current
 * directory). The same answer as `command -v name` for a program that is a file. */
static inline int have_program(const char *name)
{
    const char *path;
    const char *p;

    if (name == NULL || name[0] == '\0')
    {
        return 0;
    }
    if (strchr(name, '/') != NULL)
    {
        return runcmd_is_program(name);
    }
    path = getenv("PATH");
    if (path == NULL)
    {
        return 0;
    }
    for (p = path;; p = strchr(p, ':') + 1)
    {
        const char *end = strchr(p, ':');
        size_t dir_len = end != NULL ? (size_t)(end - p) : strlen(p);
        char cand[4096];
        int n =
            snprintf(cand, sizeof cand, "%.*s%s%s", (int)dir_len, p, dir_len > 0 ? "/" : "", name);
        if (n > 0 && (size_t)n < sizeof cand && runcmd_is_program(cand))
        {
            return 1;
        }
        if (end == NULL)
        {
            break;
        }
    }
    return 0;
}

#else /* _WIN32 */

/* Windows: the streams are moved by duplicating the C runtime descriptors 0, 1 and 2
 * round the _spawnvp call, then put back. */
static inline int runcmd_open_std(const char *path, int flags, int target, int saved[3])
{
    int fd = _open(path, flags | _O_BINARY, 0666);
    if (fd < 0)
    {
        return -1;
    }
    saved[target] = _dup(target);
    if (saved[target] < 0 || _dup2(fd, target) < 0)
    {
        _close(fd);
        return -1;
    }
    _close(fd);
    return 0;
}

static inline int runcmd(const char *const argv[], const runcmd_io *io)
{
    int saved[3] = {-1, -1, -1};
    int rc = -1;
    int i;
    size_t argc = 0;
    char **quoted;
    char env_name[128] = "";
    char *old_env = NULL;
    char old_cwd[1024] = "";

    while (argv[argc] != NULL)
    {
        argc++;
    }
    quoted = (char **)calloc(argc + 1, sizeof *quoted);
    if (quoted == NULL)
    {
        return -1;
    }
    /* _spawnvp does not quote: an argument with a blank is wrapped. A quote or a final
     * backslash in such an argument would need the full Windows rules; none of the
     * tests has one, so it fails instead of guessing. */
    for (i = 0; (size_t)i < argc; i++)
    {
        size_t n = strlen(argv[i]);
        int blank = n == 0 || strpbrk(argv[i], " \t") != NULL;
        if (strchr(argv[i], '"') != NULL || (blank && n > 0 && argv[i][n - 1] == '\\'))
        {
            goto done;
        }
        quoted[i] = (char *)malloc(n + 3);
        if (quoted[i] == NULL)
        {
            goto done;
        }
        if (blank)
        {
            snprintf(quoted[i], n + 3, "\"%s\"", argv[i]);
        }
        else
        {
            memcpy(quoted[i], argv[i], n + 1);
        }
    }
    fflush(NULL);
    if (io != NULL)
    {
        if (io->in_path != NULL && runcmd_open_std(io->in_path, _O_RDONLY, 0, saved) != 0)
        {
            goto done;
        }
        if (io->out_path != NULL &&
            runcmd_open_std(io->out_path,
                            _O_WRONLY | _O_CREAT | (io->append_out ? _O_APPEND : _O_TRUNC), 1,
                            saved) != 0)
        {
            goto done;
        }
        if (io->err_to_out)
        {
            saved[2] = _dup(2);
            if (saved[2] < 0 || _dup2(1, 2) < 0)
            {
                goto done;
            }
        }
        else if (io->err_path != NULL &&
                 runcmd_open_std(io->err_path, _O_WRONLY | _O_CREAT | _O_TRUNC, 2, saved) != 0)
        {
            goto done;
        }
        if (io->env_assign != NULL)
        {
            const char *eq = strchr(io->env_assign, '=');
            size_t n = eq != NULL ? (size_t)(eq - io->env_assign) : 0;
            const char *old;
            if (eq == NULL || n == 0 || n >= sizeof env_name)
            {
                goto done;
            }
            memcpy(env_name, io->env_assign, n);
            env_name[n] = '\0';
            old = getenv(env_name);
            if (old != NULL)
            {
                old_env = _strdup(old);
            }
            if (_putenv_s(env_name, eq + 1) != 0)
            {
                env_name[0] = '\0';
                goto done;
            }
        }
    }
    if (io != NULL && io->work_dir != NULL)
    {
        /* the spawned program inherits the current directory of this one: change it
         * round the call and put it back */
        if (_getcwd(old_cwd, sizeof old_cwd) == NULL || _chdir(io->work_dir) != 0)
        {
            old_cwd[0] = '\0';
            goto done;
        }
    }
    rc = (int)_spawnvp(_P_WAIT, quoted[0], (const char *const *)quoted);
    if (rc == -1)
    {
        rc = 127;
    }
done:
    if (old_cwd[0] != '\0')
    {
        _chdir(old_cwd);
    }
    for (i = 2; i >= 0; i--)
    {
        if (saved[i] >= 0)
        {
            _dup2(saved[i], i);
            _close(saved[i]);
        }
    }
    if (env_name[0] != '\0')
    {
        _putenv_s(env_name, old_env != NULL ? old_env : "");
    }
    free(old_env);
    for (i = 0; (size_t)i < argc; i++)
    {
        free(quoted[i]);
    }
    free(quoted);
    return rc;
}

/* `command -v` is not a cmd.exe command: the lines that used it always failed on
 * Windows, so the tests that need these programs said NOT RUN there. Kept as it was. */
static inline int have_program(const char *name)
{
    (void)name;
    return 0;
}

#endif /* _WIN32 */

/* The common case: standard output and standard error of the program go to the file `log`
 * (the shell form `cmd > log 2>&1`). `env_assign` may be NULL. */
static inline int runcmd_to_log(const char *const argv[], const char *log, const char *env_assign)
{
    runcmd_io io;
    memset(&io, 0, sizeof io);
    io.out_path = log;
    io.err_to_out = 1;
    io.env_assign = env_assign;
    return runcmd(argv, &io);
}

#endif /* RUNCMD_H */
