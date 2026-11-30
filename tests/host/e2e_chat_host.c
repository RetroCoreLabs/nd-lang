/*
 * e2e_chat_host.c - the chat server and the chat client, compiled by this repository's
 * host back end, run together on the host: ndxmsgd (the message system), the server, and
 * the client driven by the script of the real runs; the client's console stream is
 * compared with the stream the REAL client wrote on real SINTRAN.
 *
 * THE SCRIPT (docs/chat/status.md 5.5, the same for the ND-100 and ND-500 pairs):
 *     hello world / /who / a key / /list / a key / /nick ANNA / second line /
 *     /topic the topic / /exit
 * THE ORACLE: tests/host/chat/real-client-console.bin, the console stream of the real ND-500
 * client (real PLANC-500 G, real ND Linker) against the real ND-100 server, on SINTRAN III
 * VSX/500 L with XMSG M00, terminal type 6 (the "C500" run of docs/chat/status.md 12). The
 * stream is cut into tokens (an escape sequence, a line drawing character, a line end, a run
 * of text), and the two lists are compared token by token.
 *
 * WHAT IS MADE EQUAL BEFORE THE COMPARISON, and why it is not the program's doing:
 *   - the real stream ends with SINTRAN's own prompt after the program ended; the compared
 *     part ends at the last token of the program (ESC [ q, RESETSCREEN);
 *   - CR LF is read as LF: the host's output goes through planc_outbt, which writes the
 *     host's line end (docs/host/design.md section 6);
 *   - the date and the clock ("16 12 09:34", "09:35  ") are replaced by a mark: the real run
 *     was in 1988, and the host's clock is pinned only so that its minute does not change.
 * WHAT IS HELD TO EXACT PLACES (BUGS.md H7): the real stream has one cursor position the
 * host stream has not: ESC [ 1 3 ; 2 5 H after the 31 blanks of row 13 and before ESC [ 1 4
 * ; 2 5 H, in the two places where the chat clears its panel (VTCREC over 7 rows). The test
 * allows exactly that token, in exactly that place, and requires exactly two of them. Any
 * other difference fails the test.
 *
 * POSIX only (it forks the programs): elsewhere it says NOT RUN and ends with 77.
 */
/* strict C99 hides the POSIX calls this test needs (fork, kill, setenv, usleep) */
#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE 1

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32

int main(void)
{
    printf("NOT RUN: e2e_chat_host starts processes with fork; no Windows form is written\n");
    return 77;
}

#else

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "tmproot.h"

#ifndef E2E_NDXMSGD
// clang-format off
#error "the build must give E2E_NDXMSGD, E2E_CHAT_SERVER, E2E_CHAT_CLIENT," \
       " E2E_REAL_STREAM, E2E_WORK_DIR"
// clang-format on
#endif

static int failures;
static int checks;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        checks++;                                                                                  \
        if (!(cond))                                                                               \
        {                                                                                          \
            failures++;                                                                            \
            printf("FAILED line %d: %s\n", __LINE__, #cond);                                       \
        }                                                                                          \
    } while (0)

enum
{
    MAX_TOKEN = 1024,
    SCRIPT_PAUSE_US = 800000, /* between the lines of the script                 */
    START_PAUSE_US = 1500000, /* before the first line: the client joins          */
    CLIENT_LIMIT_S = 45,
    PINNED_CLOCK = 598268040 /* 1988-12-16 09:34:00 UTC                          */
};

/* ---- files and processes -------------------------------------------------------------- */

