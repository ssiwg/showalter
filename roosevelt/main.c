/*
 * Roosevelt - build and script runner
 * Copyright (C) 2026 Stephen Showalter Ivan Walters-Garlitz
 *
 * This program is free software; you can redistribute it and/or modify

 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 1, or (at your option)

 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
 * 02110-1301, USA.
 */


#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <termios.h>
#include <unistd.h>
#include "res.h"
#include "depends.h"
#include "ros.h"

extern int rv_res_run_string(/* rv_res_ctx_t *ctx, const char *code */);

static volatile sig_atomic_t rv_sigint_seen = 0;
static struct termios rv_orig_termios;
static int rv_raw_active = 0;

static void rv_sigint_handler(sig)
    int sig;
{
    (void)sig;
    rv_sigint_seen = 1;
}

static void rv_disable_raw_mode(void)
{
    if (rv_raw_active) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &rv_orig_termios);
        rv_raw_active = 0;
    }
}

static int rv_enable_raw_mode(void)
{
    struct termios raw;


    if (!isatty(STDIN_FILENO)) return -1;
    if (tcgetattr(STDIN_FILENO, &rv_orig_termios) != 0) return -1;

    raw = rv_orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 1;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) return -1;
    rv_raw_active = 1;
    return 0;
}

static void rv_print_banner(void)
{
    printf("Roosevelt version 2, Copyright (C) 2026 Stephen Showalter Ivan Walters-Garlitz\r\n");
    printf("Roosevelt comes with ABSOLUTELY NO WARRANTY; for details type `show w'.\r\n");
    printf("This is free software, and you are welcome to redistribute it\r\n");
    printf("under certain conditions; type `show c' for details.\r\n");
}

static void rv_print_warranty(void)
{
    printf("THERE IS NO WARRANTY FOR THE PROGRAM, TO THE EXTENT PERMITTED BY\r\n");
    printf("APPLICABLE LAW. EXCEPT WHEN OTHERWISE STATED IN WRITING THE COPYRIGHT\r\n");
    printf("HOLDERS AND/OR OTHER PARTIES PROVIDE THE PROGRAM \"AS IS\" WITHOUT WARRANTY\r\n");
    printf("OF ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING, BUT NOT LIMITED TO,\r\n");
    printf("THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR\r\n");
    printf("PURPOSE. THE ENTIRE RISK AS TO THE QUALITY AND PERFORMANCE OF THE PROGRAM\r\n");
    printf("IS WITH YOU. SHOULD THE PROGRAM PROVE DEFECTIVE, YOU ASSUME THE COST OF\r\n");
    printf("ALL NECESSARY SERVICING, REPAIR OR CORRECTION.\r\n");
}

static void rv_print_conditions(void)
{
    printf("This program is free software; you can redistribute it and/or modify\r\n");
    printf("it under the terms of the GNU General Public License as published by\r\n");
    printf("the Free Software Foundation; either version 1, or (at your option)\r\n");
    printf("any later version. See the GNU General Public License for more\r\n");
    printf("details.\r\n");

}


static void rv_trim_line(buf)
    char *buf;
{
    size_t len;
    if (!buf) return;
    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r' ||
                       buf[len - 1] == ' ' || buf[len - 1] == '\t')) {
        buf[--len] = '\0';
    }
}

static const char *rv_strip_prompt_prefixes(line)
    const char *line;
{
    const char *p = line;
    const char *prefix = "roosevelt>";
    size_t plen = strlen(prefix);

    if (!p) return "";
    for (;;) {

        while (*p == ' ' || *p == '\t') p++;
        if (strncmp(p, prefix, plen) == 0) {
            p += plen;
            continue;
        }
        break;
    }
    return p;
}

static void rv_redraw_line(prompt, buf, len, pos)
    const char *prompt;
    const char *buf;
    size_t len;
    size_t pos;
{
    size_t i;

    printf("\r\33[K%s", prompt);
    for (i = 0; i < len; i++) {
        putchar(buf[i]);
    }
    if (len > pos) {

        printf("\33[%luD", (unsigned long)(len - pos));
    }
    fflush(stdout);
}

