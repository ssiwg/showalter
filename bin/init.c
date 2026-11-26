/*
 * init: System III style initial user-level process using standard headers.
 * Opens /dev/console (invoking /dev/MAKEDEV or /etc/MAKEDEV if needed),
 * reads /etc/inittab (id:rstate:action:process), and drives sysinit,
 * bootwait, wait, once, and respawn actions across run states.
 */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>

#define INITTAB_PATH     "/etc/inittab"
#define CONSOLE_PATH     "/dev/console"
#define DEV_MAKEDEV_PATH "/dev/MAKEDEV"
#define ETC_MAKEDEV_PATH "/etc/MAKEDEV"
#define SHELL_PATH       "/bin/sh"
#define MAX_LINE         160
#define MAX_ARGS         12
#define MAX_TAB          24

struct tab_entry {
        char id[8];
        char rstates[12];
        char action[16];
        char cmd[MAX_LINE];
        pid_t pid;
        int done_once;
};

static struct tab_entry init_tab[MAX_TAB];
static int n_tab = 0;
static char cur_state = '2';
static int single_user = 0;
static int rescue_mode = 0;
static int verbose_mode = 0;

static int read_line(int fd, char *buf, int cap)
{
        int n = 0;
        char c;

        while(n < cap - 1) {
                ssize_t r = read(fd, &c, 1);
                if(r < 0)
                        return (-1);
                if(r == 0)
                        return (n > 0 ? 1 : 0);
                if(c == '\n')
                        break;
                if(c != '\r')
                        buf[n++] = c;
        }
        buf[n] = '\0';
        return (1);
}

static char *trim_ws(char *s)
{
        char *end;

        while(*s == ' ' || *s == '\t')
                s++;
        end = s + strlen(s);
        while(end > s && (end[-1] == ' ' || end[-1] == '\t'))
                end--;
        *end = '\0';
        return (s);
}

static int split_argv(char *s, char **argv, int max_args)
{
        int argc = 0;

        while(*s) {
                while(*s == ' ' || *s == '\t')
                        s++;
                if(!*s || argc >= max_args - 1)
                        break;
                argv[argc++] = s;
                while(*s && *s != ' ' && *s != '\t')
                        s++;
                if(*s)
                        *s++ = '\0';
        }
        argv[argc] = NULL;
        return (argc);
}

static int is_single_state(char st)
{
        return (st == 's' || st == 'S' || st == '1');
}

static int state_matches(const char *rstates, char st)
{
        if(!rstates || !*rstates)
                return (1);
        return (strchr(rstates, st) != NULL);
}

static void add_entry(const char *id, const char *rstates,
                      const char *action, const char *cmd)
{
        struct tab_entry *e;

        if(n_tab >= MAX_TAB)
                return;
        e = &init_tab[n_tab++];
        strncpy(e->id, id, sizeof(e->id) - 1);
        e->id[sizeof(e->id) - 1] = '\0';
        strncpy(e->rstates, rstates, sizeof(e->rstates) - 1);
        e->rstates[sizeof(e->rstates) - 1] = '\0';
        strncpy(e->action, action, sizeof(e->action) - 1);
        e->action[sizeof(e->action) - 1] = '\0';
        strncpy(e->cmd, cmd, sizeof(e->cmd) - 1);
        e->cmd[sizeof(e->cmd) - 1] = '\0';
        e->pid = -1;
        e->done_once = 0;
}

static void load_default_tab(void)
{
        add_entry("is", "2", "initdefault", "");
        add_entry("su", "S", "once", SHELL_PATH);
        add_entry("co", "23", "respawn", SHELL_PATH);
}

static void load_inittab(void)
{
        int fd;
        char buf[MAX_LINE];

        fd = open(INITTAB_PATH, O_RDONLY);
        if(fd < 0) {
                printf("INIT: Cannot open %s\n", INITTAB_PATH);
                load_default_tab();
                return;
        }

        while(read_line(fd, buf, sizeof(buf)) > 0) {
                char *hash = strchr(buf, '#');
                char *f1, *f2, *f3, *f4;

                if(hash)
                        *hash = '\0';
                f1 = trim_ws(buf);
                if(!*f1)
                        continue;

                f2 = strchr(f1, ':');
                if(!f2)
                        continue;
                *f2++ = '\0';

                f3 = strchr(f2, ':');
                if(!f3)
                        continue;
                *f3++ = '\0';

                f4 = strchr(f3, ':');
                if(!f4)
                        continue;
                *f4++ = '\0';

                add_entry(trim_ws(f1), trim_ws(f2),
                          trim_ws(f3), trim_ws(f4));
        }
        close(fd);
}

static pid_t start_cmd(const struct tab_entry *e)
{
        char work[MAX_LINE];
        char *argv[MAX_ARGS];
        pid_t pid;

        strncpy(work, e->cmd, sizeof(work) - 1);
        work[sizeof(work) - 1] = '\0';
        if(split_argv(work, argv, MAX_ARGS) <= 0)
                return (-1);

        if(verbose_mode)
                printf("INIT: starting id=\"%s\" command=\"%s\"\n",
                       e->id, e->cmd);

        pid = fork();
        if(pid < 0) {
                printf("INIT: cannot fork process for id=\"%s\"\n", e->id);
                exit(1);
        }
        if(pid == 0) {
                execv(argv[0], argv);
                printf("INIT: Command\n%s\n cannot execute\n", e->cmd);
                exit(1);
        }
        return (pid);
}

