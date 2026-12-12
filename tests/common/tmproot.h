/*
 * tmproot.h - a private, empty directory for one program of a gate, removed after it.
 *
 * The gates run many programs one after the other. A program that writes a file (OPEN,
 * CreateFile, a file the tutorial makes) leaves it behind, and the next program, or the next
 * run of the gate, then finds it: probe filelib/H08 and tutorial T1905 both use the file
 * T19RAND:DATA and print another FILESIZE when it is already there (BUGS.md H22). So each
 * program gets a directory of its own, empty when it starts and removed when it ends.
 *
 * Only a directory made by tmproot_make is ever removed: tmproot_remove refuses a path that
 * does not start with the base directory and ".run." and has no "..", and it does not follow
 * symbolic links (a link is unlinked, never entered).
 *
 * POSIX and Windows (the Win32 branch at the end of this file). On POSIX the caller defines _POSIX_C_SOURCE 200809L before its first include, as for
 * runcmd.h. Every test program finds this file through the include directory tests/common.
 */
#ifndef TMPROOT_H
#define TMPROOT_H

#ifndef _WIN32

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define TMPROOT_TAG "/.run."

/* Makes the directory <base>/.run.<pid>.<name> (the process id keeps two test processes
 * apart). Fails when the name exists: an old directory is never reused. 0 on success. */
static inline int tmproot_make(const char *base, const char *name, char *root, size_t size)
{
    int n = snprintf(root, size, "%s" TMPROOT_TAG "%ld.%s", base, (long)getpid(), name);
    if (n <= 0 || (size_t)n >= size)
    {
        return -1;
    }
    return mkdir(root, 0777);
}

/* Removes `path` and all that is in it (`top` is 1 for the directory tmproot_make made, 0 in
 * the recursion). 0 when everything is gone. */
static inline int tmproot_remove_in(const char *base, const char *path, int top)
{
    DIR *d;
    struct dirent *e;
    struct stat st;
    char child[1400];
    int rc = 0;

    if (top && (strncmp(path, base, strlen(base)) != 0 ||
                strncmp(path + strlen(base), TMPROOT_TAG, strlen(TMPROOT_TAG)) != 0 ||
                strstr(path, "..") != NULL))
    {
        return -1;
    }
    d = opendir(path);
    if (d == NULL)
    {
        return -1;
    }
    while ((e = readdir(d)) != NULL)
    {
        int n;
        if (strcmp(e->d_name, ".") == 0 || strcmp(e->d_name, "..") == 0)
        {
            continue;
        }
        n = snprintf(child, sizeof child, "%s/%s", path, e->d_name);
        if (n <= 0 || (size_t)n >= sizeof child || lstat(child, &st) != 0)
        {
            rc = -1;
            continue;
        }
        if (S_ISDIR(st.st_mode))
        {
            rc |= tmproot_remove_in(base, child, 0);
        }
        else if (unlink(child) != 0)
        {
            rc = -1;
        }
    }
    closedir(d);
    return rc | rmdir(path);
}

static inline int tmproot_remove(const char *base, const char *path)
{
    return tmproot_remove_in(base, path, 1);
}

#else /* _WIN32 */

/* The same three routines on Windows, with the Win32 calls (MinGW). A directory entry that
 * is a reparse point (a symbolic link or junction) is removed as the link, never entered. */
#include <stdio.h>
#include <string.h>
#include <windows.h>

#define TMPROOT_TAG "/.run."

static inline int tmproot_make(const char *base, const char *name, char *root, size_t size)
{
    int n = snprintf(root, size, "%s" TMPROOT_TAG "%lu.%s", base, (unsigned long)GetCurrentProcessId(), name);
    if (n <= 0 || (size_t)n >= size)
    {
        return -1;
    }
    return CreateDirectoryA(root, NULL) ? 0 : -1;
}