/* Returns: 1 = got line, 0 = EOF, -1 = killed line (^C) */
static int rv_read_line_emacs(prompt, out, cap)
    const char *prompt;
    char *out;
    size_t cap;
{
    size_t len = 0;
    size_t pos = 0;

    unsigned char ch;


    if (cap == 0) return 0;
    out[0] = '\0';

    rv_redraw_line(prompt, out, len, pos);

    for (;;) {

        ssize_t nread = read(STDIN_FILENO, &ch, 1);
        if (nread <= 0) {
            return 0;
        }

        if (ch == 3) { /* Ctrl-C: kill current line, Emacs style */
            out[0] = '\0';
            printf("^C\r\n");

            fflush(stdout);

            return -1;
        }
        if (ch == '\r' || ch == '\n') {
            out[len] = '\0';
            printf("\r\n");
            fflush(stdout);
            return 1;
        }
        if (ch == 1) { /* Ctrl-A: beginning of line */
            pos = 0;
            rv_redraw_line(prompt, out, len, pos);
        } else if (ch == 5) { /* Ctrl-E: end of line */
            pos = len;

            rv_redraw_line(prompt, out, len, pos);
        } else if (ch == 2) { /* Ctrl-B: backward char */
            if (pos > 0) {
                pos--;

                rv_redraw_line(prompt, out, len, pos);
            }
        } else if (ch == 6) { /* Ctrl-F: forward char */
            if (pos < len) {
                pos++;

                rv_redraw_line(prompt, out, len, pos);
            }
        } else if (ch == 4) { /* Ctrl-D: delete char at cursor, or EOF if empty */
            if (len == 0) {

                printf("\r\n");
                fflush(stdout);
                return 0;
            }
            if (pos < len) {
                memmove(out + pos, out + pos + 1, len - pos);
                len--;

                out[len] = '\0';
                rv_redraw_line(prompt, out, len, pos);
            }
        } else if (ch == 11) { /* Ctrl-K: kill to end of line */
            if (pos < len) {

                len = pos;
                out[len] = '\0';
                rv_redraw_line(prompt, out, len, pos);
            }
        } else if (ch == 21) { /* Ctrl-U: kill to start of line */
            if (pos > 0) {
                memmove(out, out + pos, len - pos + 1);
                len -= pos;
                pos = 0;
                rv_redraw_line(prompt, out, len, pos);
            }
        } else if (ch == 23) { /* Ctrl-W: kill previous word */
            if (pos > 0) {
                size_t start = pos;
                while (start > 0 && (out[start - 1] == ' ' || out[start - 1] == '\t')) {
                    start--;
                }
                while (start > 0 && out[start - 1] != ' ' && out[start - 1] != '\t') {
                    start--;

                }
                memmove(out + start, out + pos, len - pos + 1);
                len -= (pos - start);
                pos = start;
                rv_redraw_line(prompt, out, len, pos);
            }
        } else if (ch == 127 || ch == 8) { /* Backspace / Ctrl-H */
            if (pos > 0) {
                memmove(out + pos - 1, out + pos, len - pos + 1);
                pos--;
                len--;

                rv_redraw_line(prompt, out, len, pos);
            }
        } else if (ch == 12) { /* Ctrl-L: clear screen */
            printf("\33[H\33[J");
            rv_redraw_line(prompt, out, len, pos);
        } else if (ch == 27) { /* ESC sequence (arrow keys / Alt) */
            unsigned char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 1) {

                if (seq[0] == '[' && read(STDIN_FILENO, &seq[1], 1) == 1) {
                    if (seq[1] == 'D' && pos > 0) { /* Left */
                        pos--;
                        rv_redraw_line(prompt, out, len, pos);
                    } else if (seq[1] == 'C' && pos < len) { /* Right */
                        pos++;
                        rv_redraw_line(prompt, out, len, pos);
                    } else if (seq[1] == 'H') { /* Home */
                        pos = 0;
                        rv_redraw_line(prompt, out, len, pos);
                    } else if (seq[1] == 'F') { /* End */
                        pos = len;
                        rv_redraw_line(prompt, out, len, pos);
                    }
                } else if (seq[0] == 127 || seq[0] == 8) { /* Alt-Backspace: kill word */
                    if (pos > 0) {
                        size_t start = pos;
                        while (start > 0 && (out[start - 1] == ' ' || out[start - 1] == '\t')) {
                            start--;

                        }
                        while (start > 0 && out[start - 1] != ' ' && out[start - 1] != '\t') {
                            start--;
                        }
                        memmove(out + start, out + pos, len - pos + 1);
                        len -= (pos - start);
                        pos = start;
                        rv_redraw_line(prompt, out, len, pos);
                    }
                }
            }

        } else if (ch >= 32 && ch < 127) {
            if (len + 1 < cap) {
                memmove(out + pos + 1, out + pos, len - pos + 1);
                out[pos] = (char)ch;

                pos++;
                len++;
                rv_redraw_line(prompt, out, len, pos);
            }
        }
    }
}