static void wait_for_pid(pid_t target)
{
        pid_t w;
        int i;

        for(;;) {
                w = wait(NULL);
                if(w == target)
                        return;
                if(w < 0) {
                        printf("INIT: wait error\n");
                        exit(1);
                }
                for(i = 0; i < n_tab; i++) {
                        if(init_tab[i].pid == w)
                                init_tab[i].pid = -1;
                }
        }
}

static void run_sync_action(const char *action, char st)
{
        int i;
        pid_t pid;

        for(i = 0; i < n_tab; i++) {
                struct tab_entry *e = &init_tab[i];
                if(strcmp(e->action, action) != 0)
                        continue;
                if(strcmp(action, "sysinit") != 0 &&
                   !state_matches(e->rstates, st))
                        continue;
                pid = start_cmd(e);
                if(pid > 0)
                        wait_for_pid(pid);
        }
}

static void run_once_and_respawn(char st)
{
        int i;

        for(i = 0; i < n_tab; i++) {
                struct tab_entry *e = &init_tab[i];
                if(!state_matches(e->rstates, st))
                        continue;
                if(strcmp(e->action, "once") == 0 && !e->done_once) {
                        e->done_once = 1;
                        e->pid = start_cmd(e);
                } else if(strcmp(e->action, "respawn") == 0 && e->pid < 0) {
                        e->pid = start_cmd(e);
                }
        }
}

static void select_init_state(void)
{
        int i;

        for(i = 0; i < n_tab; i++) {
                if(strcmp(init_tab[i].action, "initdefault") == 0 &&
                   init_tab[i].rstates[0]) {
                        cur_state = init_tab[i].rstates[0];
                        break;
                }
        }
        if(single_user)
                cur_state = 'S';
}

static void parse_flags(int argc, char *argv[])
{
        int i;

        for(i = 1; i < argc; i++) {
                if(strcmp(argv[i], "-r") == 0)
                        rescue_mode = 1;
                else if(strcmp(argv[i], "-s") == 0)
                        single_user = 1;
                else if(strcmp(argv[i], "-v") == 0)
                        verbose_mode = 1;
        }
}

static void run_rescue_shell(void)
{
        struct stat st;
        char *sh_argv[2];

        if(stat(SHELL_PATH, &st) < 0) {
                printf("INIT: PANIC: Cannot find %s\n", SHELL_PATH);
                exit(1);
        }
        sh_argv[0] = (char *) SHELL_PATH;
        sh_argv[1] = NULL;
        execv(SHELL_PATH, sh_argv);
        printf("INIT: Command\n%s\n cannot execute\n", SHELL_PATH);
        exit(1);
}

static int run_makedev_script(const char *path)
{
        struct stat st;
        char *argv[3];
        pid_t pid;

        if(stat(path, &st) < 0)
                return (-1);

        argv[0] = (char *) path;
        argv[1] = "console";
        argv[2] = NULL;

        pid = fork();
        if(pid < 0)
                return (-1);
        if(pid == 0) {
                execv(path, argv);
                exit(1);
        }
        while(wait(NULL) != pid)
                ;
        return (0);
}

static void bind_stdio_fd(int fd)
{
        if(fd < 0)
                return;
        if(fd != 0)
                dup2(fd, 0);
        if(fd != 1)
                dup2(fd, 1);
        if(fd != 2)
                dup2(fd, 2);
        if(fd > 2)
                close(fd);
}

static void open_console_stdio(void)
{
        int fd = open(CONSOLE_PATH, O_RDWR);

        if(fd < 0) {
                if(run_makedev_script(DEV_MAKEDEV_PATH) < 0)
                        run_makedev_script(ETC_MAKEDEV_PATH);
                fd = open(CONSOLE_PATH, O_RDWR);
        }
        bind_stdio_fd(fd);
}

int main(int argc, char *argv[])
{
        struct stat st;

        open_console_stdio();

        parse_flags(argc, argv);
        if(rescue_mode)
                run_rescue_shell();

        if(stat(SHELL_PATH, &st) < 0) {
                printf("INIT: PANIC: Cannot find %s\n", SHELL_PATH);
                exit(1);
        }

        load_inittab();
        select_init_state();

        if(is_single_state(cur_state))
                printf("INIT: SINGLE USER MODE\n");
        else if(verbose_mode)
                printf("INIT: ENTERING RUN LEVEL %c\n", cur_state);

        run_sync_action("sysinit", cur_state);
        run_sync_action("bootwait", cur_state);
        run_sync_action("wait", cur_state);

        if(is_single_state(cur_state)) {
                run_once_and_respawn(cur_state);
                for(;;) {
                        pid_t w = wait(NULL);
                        int i;
                        if(w < 0)
                                break;
                        for(i = 0; i < n_tab; i++) {
                                if(init_tab[i].pid == w)
                                        init_tab[i].pid = -1;
                        }
                        run_once_and_respawn(cur_state);
                }
                run_rescue_shell();
        }

        for(;;) {
                pid_t w;
                int i;

                run_once_and_respawn(cur_state);
                w = wait(NULL);
                if(w < 0) {
                        printf("INIT: wait error\n");
                        exit(1);
                }
                for(i = 0; i < n_tab; i++) {
                        if(init_tab[i].pid == w)
                                init_tab[i].pid = -1;
                }
        }

        return (0);
}
