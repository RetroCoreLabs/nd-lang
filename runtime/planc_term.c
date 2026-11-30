/*
 * planc_term.c - the terminal of a native PLANC program. See planc_term.h for what it
 * is for and what is and is not tried.
 */
#include "planc_term.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <winsock2.h> /* before windows.h, or the header warns */
#include <windows.h>
#include <conio.h>
#include <io.h>
#else
#include <errno.h>
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#endif

/* The bytes taken from the operating system and not yet given to the program. */
enum
{
    QUEUE_SIZE = 4096
};
static uint8_t queue[QUEUE_SIZE];
static int queue_head, queue_tail;
static int at_end; /* standard input has ended                      */
static int watched_fd = -1;
static int (*hook_next)(void);
static int (*hook_pending)(void);

void planc_term_hook(int (*next)(void), int (*pending)(void))
{
    hook_next = next;
    hook_pending = pending;
}

int planc_term_is_keyboard(void)
{
    if (hook_next != NULL)
    {
        return 1;
    }
#ifdef _WIN32
    return _isatty(0) != 0;
#else
    return isatty(0) != 0;
#endif
}

static void (*watched_drain)(void);

void planc_term_watch(int fd, void (*drain)(void))
{
    watched_fd = fd;
    watched_drain = drain;
}

#ifdef _WIN32

/* ---- Windows (MinGW): compiled, not run ----------------------------------------------
 * A pipe is asked with PeekNamedPipe, a console with _kbhit; there is no raw mode here
 * (the console is read with _getch, which does not echo). Waiting is a loop of short
 * sleeps: Windows has no poll() on a pipe. */

static int stdin_ready(void)
{
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    DWORD avail = 0;
    if (GetFileType(h) == FILE_TYPE_PIPE)
    {
        if (!PeekNamedPipe(h, NULL, 0, NULL, &avail, NULL))
        {
            return -1; /* the other end closed: the input has ended    */
        }
        return avail > 0;
    }
    if (GetFileType(h) == FILE_TYPE_CHAR)
    {
        return _kbhit() != 0;
    }
    if (GetFileType(h) == FILE_TYPE_DISK)
    {
        /* a file: bytes are there while the position is before the end */
        LARGE_INTEGER size;
        LARGE_INTEGER pos;
        if (!GetFileSizeEx(h, &size))
        {
            return -1;
        }
        pos.QuadPart = 0;
        if (!SetFilePointerEx(h, pos, &pos, FILE_CURRENT))
        {
            return -1;
        }
        return pos.QuadPart < size.QuadPart;
    }
    return 1; /* anything else: a read does not wait          */
}

static int read_one(void)
{
    HANDLE h = GetStdHandle(STD_INPUT_HANDLE);
    if (GetFileType(h) == FILE_TYPE_CHAR)
    {
        return _getch();
    }
    {
        unsigned char c;
        DWORD n = 0;
        if (!ReadFile(h, &c, 1, &n, NULL) || n == 0)
        {
            return -1;
        }
        return c;
    }
}

/* Is the watched socket readable now? select() with a read set; the first argument of
 * Winsock's select is ignored. */
static int bell_ready(void)
{
    fd_set set;
    struct timeval tv = {0, 0};
    if (watched_fd < 0)
    {
        return 0;
    }
    FD_ZERO(&set);
    FD_SET((SOCKET)watched_fd, &set);
    return select(0, &set, NULL, NULL, &tv) > 0;
}

void planc_term_raw(int on)
{
    (void)on;
}

int planc_term_pending(void)
{
    int r;
    if (hook_pending)
    {
        return hook_pending();
    }
    if (queue_head != queue_tail)
    {
        return queue_tail - queue_head;
    }
    if (at_end)
    {
        return 0;
    }
    r = stdin_ready();
    if (r < 0)
    {
        at_end = 1;
        return 0;
    }
    return r;
}

int planc_term_get(void)
{
    int c;
    if (hook_next)
    {
        return hook_next();
    }
    if (queue_head != queue_tail)
    {
        return queue[queue_head++];
    }
    if (at_end)
    {
        return -1;
    }
    c = read_one();
    if (c < 0)
    {
        at_end = 1;
    }
    return c;
}

int planc_term_sleep(uint32_t ms, int stop_on_key)
{
    uint32_t waited;
    for (waited = 0; waited < ms; waited += 5u)
    {
        if (stop_on_key && planc_term_pending() > 0)
        {
            return PLANC_WAKE_KEY;
        }
        if (bell_ready())
        {
            if (watched_drain)
            {
                watched_drain();
            }
            return PLANC_WAKE_BELL;
        }
        Sleep(5);
    }
    return PLANC_WAKE_ELAPSED;
}

