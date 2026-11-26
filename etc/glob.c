/*
 * usage: /etc/glob <command> [args...]
 */

#include <sys/types.h>
#include <glob.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_ARGS 256

static char *out_argv[MAX_ARGS];
static int out_argc = 0;

static void
push_arg(const char *s)
{
        char *copy;

        if (out_argc >= MAX_ARGS - 1)
                return;
        copy = malloc(strlen(s) + 1);
        if (!copy)
                return;
        strcpy(copy, s);
        out_argv[out_argc++] = copy;
}

static void
expand_arg(const char *arg)
{
        glob_t g;
        int rc;

        memset(&g, 0, sizeof(g));
        rc = glob(arg, GLOB_NOCHECK, NULL, &g);
        if (rc == 0 && g.gl_pathc > 0) {
                for (size_t i = 0; i < g.gl_pathc; i++)
                        push_arg(g.gl_pathv[i]);
        } else {
                push_arg(arg);
        }
        globfree(&g);
}

int
main(int argc, char *argv[])
{
        int i;

        if (argc < 2) {
                printf("usage: glob command [args...]\n");
                exit(1);
        }

        for (i = 1; i < argc; i++)
                expand_arg(argv[i]);
        out_argv[out_argc] = NULL;

        exec(out_argv[0], out_argv);
        printf("glob: cannot exec %s\n", out_argv[0]);
        exit(1);
}