static char *read_file(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    char *data;
    int64_t size;
    if (!f)
    {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    size = (int64_t)ftell(f);
    fseek(f, 0, SEEK_SET);
    data = (char *)malloc((size_t)size + 1);
    if (data && fread(data, 1, (size_t)size, f) == (size_t)size)
    {
        data[size] = 0;
        *n = (size_t)size;
    }
    else
    {
        free(data);
        data = NULL;
    }
    fclose(f);
    return data;
}

/* Starts `program` with the arguments, standard input from `in_fd` (or /dev/null), standard
 * output and error to the two files. Returns the process number. */
static pid_t spawn(const char *program, char *const argv[], int in_fd, const char *out_path,
                   const char *err_path)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        int out = open(out_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        int err = open(err_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (in_fd < 0)
        {
            in_fd = open("/dev/null", O_RDONLY);
        }
        dup2(in_fd, 0);
        dup2(out, 1);
        dup2(err, 2);
        execv(program, argv);
        _exit(127);
    }
    return pid;
}

/* Waits for the process up to `seconds`; returns its exit status, or -1 after killing it
 * (by its number: it is one this test started). */
static int wait_for(pid_t pid, int seconds)
{
    int status;
    int waited = 0;
    for (;;)
    {
        pid_t r = waitpid(pid, &status, WNOHANG);
        if (r == pid)
        {
            return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
        }
        if (waited >= seconds * 10)
        {
            kill(pid, SIGKILL);
            waitpid(pid, &status, 0);
            return -1;
        }
        usleep(100000);
        waited++;
    }
}

static void stop(pid_t pid)
{
    int status;
    kill(pid, SIGTERM);
    waitpid(pid, &status, 0);
}

/* ---- tokens --------------------------------------------------------------------------- */

typedef struct
{
    char *bytes;
    int length;
} token;

typedef struct
{
    token *list;
    int count;
    int room;
} tokens;

static void add(tokens *t, const char *bytes, int length)
{
    if (t->count == t->room)
    {
        int room = t->room ? t->room * 2 : 512;
        token *grown = (token *)realloc(t->list, (size_t)room * sizeof(token));

        if (grown == NULL)
        {
            fprintf(stderr, "e2e_chat_host: out of memory\n");
            exit(2);
        }
        t->list = grown;
        t->room = room;
    }
    t->list[t->count].bytes = (char *)malloc((size_t)length + 1);
    if (t->list[t->count].bytes == NULL)
    {
        fprintf(stderr, "e2e_chat_host: out of memory\n");
        exit(2);
    }
    memcpy(t->list[t->count].bytes, bytes, (size_t)length);
    t->list[t->count].bytes[length] = 0;
    t->list[t->count].length = length;
    t->count++;
}

/* An escape sequence, a line drawing character (SO letter SI), a line end (CR LF is turned
 * into LF), or a run of the bytes between. Starts at the first ESC <. */
static void tokenize(const char *data, size_t n, tokens *out)
{
    size_t i = 0;
    size_t j;
    while (i + 1 < n && !(data[i] == 0x1B && data[i + 1] == '<'))
    {
        i++;
    }
    while (i < n)
    {
        unsigned char c = (unsigned char)data[i];
        if (c == 0x1B)
        {
            j = i + 1;
            if (j < n && data[j] == '[')
            {
                j++;
                while (j < n &&
                       (data[j] == ';' || data[j] == '?' || (data[j] >= '0' && data[j] <= '9')))
                {
                    j++;
                }
                if (j < n)
                {
                    j++;
                }
            }
            else if (j < n && (data[j] == '(' || data[j] == ')'))
            {
                j += 2;
            }
            else
            {
                j++;
            }
        }
        else if (c == 0x0E && i + 2 < n && data[i + 2] == 0x0F)
        {
            j = i + 3;
        }
        else if (c == '\r' && i + 1 < n && data[i + 1] == '\n')
        {
            add(out, "\n", 1);
            i += 2;
            continue;
        }
        else if (c == '\n' || c == '\r')
        {
            j = i + 1;
        }
        else
        {
            j = i + 1;
            while (j < n && data[j] != 0x1B && data[j] != 0x0E && data[j] != '\r' &&
                   data[j] != '\n')
            {
                j++;
            }
        }
        if (j > n)
        {
            j = n;
        }
        if (j - i > MAX_TOKEN)
        {
            j = i + MAX_TOKEN;
        }
        add(out, data + i, (int)(j - i));
        i = j;
    }
}

static void release(tokens *t)
{
    int i;
    for (i = 0; i < t->count; i++)
    {
        free(t->list[i].bytes);
    }
    free(t->list);
    t->list = NULL;
    t->count = t->room = 0;
}

/* The date and clock of the screen are marks: "dd mm hh:mm" and a line that starts "hh:mm  ". */
static void normalize(token *t)
{
    int i;
    if (t->length == 11 && t->bytes[2] == ' ' && t->bytes[5] == ' ' && t->bytes[8] == ':')
    {
        memcpy(t->bytes, "<date>", 7); /* 6 bytes and the 0; the buffer has room for 12 */
        t->length = 6;
    }
    else if (t->length >= 7 && t->bytes[2] == ':' && t->bytes[5] == ' ' && t->bytes[6] == ' ')
    {
        for (i = 0; i < 5; i++)
        {
            t->bytes[i] = '#';
        }
    }
}

static int is(const token *t, const char *text)
{
    return t->length == (int)strlen(text) && memcmp(t->bytes, text, (size_t)t->length) == 0;
}

static int is_blanks(const token *t, int n)
{
    int i;
    if (t->length != n)
    {
        return 0;
    }
    for (i = 0; i < n; i++)
    {
        if (t->bytes[i] != ' ')
        {
            return 0;
        }
    }
    return 1;
}

static void show(const token *t)
{
    int i;
    for (i = 0; i < t->length && i < 60; i++)
    {
        unsigned char c = (unsigned char)t->bytes[i];
        if (c == 0x1B)
        {
            printf("<ESC>");
        }
        else if (c == 0x0E)
        {
            printf("<SO>");
        }
        else if (c == 0x0F)
        {
            printf("<SI>");
        }
        else if (c == '\n')
        {
            printf("<LF>");
        }
        else
        {
            putchar(c);
        }
    }
    putchar(' ');
}

/* ---- the run -------------------------------------------------------------------------- */

static const char *const script[] = {
    "hello world\n",      "/who\n", " ", "/list\n", " ", "/nick ANNA\n", "second line\n",
    "/topic the topic\n", "/exit\n"};

static void test_pair(void)
{
    char root[400];
    char path[512];
    char err[512];
    char line[256];
    char port_text[16];
    char *argv_d[6];
    char *argv_s[2];
    char *argv_c[2];
    int pipe_fd[2];
    int i;
    int port = 0;
    pid_t daemon;
    pid_t server;
    pid_t client;
    size_t n;
    char *text;
    int status;

    /* a root of its own, empty at the start and removed at the end (BUGS.md H22): the
     * pair writes CHATH1:DATA and CHATLG2:SYMB and must never meet a file of an earlier run */
    if (tmproot_make(E2E_WORK_DIR, "chat", root, sizeof root) != 0)
    {
        printf("FAIL: cannot make the private root under %s\n", E2E_WORK_DIR);
        failures++;
        return;
    }
    snprintf(path, sizeof path, "%s/SYSTEM", root);
    mkdir(path, 0755);
    snprintf(path, sizeof path, "%s/GUEST", root);
    mkdir(path, 0755);
    /* The user file of the root: the client calls 143B ExecutionInfo, and ndmonlib takes
     * the directory and user index from USERS.JSON and stops the call for a user the
     * file does not name (ndmonlib include/ndmon/mon_config.h, docs/users-json.md).
     * SYSTEM is directory 0, user 0 under SINTRAN III (probe MC25). */
    snprintf(path, sizeof path, "%s/USERS.JSON", root);
    {
        FILE *users = fopen(path, "w");

        CHECK(users != NULL);
        if (users)
        {
            fputs("{ \"users\": [ { \"name\": \"SYSTEM\", \"directory_index\": 0, \"user_index\": 0 } ] }\n",
                  users);
            fclose(users);
        }
    }

    /* the environment of every program of the pair */
    setenv("PLANC_SINTRAN_ROOT", root, 1);
    setenv("PLANC_SINTRAN_USER", "SYSTEM", 1);
    snprintf(line, sizeof line, "%d", PINNED_CLOCK);
    setenv("ND500X_PIN_CLOCK", line, 1);
    unsetenv("ND500X_TERMINAL_TYPE");

    /* ndxmsgd on a port the system chooses; it says which on its first line */
    argv_d[0] = (char *)E2E_NDXMSGD;
    argv_d[1] = (char *)"--port";
    argv_d[2] = (char *)"0";
    argv_d[3] = NULL;
    snprintf(path, sizeof path, "%s/chat-daemon.out", E2E_WORK_DIR);
    snprintf(err, sizeof err, "%s/chat-daemon.err", E2E_WORK_DIR);
    daemon = spawn(E2E_NDXMSGD, argv_d, -1, path, err);
    for (i = 0; i < 50 && port == 0; i++)
    {
        usleep(100000);
        text = read_file(path, &n);
        if (text)
        {
            const char *p = strstr(text, "port ");
            if (p)
            {
                char *port_end;
                int64_t value = (int64_t)strtol(p + 5, &port_end, 10);

                if (port_end != p + 5)
                {
                    port = (int)value;
                }
            }
            free(text);
        }
    }
    CHECK(port > 0);
    snprintf(port_text, sizeof port_text, "%d", port);
    setenv("PLANC_XMSG_PORT", port_text, 1);

    /* the server */
    argv_s[0] = (char *)E2E_CHAT_SERVER;
    argv_s[1] = NULL;
    snprintf(path, sizeof path, "%s/chat-server.out", E2E_WORK_DIR);
    snprintf(err, sizeof err, "%s/chat-server.err", E2E_WORK_DIR);
    server = spawn(E2E_CHAT_SERVER, argv_s, -1, path, err);
    usleep(START_PAUSE_US);

    /* the client, its keys written one by one into a pipe. A client that ends before the
     * script is written must fail the status check below, not kill this test with SIGPIPE
     * on the next write: with SIGPIPE ignored that write returns -1 and the loop stops. */
    signal(SIGPIPE, SIG_IGN);
    CHECK(pipe(pipe_fd) == 0);
    argv_c[0] = (char *)E2E_CHAT_CLIENT;
    argv_c[1] = NULL;
    snprintf(path, sizeof path, "%s/chat-client.out", E2E_WORK_DIR);
    snprintf(err, sizeof err, "%s/chat-client.err", E2E_WORK_DIR);
    client = spawn(E2E_CHAT_CLIENT, argv_c, pipe_fd[0], path, err);
    close(pipe_fd[0]);
    usleep(START_PAUSE_US);
    for (i = 0; i < (int)(sizeof script / sizeof script[0]); i++)
    {
        if (write(pipe_fd[1], script[i], strlen(script[i])) < 0)
        {
            break;
        }
        usleep(SCRIPT_PAUSE_US);
    }
    close(pipe_fd[1]);
    status = wait_for(client, CLIENT_LIMIT_S);
    CHECK(status == 0);
    stop(server);
    stop(daemon);
    CHECK(tmproot_remove(E2E_WORK_DIR, root) == 0);

    /* the server's first line is the one the real server printed */
    snprintf(path, sizeof path, "%s/chat-server.out", E2E_WORK_DIR);
    text = read_file(path, &n);
    CHECK(text != NULL);
    if (text)
    {
        CHECK(strncmp(text, "CHATSV: room open, port      4 command      5 trunk      6\n", 56) ==
              0);
        free(text);
    }
}

/* The client's stream against the real one. */
static void test_screen(void)
{
    char path[512];
    size_t n_real = 0;
    size_t n_host = 0;
    char *real_data = read_file(E2E_REAL_STREAM, &n_real);
    char *host_data;
    tokens real = {0, 0, 0};
    tokens host = {0, 0, 0};
    int i;
    int j;
    int strays = 0;
    int differences = 0;
    int real_all;

    snprintf(path, sizeof path, "%s/chat-client.out", E2E_WORK_DIR);
    host_data = read_file(path, &n_host);
    CHECK(real_data != NULL);
    CHECK(host_data != NULL);
    if (!real_data || !host_data)
    {
        return;
    }
    tokenize(real_data, n_real, &real);
    tokenize(host_data, n_host, &host);
    for (i = 0; i < real.count; i++)
    {
        normalize(&real.list[i]);
    }
    for (i = 0; i < host.count; i++)
    {
        normalize(&host.list[i]);
    }
    real_all = real.count;
    /* the real stream's end: after the last RESETSCREEN token SINTRAN's prompt follows */
    for (i = real.count - 1; i > 0; i--)
    {
        if (is(&real.list[i], "\033[q"))
        {
            real.count = i + 1;
            break;
        }
    }
    printf("tokens: real %d, host %d\n", real.count, host.count);

    i = j = 0;
    while (i < real.count && j < host.count)
    {
        if (real.list[i].length == host.list[j].length &&
            memcmp(real.list[i].bytes, host.list[j].bytes, (size_t)real.list[i].length) == 0)
        {
            i++;
            j++;
            continue;
        }
        /* the one written difference: ESC [ 13 ; 25 H between 31 blanks and ESC [ 14 ; 25 H */
        if (i > 0 && i + 1 < real.count && is(&real.list[i], "\033[13;25H") &&
            is_blanks(&real.list[i - 1], 31) && is(&real.list[i + 1], "\033[14;25H"))
        {
            strays++;
            i++;
            continue;
        }
        differences++;
        printf("DIFFERENCE at real token %d, host token %d:\n  real: ", i, j);
        show(&real.list[i]);
        printf("\n  host: ");
        show(&host.list[j]);
        printf("\n");
        break;
    }
    CHECK(differences == 0);
    CHECK(i == real.count);
    CHECK(j == host.count);
    CHECK(strays == 2);
    real.count = real_all; /* free the tokens that were cut off too */
    release(&real);
    release(&host);
    free(real_data);
    free(host_data);
}

int main(void)
{
    test_pair();
    test_screen();
    printf("%d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}

#endif
