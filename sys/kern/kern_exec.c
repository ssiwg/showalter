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

#define STACK_ALIGN     16U
#define BANG_MAXDEPTH   4
#define BANG_MAXLINE    128

#ifndef MAXPATH
#define MAXPATH         128
#endif

extern int bang_check_vnode(struct vnode *vp);
extern int bang_parse_vnode(struct vnode *vp, char *interp, int interp_sz,
    char *arg, int arg_sz);

/*
 * Implementation of the execve() / exec() system call logic.
 */
int
kexecve(char *path, char **argv, char **envp)
{
        struct vnode *vp;
        struct proc *p;
        pagetable_t pagetable, oldpagetable;
        uint64 argc, sz, sz1, entry, sp, stackbase, oldsz;
        uint64 ustack[MAXARG];
        char cur_path[MAXPATH];
        char interp[BANG_MAXLINE];
        char bang_arg[BANG_MAXLINE];
        char *bang_argv[MAXARG + 3];
        char **use_argv;
        char *s, *last;
        int depth, chk, src_i, dst_i;

        (void)envp;

        vp = NULL;
        pagetable = NULL;
        sz = 0;
        entry = 0;
        p = myproc();
        if (p == NULL || path == NULL || argv == NULL)
                return (-1);

        /* Open the executable file via VFS. */
        if (vfs_lookup_path(path, 0, 0, &vp) < 0 || vp == NULL)
                return (-1);

        if (vp->v_type != VREG)
                goto bad;

        safestrcpy(cur_path, path, sizeof(cur_path));
        use_argv = argv;

        /* Resolve #! interpreter scripts up to BANG_MAXDEPTH levels. */
        for (depth = 0; depth < BANG_MAXDEPTH; depth++) {
                chk = bang_check_vnode(vp);
                if (chk < 0)
                        goto bad;
                if (chk == 0)
                        break;

                if (bang_parse_vnode(vp, interp, sizeof(interp),
                    bang_arg, sizeof(bang_arg)) < 0)
                        goto bad;

                vrele(vp);
                vp = NULL;

                dst_i = 0;
                bang_argv[dst_i++] = interp;
                if (bang_arg[0] != '\0') {
                        if (dst_i >= MAXARG)
                                goto bad;
                        bang_argv[dst_i++] = bang_arg;
                }
                if (dst_i >= MAXARG)
                        goto bad;
                bang_argv[dst_i++] = path;

                src_i = (use_argv[0] != NULL) ? 1 : 0;
                while (use_argv[src_i] != NULL) {
                        if (dst_i >= MAXARG)
                                goto bad;
                        bang_argv[dst_i++] = use_argv[src_i++];
                }
                bang_argv[dst_i] = NULL;
                use_argv = bang_argv;

                safestrcpy(cur_path, interp, sizeof(cur_path));
                if (vfs_lookup_path(cur_path, 0, 0, &vp) < 0 || vp == NULL)
                        return (-1);
                if (vp->v_type != VREG)
                        goto bad;
        }

        if (depth == BANG_MAXDEPTH && bang_check_vnode(vp) == 1)
                goto bad;

        pagetable = proc_pagetable(p);
        if (pagetable == NULL)
                goto bad;

        /* Load executable image via registered binary format handler. */
        if (binformt_load_exec(vp, p, pagetable, &sz, &entry) < 0)
                goto bad;

        vrele(vp);
        vp = NULL;

        oldsz = p->sz;

        /*
         * Allocate user stack pages above the image, with an unmapped
         * guard page directly below the stack.
         */
        sz = PGROUNDUP(sz);
        sz1 = uvmalloc(pagetable, sz, sz + (USERSTACK + 1) * PGSIZE, UPERM_W);
        if (sz1 == 0)
                goto bad;
        sz = sz1;
        uvmclear(pagetable, sz - (USERSTACK + 1) * PGSIZE);
        sp = sz;
        stackbase = sp - USERSTACK * PGSIZE;

        /* Copy argument strings into the new stack. */
        for (argc = 0; use_argv[argc] != NULL; argc++) {
                if (argc >= MAXARG)
                        goto bad;
                sp -= strlen(use_argv[argc]) + 1;
                sp -= sp % STACK_ALIGN;
                if (sp < stackbase)
                        goto bad;
                if (copyout(pagetable, sz, sp, use_argv[argc],
                    strlen(use_argv[argc]) + 1) < 0)
                        goto bad;
                ustack[argc] = sp;
        }
        ustack[argc] = 0;

        /* Push argv[] pointer array onto the stack. */
        sp -= (argc + 1) * sizeof(uint64);
        sp -= sp % STACK_ALIGN;
        if (sp < stackbase)
                goto bad;
        if (copyout(pagetable, sz, sp, (char *)ustack,
            (argc + 1) * sizeof(uint64)) < 0)
                goto bad;

        /* Save program name from the last path component. */
        for (last = s = cur_path; *s != '\0'; s++) {
                if (*s == '/')
                        last = s + 1;
        }
        safestrcpy(p->name, last, sizeof(p->name));

        /* Commit new address space, stack, and entry point to proc. */
        oldpagetable = p->pagetable;
        p->pagetable = pagetable;
        p->sz = sz;
        p->trapframe->a1 = sp;
        p->trapframe->epc = entry;
        p->trapframe->sp = sp;
        proc_freepagetable(oldpagetable, oldsz);

        return (argc);

bad:
        if (pagetable != NULL)
                proc_freepagetable(pagetable, sz);
        if (vp != NULL)
                vrele(vp);
        return (-1);
}

/*
 * Implementation of the exec() system call.
 */
int
kexec(char *path, char **argv)
{
        return (kexecve(path, argv, NULL));
}