#else /* POSIX */

static struct termios saved_tty;
static int raw_is_on;

void planc_term_raw(int on)
{
    struct termios t;
    if (on == raw_is_on || !isatty(0))
    {
        return;
    }
    if (on)
    {
        if (tcgetattr(0, &saved_tty) != 0)
        {
            return;
        }
        t = saved_tty;
        /* no echo, no line editing, no CR/NL translation; 8 bits; the signal keys stay. A
         * key reaches the program at once, as on a SINTRAN terminal. The output side is
         * left alone (OPOST) so that the host's line end still works. */
        t.c_iflag &= (tcflag_t) ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
        t.c_lflag &= (tcflag_t) ~(ECHO | ICANON | IEXTEN); /* ISIG stays: Ctrl-C still stops it */
        t.c_cflag |= CS8;
        t.c_cc[VMIN] = 1;
        t.c_cc[VTIME] = 0;
        if (tcsetattr(0, TCSAFLUSH, &t) == 0)
        {
            raw_is_on = 1;
        }
    }
    else
    {
        tcsetattr(0, TCSAFLUSH, &saved_tty);
        raw_is_on = 0;
    }
}

/* Take whatever standard input has now into the queue. Never waits. */
static void fill_without_waiting(void)
{
    struct pollfd p;
    ssize_t n;
    if (at_end || queue_tail == QUEUE_SIZE)
    {
        return;
    }
    p.fd = 0;
    p.events = POLLIN;
    p.revents = 0;
    if (poll(&p, 1, 0) <= 0)
    {
        return;
    }
    n = read(0, queue + queue_tail, (size_t)(QUEUE_SIZE - queue_tail));
    if (n > 0)
    {
        queue_tail += (int)n;
    }
    else if (n == 0 || (errno != EINTR && errno != EAGAIN))
    {
        at_end = 1;
    }
}

int planc_term_pending(void)
{
    if (hook_pending)
    {
        return hook_pending();
    }
    if (queue_head == queue_tail)
    {
        queue_head = queue_tail = 0;
        fill_without_waiting();
    }
    return queue_tail - queue_head;
}

int planc_term_get(void)
{
    ssize_t n;
    if (hook_next)
    {
        return hook_next();
    }
    if (queue_head != queue_tail)
    {
        return queue[queue_head++];
    }
    if (at_end)
    {
        return -1;
    }
    queue_head = queue_tail = 0;
    for (;;)
    {
        n = read(0, queue, 1); /* waits here                                */
        if (n > 0)
        {
            queue_tail = 1;
            queue_head = 1;
            return queue[0];
        }
        if (n == 0 || errno != EINTR)
        {
            at_end = 1;
            return -1;
        }
    }
}

int planc_term_sleep(uint32_t ms, int stop_on_key)
{
    struct pollfd p[2];
    int count = 0;
    int key_at = -1;
    int bell_at = -1;
    int r;
    if (stop_on_key)
    {
        if (planc_term_pending() > 0 || hook_next || hook_pending)
        {
            return planc_term_pending() > 0 ? PLANC_WAKE_KEY : PLANC_WAKE_ELAPSED;
        }
        if (!at_end)
        {
            p[count].fd = 0;
            p[count].events = POLLIN;
            p[count].revents = 0;
            key_at = count++;
        }
    }
    if (watched_fd >= 0)
    {
        p[count].fd = watched_fd;
        p[count].events = POLLIN;
        p[count].revents = 0;
        bell_at = count++;
    }
    r = poll(p, (nfds_t)count, ms > 0x7FFFFFFFu ? 0x7FFFFFFF : (int)ms);
    if (r <= 0)
    {
        return PLANC_WAKE_ELAPSED;
    }
    /* a bell first: a message is worth more than a key to a program that has been
     * waiting for either; the key stays in the descriptor for the next question */
    if (bell_at >= 0 && (p[bell_at].revents & (POLLIN | POLLHUP | POLLERR)))
    {
        if (watched_drain)
        {
            watched_drain();
        }
        return PLANC_WAKE_BELL;
    }
    if (key_at >= 0 && (p[key_at].revents & (POLLIN | POLLHUP)))
    {
        fill_without_waiting();
        return planc_term_pending() > 0 ? PLANC_WAKE_KEY : PLANC_WAKE_ELAPSED;
    }
    return PLANC_WAKE_ELAPSED;
}

#endif