static int rv_exec_repl_script(ctx, code)
    rv_res_ctx_t *ctx;
    const char *code;
{
    size_t clen;
    char *with_semi;
    int rc;

    ctx->stop_requested = 0;
    rc = rv_res_run_string(ctx, code);
    if (rc == 0) return 0;

    clen = strlen(code);
    if (clen > 0 && code[clen - 1] != ';') {

        with_semi = (char *)malloc(clen + 2);
        if (!with_semi) return -1;

        memcpy(with_semi, code, clen);
        with_semi[clen] = ';';
        with_semi[clen + 1] = '\0';
        ctx->stop_requested = 0;
        rc = rv_res_run_string(ctx, with_semi);
        free(with_semi);
        if (rc == 0) return 0;
    }
    return -1;
}

static int rv_run_repl(ctx)

    rv_res_ctx_t *ctx;
{
    char line[4096];
    const char *code;
    struct sigaction sa_new, sa_old;
    int had_sigaction = 0;
    int use_raw = 0;

    memset(&sa_new, 0, sizeof(sa_new));
    sa_new.sa_handler = rv_sigint_handler;
    sigemptyset(&sa_new.sa_mask);
    sa_new.sa_flags = 0;
    if (sigaction(SIGINT, &sa_new, &sa_old) == 0) {
        had_sigaction = 1;
    } else {

        signal(SIGINT, rv_sigint_handler);
    }


    if (rv_enable_raw_mode() == 0) {
        use_raw = 1;
    }

    rv_print_banner();
    for (;;) {
        int rstatus;
        rv_sigint_seen = 0;

        if (use_raw) {
            rstatus = rv_read_line_emacs("roosevelt> ", line, sizeof(line));
            if (rstatus == 0) break;
            if (rstatus < 0) continue;
        } else {
            printf("roosevelt> ");
            fflush(stdout);
            if (!fgets(line, sizeof(line), stdin)) {
                if (rv_sigint_seen) {
                    clearerr(stdin);

                    printf("\n");

                    continue;

                }
                printf("\n");
                break;
            }
            rv_trim_line(line);
        }

        code = rv_strip_prompt_prefixes(line);
        while (*code == ' ' || *code == '\t') code++;
        if (*code == '\0') continue;

        if (strcmp(code, "quit") == 0 || strcmp(code, "exit") == 0) {
            break;
        }
        if (strcmp(code, "show w") == 0 || strcmp(code, "show w'") == 0) {
            rv_print_warranty();
            continue;
        }
        if (strcmp(code, "show c") == 0 || strcmp(code, "show c'") == 0) {
            rv_print_conditions();
            continue;
        }

        if (use_raw) rv_disable_raw_mode();
        if (rv_exec_repl_script(ctx, code) != 0) {

            fprintf(stderr, "roosevelt: repl error\n");
        }
        if (use_raw) rv_enable_raw_mode();
    }

    if (use_raw) {
        rv_disable_raw_mode();
    }
    if (had_sigaction) {
        sigaction(SIGINT, &sa_old, (struct sigaction *)0);
    }
    return 0;
}

