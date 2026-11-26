#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

struct sig_map {
        int         signo;
        const char *short_name;
};

static const struct sig_map sig_maps[] = {
#ifdef SIGHUP
        { SIGHUP,  "HUP" },
#endif
#ifdef SIGINT
        { SIGINT,  "INT" },
#endif
#ifdef SIGQUIT
        { SIGQUIT, "QUIT" },
#endif
#ifdef SIGILL
        { SIGILL,  "ILL" },
#endif
#ifdef SIGTRAP
        { SIGTRAP, "TRAP" },
#endif
#ifdef SIGABRT
        { SIGABRT, "ABRT" },
#endif
#ifdef SIGBUS
        { SIGBUS,  "BUS" },
#endif
#ifdef SIGFPE
        { SIGFPE,  "FPE" },
#endif
#ifdef SIGKILL
        { SIGKILL, "KILL" },
#endif
#ifdef SIGUSR1
        { SIGUSR1, "USR1" },
#endif
#ifdef SIGSEGV
        { SIGSEGV, "SEGV" },
#endif
#ifdef SIGUSR2
        { SIGUSR2, "USR2" },
#endif
#ifdef SIGPIPE
        { SIGPIPE, "PIPE" },
#endif
#ifdef SIGALRM
        { SIGALRM, "ALRM" },
#endif
#ifdef SIGTERM
        { SIGTERM, "TERM" },
#endif
#ifdef SIGCHLD
        { SIGCHLD, "CHLD" },
#endif
#ifdef SIGCONT
        { SIGCONT, "CONT" },
#endif
#ifdef SIGSTOP
        { SIGSTOP, "STOP" },
#endif
#ifdef SIGTSTP
        { SIGTSTP, "TSTP" },
#endif
#ifdef SIGTTIN
        { SIGTTIN, "TTIN" },
#endif
#ifdef SIGTTOU
        { SIGTTOU, "TTOU" },
#endif
};

int
sigfillset(sigset_t *set)
{
        unsigned char *bytes;
        size_t i;

        if (set == NULL) {
                errno = EINVAL;
                return -1;
        }

        bytes = (unsigned char *)set;
        for (i = 0; i < sizeof(*set); i++)
                bytes[i] = 0xffu;

        return 0;
}

int
siginterrupt(int sig, int flag)
{
        struct sigaction act, oact;

        if (sigaction(sig, NULL, &oact) < 0)
                return -1;

        act = oact;
#ifdef SA_RESTART
        if (flag)
                act.sa_flags &= ~SA_RESTART;
        else
                act.sa_flags |= SA_RESTART;
#else
        (void)flag;
#endif

        return sigaction(sig, &act, NULL);
}

const char *
signalname(int signo)
{
        size_t i;

        for (i = 0; i < sizeof(sig_maps) / sizeof(sig_maps[0]); i++) {
                if (sig_maps[i].signo == signo)
                        return sig_maps[i].short_name;
        }
        return NULL;
}

int
signalnumber(const char *name)
{
        const char *p = name;
        size_t i;

        if (name == NULL || name[0] == '\0')
                return -1;

        if (p[0] == 'S' && p[1] == 'I' && p[2] == 'G')
                p += 3;

        for (i = 0; i < sizeof(sig_maps) / sizeof(sig_maps[0]); i++) {
                if (strcmp(sig_maps[i].short_name, p) == 0)
                        return sig_maps[i].signo;
        }
        return -1;
}

static int
bltin_write_all(int fd, const void *buf, size_t len)
{
        const char *p = buf;
        size_t off = 0;

        while (off < len) {
                ssize_t n = write(fd, p + off, len - off);
                if (n < 0) {
                        if (errno == EINTR)
                                continue;
                        return -1;
                }
                if (n == 0)
                        return -1;
                off += (size_t)n;
        }
        return 0;
}

static int
bltin_write_escaped(int fd, const char *s)
{
        for (size_t i = 0; s[i] != '\0'; i++) {
                if (s[i] != '\\') {
                        if (bltin_write_all(fd, &s[i], 1) < 0)
                                return -1;
                        continue;
                }
                i++;
                if (s[i] == '\0')
                        return bltin_write_all(fd, "\\", 1);
                switch (s[i]) {
                case 'a':  if (bltin_write_all(fd, "\a", 1) < 0) return -1; break;
                case 'b':  if (bltin_write_all(fd, "\b", 1) < 0) return -1; break;
                case 'c':  return 1;
                case 'e':  if (bltin_write_all(fd, "\x1b", 1) < 0) return -1; break;
                case 'f':  if (bltin_write_all(fd, "\f", 1) < 0) return -1; break;
                case 'n':  if (bltin_write_all(fd, "\n", 1) < 0) return -1; break;
                case 'r':  if (bltin_write_all(fd, "\r", 1) < 0) return -1; break;
                case 't':  if (bltin_write_all(fd, "\t", 1) < 0) return -1; break;
                case 'v':  if (bltin_write_all(fd, "\v", 1) < 0) return -1; break;
                case '\\': if (bltin_write_all(fd, "\\", 1) < 0) return -1; break;
                default:
                        if (bltin_write_all(fd, "\\", 1) < 0 || bltin_write_all(fd, &s[i], 1) < 0)
                                return -1;
                        break;
                }
        }
        return 0;
}