static inline int tmproot_remove_in(const char *base, const char *path, int top)
{
    WIN32_FIND_DATAA e;
    HANDLE h;
    char pattern[1400];
    char child[1400];
    int rc = 0;
    int n;

    if (top && (strncmp(path, base, strlen(base)) != 0 ||
                strncmp(path + strlen(base), TMPROOT_TAG, strlen(TMPROOT_TAG)) != 0 ||
                strstr(path, "..") != NULL))
    {
        return -1;
    }
    n = snprintf(pattern, sizeof pattern, "%s/*", path);
    if (n <= 0 || (size_t)n >= sizeof pattern)
    {
        return -1;
    }
    h = FindFirstFileA(pattern, &e);
    if (h == INVALID_HANDLE_VALUE)
    {
        return -1;
    }
    do
    {
        if (strcmp(e.cFileName, ".") == 0 || strcmp(e.cFileName, "..") == 0)
        {
            continue;
        }
        n = snprintf(child, sizeof child, "%s/%s", path, e.cFileName);
        if (n <= 0 || (size_t)n >= sizeof child)
        {
            rc = -1;
            continue;
        }
        if ((e.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
        {
            if ((e.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            {
                rc |= RemoveDirectoryA(child) ? 0 : -1; /* the link itself, not its target */
            }
            else
            {
                rc |= tmproot_remove_in(base, child, 0);
            }
        }
        else if (!DeleteFileA(child))
        {
            rc = -1;
        }
    } while (FindNextFileA(h, &e));
    FindClose(h);
    return rc | (RemoveDirectoryA(path) ? 0 : -1);
}

static inline int tmproot_remove(const char *base, const char *path)
{
    return tmproot_remove_in(base, path, 1);
}

#endif /* _WIN32 */

/* Copies the user file `from` into `root` as USERS.JSON (directory and user index of each
 * user for 143B, page quota and used pages for 221B and CREATE-FILE, ndmonlib BUGS.md M23).
 * 0 on success. */
#include <stdio.h>
/* Copies the file `from` into `root` under the name `name`. 0 on success. */
static inline int tmproot_file_from(const char *from, const char *root, const char *name)
{
    char to[1400];
    char buf[4096];
    size_t n;
    int rc = 0;
    FILE *in;
    FILE *out;

    n = (size_t)snprintf(to, sizeof to, "%s/%s", root, name);
    if (n == 0 || n >= sizeof to)
    {
        return -1;
    }
    in = fopen(from, "rb");
    out = fopen(to, "wb");
    if (in == NULL || out == NULL)
    {
        rc = -1;
    }
    while (rc == 0 && (n = fread(buf, 1, sizeof buf, in)) > 0)
    {
        if (fwrite(buf, 1, n, out) != n)
        {
            rc = -1;
        }
    }
    if (in != NULL)
    {
        fclose(in);
    }
    if (out != NULL && fclose(out) != 0)
    {
        rc = -1;
    }
    return rc;
}

static inline int tmproot_users_from(const char *from, const char *root)
{
    return tmproot_file_from(from, root, "USERS.JSON");
}

/* The logical-device start values of the SINTRAN roots nd-lang makes, tools/sintran-devices.json
 * (path from the build: SINTRAN_DEVICES_JSON, the top CMakeLists.txt), into `root` as
 * DEVICES.JSON, the file ndmonlib reads a terminal's type from (ndmonlib
 * include/ndmon/mon_device_records.h, MON_DEVICES_FILE). The oracle scripts copy the same file,
 * so a program run by a test sees the terminal type the real program saw. 0 on success. */
static inline int tmproot_devices(const char *root)
{
    return tmproot_file_from(SINTRAN_DEVICES_JSON, root, "DEVICES.JSON");
}

/* The user file of the SINTRAN roots nd-lang makes, tools/sintran-users.json (its path comes
 * from the build: SINTRAN_USERS_JSON, the top CMakeLists.txt), into `root`. 0 on success. */
static inline int tmproot_users(const char *root)
{
    return tmproot_users_from(SINTRAN_USERS_JSON, root);
}

#endif /* TMPROOT_H */