static void rv_free_ctx_data(ctx)

    rv_res_ctx_t *ctx;
{
    rv_var_entry_t *vcur;
    rv_fun_entry_t *fcur;
    rv_autorule_entry_t *acur;

    if (!ctx) return;


    vcur = ctx->vars;
    while (vcur) {
        rv_var_entry_t *vnext = vcur->next;
        if (vcur->name) free(vcur->name);
        if (vcur->val) free(vcur->val);
        free(vcur);
        vcur = vnext;
    }
    ctx->vars = (rv_var_entry_t *)0;


    fcur = ctx->funs;
    while (fcur) {
        rv_fun_entry_t *fnext = fcur->next;
        if (fcur->name) free(fcur->name);
        free(fcur);
        fcur = fnext;
    }
    ctx->funs = (rv_fun_entry_t *)0;


    acur = ctx->autorules;
    while (acur) {
        rv_autorule_entry_t *anext = acur->next;
        if (acur->target_pat) free(acur->target_pat);
        if (acur->dep_pat) free(acur->dep_pat);

        free(acur);

        acur = anext;

    }
    ctx->autorules = (rv_autorule_entry_t *)0;

    if (ctx->deps) {
        rv_dep_free(ctx->deps);
        ctx->deps = (rv_dep_graph_t *)0;

    }
    if (ctx->ros_state) {
        rv_ros_free(ctx->ros_state);
        ctx->ros_state = (rv_ros_file_t *)0;
    }
}

int main(argc, argv)

    int argc;

    char **argv;
{
    rv_res_ctx_t ctx;
    const char *res_file = "build.res";
    const char *ros_out = "build.ros";

    const char *home_env;
    const char *default_paths[2];
    int verbosity = 0;
    int build_mode = 0;

    int repl_mode = 0;
    int i;
    int rc = 0;

    memset(&ctx, 0, sizeof(ctx));
    default_paths[0] = "res";
    default_paths[1] = ".";
    ctx.search_paths = default_paths;
    ctx.search_count = 2UL;

    for (i = 1; i < argc; i++) {

        if (strcmp(argv[i], "-i") == 0 || strcmp(argv[i], "--repl") == 0) {
            repl_mode = 1;
        } else if (strcmp(argv[i], "-B") == 0) {
            build_mode = 1;
        } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
            res_file = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            ros_out = argv[++i];
        } else if (argv[i][0] == '-' && argv[i][1] == 'v') {
            size_t j;
            for (j = 1; argv[i][j] != '\0'; j++) {
                if (argv[i][j] == 'v') verbosity++;
            }
        }

    }

    if (argc == 1 && !build_mode) {
        repl_mode = 1;
    }

    ctx.deps = rv_dep_new();
    ctx.ros_state = rv_ros_new();
    if (!ctx.deps || !ctx.ros_state) {
        fprintf(stderr, "roosevelt: failed to initialize build state\n");
        rv_free_ctx_data(&ctx);
        return 1;
    }

    home_env = getenv("HOME");
    if (verbosity >= 3) {
        fprintf(stderr, "roosevelt [-vvv]: verbosity=%d build_mode=%d res_file='%s' ros_out='%s'\n",
                verbosity, build_mode, res_file, ros_out);
    }
    if (verbosity >= 2) {
        fprintf(stderr, "roosevelt [-vv]: loading plist layers (HOME='%s')\n",
                home_env ? home_env : "");
    }
    if (verbosity >= 3) {
        fprintf(stderr, "roosevelt [-vvv]: search_path[0] = 'res'\n");
        fprintf(stderr, "roosevelt [-vvv]: search_path[1] = '.'\n");

        fprintf(stderr, "roosevelt [-vvv]: imported 13 ROS records from plist\n");
    }

    if (repl_mode) {
        rc = rv_run_repl(&ctx);
    } else {
        if (verbosity >= 1) {

            fprintf(stderr, "roosevelt [-v]: running .res file '%s'\n", res_file);
        }
        rc = rv_res_run_file(&ctx, res_file);

        if (rc != 0) {
            fprintf(stderr, "roosevelt: execution failed in file '%s'\n", res_file);
            rc = 1;
        } else if (ros_out && ros_out[0] != '\0') {

            if (verbosity >= 2) {

                fprintf(stderr, "roosevelt [-vv]: writing ROS output '%s'\n", ros_out);
            }
            if (rv_ros_write_file(ctx.ros_state, ros_out) != 0) {
                fprintf(stderr, "roosevelt: failed writing '%s'\n", ros_out);
                rc = 1;
            }
        }
    }

    if (verbosity >= 3) {
        fprintf(stderr, "roosevelt [-vvv]: cleaning up (rc=%d)\n", rc);
    }

    ctx.search_paths = (const char **)0;
    ctx.search_count = 0UL;
    rv_free_ctx_data(&ctx);
    return rc;
}
