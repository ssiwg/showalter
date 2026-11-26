/*- copyrights; */

#include <sys/types.h>
#include <sys/param.h>
#include <sys/machdep.h>
#include <sys/memlayout.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/proc.h>
#include <sys/defs.h>
#include <sys/vfs.h>
#include <sys/binformt.h>

#define BANG_MAXLINE    128

static int
bang_is_space(char c)
{
        return (c == ' ' || c == '\t' || c == '\r');
}

/*
 * Check if vp starts with "#!".
 * Returns 1 if matched, 0 if not a shebang file, -1 on read error.
 */
int
bang_check_vnode(struct vnode *vp)
{
        char magic[2];

        if (vp == NULL)
                return (-1);
        if (VOP_READ(vp, 0, (uint64)magic, 0, sizeof(magic)) !=
            (int)sizeof(magic))
                return (-1);
        if (magic[0] == '#' && magic[1] == '!')
                return (1);
        return (0);
}

/*
 * Parse "#! interpreter [optional_single_arg]\n" from vp.
 * Returns 0 on success, -1 if malformed or missing interpreter.
 */
int
bang_parse_vnode(struct vnode *vp, char *interp, int interp_sz,
    char *arg, int arg_sz)
{
        char line[BANG_MAXLINE];
        int n, i, j;

        if (vp == NULL || interp == NULL || interp_sz <= 1)
                return (-1);
        interp[0] = '\0';
        if (arg != NULL && arg_sz > 0)
                arg[0] = '\0';

        n = VOP_READ(vp, 0, (uint64)line, 0, sizeof(line) - 1);
        if (n < 2 || line[0] != '#' || line[1] != '!')
                return (-1);
        line[n] = '\0';

        i = 2;
        while (i < n && line[i] != '\n' && bang_is_space(line[i]))
                i++;

        j = 0;
        while (i < n && line[i] != '\n' && !bang_is_space(line[i])) {
                if (j < interp_sz - 1)
                        interp[j++] = line[i];
                i++;
        }
        interp[j] = '\0';
        if (j == 0)
                return (-1);

        if (arg != NULL && arg_sz > 1) {
                while (i < n && line[i] != '\n' && bang_is_space(line[i]))
                        i++;
                j = 0;
                while (i < n && line[i] != '\n' && !bang_is_space(line[i])) {
                        if (j < arg_sz - 1)
                                arg[j++] = line[i];
                        i++;
                }
                arg[j] = '\0';
        }

        return (0);
}
