/*
 * main.c - the planc-lint program: runs planc_lint_run (planc_lint.c) and prints what
 * it gives.
 */
#include "lint.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    sbuf out, err;
    int  status;

    sbuf_init(&out);
    sbuf_init(&err);
    status = planc_lint_run(argc, argv, &out, &err);
    fwrite(out.data, 1, out.len, stdout);
    fwrite(err.data, 1, err.len, stderr);
    if (fflush(stdout) != 0 && status == 0)
        status = 2;                 /* the output could not be written */
    sbuf_free(&out);
    sbuf_free(&err);
    return status;
}