int
echocmd(int argc, char **argv)
{
        int i = 1;
        int no_newline = 0;
        int escape = 1;

        while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
                int valid_opt = 1;
                for (size_t j = 1; argv[i][j] != '\0'; j++) {
                        if (argv[i][j] == 'n')
                                no_newline = 1;
                        else if (argv[i][j] == 'e')
                                escape = 1;
                        else if (argv[i][j] == 'E')
                                escape = 0;
                        else {
                                valid_opt = 0;
                                break;
                        }
                }
                if (!valid_opt)
                        break;
                i++;
        }

        int first = 1;
        for (; i < argc; i++) {
                if (!first && bltin_write_all(1, " ", 1) < 0)
                        return 1;
                first = 0;

                if (escape) {
                        int r = bltin_write_escaped(1, argv[i]);
                        if (r < 0)
                                return 1;
                        if (r > 0)
                                return 0;
                } else {
                        if (bltin_write_all(1, argv[i], strlen(argv[i])) < 0)
                                return 1;
                }
        }

        if (!no_newline && bltin_write_all(1, "\n", 1) < 0)
                return 1;

        return 0;
}

static int
bltin_parse_sig(const char *spec, int *out_sig)
{
        char *end = NULL;
        long val;
        int snum;

        if (spec == NULL || spec[0] == '\0')
                return -1;

        if (spec[0] >= '0' && spec[0] <= '9') {
                errno = 0;
                val = strtol(spec, &end, 10);
                if (errno != 0 || end == spec || *end != '\0' || val <= 0 || val > 64)
                        return -1;
                *out_sig = (int)val;
                return 0;
        }

        snum = signalnumber(spec);
        if (snum <= 0)
                return -1;
        *out_sig = snum;
        return 0;
}

int
killcmd(int argc, char **argv)
{
        int i = 1;
        int sig = SIGTERM;
        int status = 0;

        if (i < argc && strcmp(argv[i], "-l") == 0) {
                static const char list[] =
                    "HUP INT QUIT ILL TRAP ABRT BUS FPE KILL USR1 SEGV USR2 PIPE ALRM TERM CHLD CONT STOP TSTP TTIN TTOU\n";
                return (bltin_write_all(1, list, sizeof(list) - 1) < 0) ? 1 : 0;
        }

        if (i < argc && argv[i][0] == '-' && strcmp(argv[i], "--") != 0) {
                if (bltin_parse_sig(argv[i] + 1, &sig) < 0) {
                        static const char msg[] = "kill: invalid signal\n";
                        bltin_write_all(2, msg, sizeof(msg) - 1);
                        return 1;
                }
                i++;
        } else if (i < argc && strcmp(argv[i], "--") == 0) {
                i++;
        }

        if (i >= argc) {
                static const char msg[] = "kill: missing pid\n";
                bltin_write_all(2, msg, sizeof(msg) - 1);
                return 1;
        }

        for (; i < argc; i++) {
                char *end = NULL;
                long pid;

                errno = 0;
                pid = strtol(argv[i], &end, 10);
                if (errno != 0 || end == argv[i] || *end != '\0') {
                        status = 1;
                        continue;
                }
                if (kill((pid_t)pid, sig) < 0)
                        status = 1;
        }

        return status;
}

int
printfcmd(int argc, char **argv)
{
        const char *fmt;
        int argi = 2;

        if (argc < 2)
                return 1;

        fmt = argv[1];
        for (const char *p = fmt; *p != '\0'; p++) {
                if (*p == '\\') {
                        p++;
                        if (*p == '\0')
                                return bltin_write_all(1, "\\", 1) < 0 ? 1 : 0;
                        switch (*p) {
                        case 'a':  if (bltin_write_all(1, "\a", 1) < 0) return 1; break;
                        case 'b':  if (bltin_write_all(1, "\b", 1) < 0) return 1; break;
                        case 'c':  return 0;
                        case 'e':  if (bltin_write_all(1, "\x1b", 1) < 0) return 1; break;
                        case 'f':  if (bltin_write_all(1, "\f", 1) < 0) return 1; break;
                        case 'n':  if (bltin_write_all(1, "\n", 1) < 0) return 1; break;
                        case 'r':  if (bltin_write_all(1, "\r", 1) < 0) return 1; break;
                        case 't':  if (bltin_write_all(1, "\t", 1) < 0) return 1; break;
                        case 'v':  if (bltin_write_all(1, "\v", 1) < 0) return 1; break;
                        case '\\': if (bltin_write_all(1, "\\", 1) < 0) return 1; break;
                        default:
                                if (bltin_write_all(1, "\\", 1) < 0 || bltin_write_all(1, p, 1) < 0)
                                        return 1;
                                break;
                        }
                        continue;
                }

                if (*p == '%') {
                        p++;
                        if (*p == '\0')
                                return bltin_write_all(1, "%", 1) < 0 ? 1 : 0;
                        if (*p == '%') {
                                if (bltin_write_all(1, "%", 1) < 0)
                                        return 1;
                        } else if (*p == 's') {
                                const char *s = (argi < argc) ? argv[argi++] : "";
                                if (bltin_write_all(1, s, strlen(s)) < 0)
                                        return 1;
                        } else if (*p == 'd' || *p == 'i') {
                                char buf[32];
                                long v = (argi < argc) ? strtol(argv[argi++], NULL, 10) : 0;
                                int n = snprintf(buf, sizeof(buf), "%ld", v);
                                if (n > 0 && bltin_write_all(1, buf, (size_t)n) < 0)
                                        return 1;
                        } else if (*p == 'u') {
                                char buf[32];
                                unsigned long v = (argi < argc) ? strtoul(argv[argi++], NULL, 10) : 0;
                                int n = snprintf(buf, sizeof(buf), "%lu", v);
                                if (n > 0 && bltin_write_all(1, buf, (size_t)n) < 0)
                                        return 1;
                        } else if (*p == 'x') {
                                char buf[32];
                                unsigned long v = (argi < argc) ? strtoul(argv[argi++], NULL, 10) : 0;
                                int n = snprintf(buf, sizeof(buf), "%lx", v);
                                if (n > 0 && bltin_write_all(1, buf, (size_t)n) < 0)
                                        return 1;
                        } else if (*p == 'c') {
                                char ch = (argi < argc && argv[argi][0] != '\0') ? argv[argi++][0] : '\0';
                                if (bltin_write_all(1, &ch, 1) < 0)
                                        return 1;
                        } else {
                                if (bltin_write_all(1, "%", 1) < 0 || bltin_write_all(1, p, 1) < 0)
                                        return 1;
                        }
                        continue;
                }

                if (bltin_write_all(1, p, 1) < 0)
                        return 1;
        }

        return 0;
}

static int
bltin_eval_unary(const char *op, const char *arg, int *out)
{
        struct stat st;

        if (strcmp(op, "-z") == 0) {
                *out = (arg[0] == '\0');
                return 0;
        }
        if (strcmp(op, "-n") == 0) {
                *out = (arg[0] != '\0');
                return 0;
        }
        if (strcmp(op, "-e") == 0) {
                *out = (stat(arg, &st) == 0);
                return 0;
        }
        if (strcmp(op, "-f") == 0) {
                *out = (stat(arg, &st) == 0 && S_ISREG(st.st_mode));
                return 0;
        }
        if (strcmp(op, "-d") == 0) {
                *out = (stat(arg, &st) == 0 && S_ISDIR(st.st_mode));
                return 0;
        }
        if (strcmp(op, "-s") == 0) {
                *out = (stat(arg, &st) == 0 && st.st_size > 0);
                return 0;
        }
        return -1;
}

static int
bltin_eval_binary(const char *lhs, const char *op, const char *rhs, int *out)
{
        if (strcmp(op, "=") == 0 || strcmp(op, "==") == 0) {
                *out = (strcmp(lhs, rhs) == 0);
                return 0;
        }
        if (strcmp(op, "!=") == 0) {
                *out = (strcmp(lhs, rhs) != 0);
                return 0;
        }

        char *end1 = NULL, *end2 = NULL;
        errno = 0;
        long a = strtol(lhs, &end1, 10);
        if (errno != 0 || end1 == lhs || *end1 != '\0')
                return -1;

        errno = 0;
        long b = strtol(rhs, &end2, 10);
        if (errno != 0 || end2 == rhs || *end2 != '\0')
                return -1;

        if (strcmp(op, "-eq") == 0) { *out = (a == b); return 0; }
        if (strcmp(op, "-ne") == 0) { *out = (a != b); return 0; }
        if (strcmp(op, "-lt") == 0) { *out = (a < b);  return 0; }
        if (strcmp(op, "-le") == 0) { *out = (a <= b); return 0; }
        if (strcmp(op, "-gt") == 0) { *out = (a > b);  return 0; }
        if (strcmp(op, "-ge") == 0) { *out = (a >= b); return 0; }

        return -1;
}

int
testcmd(int argc, char **argv)
{
        int n = argc;
        int idx = 1;
        int negate = 0;
        int result = 0;

        if (n > 0 && strcmp(argv[0], "[") == 0) {
                if (n < 2 || strcmp(argv[n - 1], "]") != 0)
                        return 2;
                n--;
        }

        if (idx < n && strcmp(argv[idx], "!") == 0) {
                negate = 1;
                idx++;
        }

        int rem = n - idx;
        if (rem <= 0) {
                result = 0;
        } else if (rem == 1) {
                result = (argv[idx][0] != '\0');
        } else if (rem == 2) {
                if (bltin_eval_unary(argv[idx], argv[idx + 1], &result) < 0)
                        return 2;
        } else if (rem == 3) {
                if (bltin_eval_binary(argv[idx], argv[idx + 1], argv[idx + 2], &result) < 0)
                        return 2;
        } else {
                return 2;
        }

        if (negate)
                result = !result;

        return result ? 0 : 1;
}
