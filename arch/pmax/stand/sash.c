/*
- sash.c - Standalone ksh88-style shell for arch/pmax/stand preboot.
 */

#include <sys/types.h>
#include <hal.h>

#include <stdint.h>
#include "sash_parse.h"

extern void prom_putc(char c);
extern void prom_puts(const char *s);
extern void prom_puthex64(uint64 val);
extern int prom_readline(char *buf, int max_len);
extern void env_init(void);
extern const char *env_get(const char *key);
extern int env_set(const char *key, const char *val);
extern int env_unset(const char *key);
extern int env_main(int argc, char **argv);
extern void bfs_ls(void);

extern int boot_main(const char *kernel_path, uint64 arg1);

#define MAX_ALIASES     32
#define MAX_ALIAS_NAME  32
#define MAX_ALIAS_VAL   128
#define MAX_LINE_LEN    512
#define MAX_PIPE_BUF    4096

typedef int64_t ksh_int64;

struct ksh_alias {
        int active;

        char name[MAX_ALIAS_NAME];
        char val[MAX_ALIAS_VAL];
};

static struct ksh_alias g_aliases[MAX_ALIASES];
static int g_last_status = 0;
static int g_should_exit = 0;
static char g_pipe_buf[MAX_PIPE_BUF];
static int g_pipe_len = 0;
static int g_pipe_active = 0;

static void
ksh_putc(char c)
{
        if (g_pipe_active) {
                if (g_pipe_len < MAX_PIPE_BUF - 1)
                        g_pipe_buf[g_pipe_len++] = c;
                g_pipe_buf[g_pipe_len] = '\0';
                return;
        }
        prom_putc(c);
}

static void
ksh_puts(const char *s)
{
        if (!s)
                return;
        while (*s)
                ksh_putc(*s++);
}

static int
ksh_is_space(char c)
{
        return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int
ksh_is_digit(char c)
{
        return c >= '0' && c <= '9';
}

static int
ksh_is_alpha_under(char c)
{
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

static int
ksh_is_alnum_under(char c)
{

        return ksh_is_alpha_under(c) || ksh_is_digit(c);
}

static int
ksh_streq(const char *a, const char *b)
{
        if (!a || !b)
                return 0;
        while (*a && *b) {
                if (*a != *b)
                        return 0;
                a++;
                b++;

        }
        return *a == '\0' && *b == '\0';
}

static void
ksh_str_copy(char *dst, const char *src, int cap)
{
        int i = 0;

        if (!dst || cap <= 0)
                return;
        if (!src) {
                dst[0] = '\0';
                return;
        }
        while (i < cap - 1 && src[i] != '\0') {
                dst[i] = src[i];
                i++;

        }
        dst[i] = '\0';
}

static void
ksh_str_append(char *dst, const char *src, int cap)

{
        int len = 0;
        int i = 0;

        if (!dst || !src || cap <= 0)
                return;
        while (len < cap - 1 && dst[len] != '\0')
                len++;
        while (len + i < cap - 1 && src[i] != '\0') {
                dst[len + i] = src[i];
                i++;
        }
        dst[len + i] = '\0';
}

static int
ksh_strlen(const char *s)
{
        int n = 0;

        if (!s)
                return 0;
        while (s[n] != '\0')
                n++;
        return n;
}

static void
ksh_i64_to_str(ksh_int64 v, char *buf, int cap)
{
        char tmp[32];
        int pos = 0;
        int out = 0;

        uint64_t mag;

        if (!buf || cap <= 0)
                return;
        if (v < 0) {
                buf[out++] = '-';
                mag = (uint64_t)(-(v + 1)) + 1ULL;
        } else {
                mag = (uint64_t)v;
        }
        if (mag == 0) {
                tmp[pos++] = '0';
        } else {

                while (mag > 0 && pos < (int)sizeof(tmp)) {
                        tmp[pos++] = (char)('0' + (mag % 10ULL));
                        mag /= 10ULL;
                }
        }
        while (pos > 0 && out < cap - 1)

                buf[out++] = tmp[--pos];
        buf[out] = '\0';

}

static void
ksh_put_i64(ksh_int64 v)
{
        char buf[32];

        ksh_i64_to_str(v, buf, sizeof(buf));
        ksh_puts(buf);

}

/* ---------------- Aliases (ksh88 alias / unalias) ---------------- */

static const char *
ksh_alias_get(const char *name)

{
        int i;

        for (i = 0; i < MAX_ALIASES; i++) {
                if (g_aliases[i].active && ksh_streq(g_aliases[i].name, name))
                        return g_aliases[i].val;
        }
        return 0;
}

static int
ksh_alias_set(const char *name, const char *val)
{
        int i, free_idx = -1;

        if (!name || !name[0] || !val)

                return -1;
        for (i = 0; i < MAX_ALIASES; i++) {
                if (g_aliases[i].active && ksh_streq(g_aliases[i].name, name)) {
                        ksh_str_copy(g_aliases[i].val, val, MAX_ALIAS_VAL);
                        return 0;
                }
                if (!g_aliases[i].active && free_idx < 0)
                        free_idx = i;
        }
        if (free_idx < 0)
                return -1;
        g_aliases[free_idx].active = 1;
        ksh_str_copy(g_aliases[free_idx].name, name, MAX_ALIAS_NAME);
        ksh_str_copy(g_aliases[free_idx].val, val, MAX_ALIAS_VAL);
        return 0;
}

static int
ksh_alias_unset(const char *name)
{

        int i;

        for (i = 0; i < MAX_ALIASES; i++) {
                if (g_aliases[i].active && ksh_streq(g_aliases[i].name, name)) {

                        g_aliases[i].active = 0;
                        return 0;
                }
        }
        return -1;
}

/* ---------------- ksh88 64-bit Arithmetic Evaluator ---------------- */

struct ksh_arith_ctx {
        const char *expr;
        int pos;
        int err;
};

static ksh_int64 ksh_arith_assign(struct ksh_arith_ctx *c);

static void
ksh_arith_skip_ws(struct ksh_arith_ctx *c)
{
        while (ksh_is_space(c->expr[c->pos]))
                c->pos++;
}

static ksh_int64
ksh_arith_read_var(const char *name)
{

        const char *v = env_get(name);
        ksh_int64 acc = 0;
        int i = 0, neg = 0;

        if (!v || !v[0])
                return 0;
        if (v[0] == '-') {
                neg = 1;
                i = 1;
        } else if (v[0] == '+') {
                i = 1;
        }
        if (v[i] == '0' && (v[i + 1] == 'x' || v[i + 1] == 'X')) {
                i += 2;

                while (v[i]) {
                        char ch = v[i++];
                        int d = -1;

                        if (ch >= '0' && ch <= '9') d = ch - '0';
                        else if (ch >= 'a' && ch <= 'f') d = 10 + (ch - 'a');
                        else if (ch >= 'A' && ch <= 'F') d = 10 + (ch - 'A');
                        else break;
                        acc = acc * 16 + d;
                }
        } else {
                while (ksh_is_digit(v[i])) {
                        acc = acc * 10 + (v[i] - '0');
                        i++;
                }

        }
        return neg ? -acc : acc;
}

static void

ksh_arith_write_var(const char *name, ksh_int64 val)
{
        char buf[32];

        ksh_i64_to_str(val, buf, sizeof(buf));
        env_set(name, buf);
}

static ksh_int64
ksh_arith_primary(struct ksh_arith_ctx *c)
{
        ksh_arith_skip_ws(c);
        if (c->expr[c->pos] == '(') {
                ksh_int64 v;
                c->pos++;
                v = ksh_arith_assign(c);
                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == ')')
                        c->pos++;
                else
                        c->err = 1;
                return v;
        }
        if (c->expr[c->pos] == '$') {
                c->pos++;
                if (c->expr[c->pos] == '?') {
                        c->pos++;
                        return (ksh_int64)g_last_status;
                }
                if (c->expr[c->pos] == '(' && c->expr[c->pos + 1] == '(') {
                        ksh_int64 v;
                        c->pos += 2;
                        v = ksh_arith_assign(c);
                        ksh_arith_skip_ws(c);
                        if (c->expr[c->pos] == ')' && c->expr[c->pos + 1] == ')')

                                c->pos += 2;
                        else

                                c->err = 1;
                        return v;
                }

        }
        if (ksh_is_digit(c->expr[c->pos])) {
                ksh_int64 v = 0;
                if (c->expr[c->pos] == '0' &&
                    (c->expr[c->pos + 1] == 'x' || c->expr[c->pos + 1] == 'X')) {
                        c->pos += 2;

                        while (c->expr[c->pos]) {
                                char ch = c->expr[c->pos];

                                int d = -1;
                                if (ch >= '0' && ch <= '9') d = ch - '0';
                                else if (ch >= 'a' && ch <= 'f') d = 10 + (ch - 'a');
                                else if (ch >= 'A' && ch <= 'F') d = 10 + (ch - 'A');
                                else break;
                                v = v * 16 + d;
                                c->pos++;
                        }
                        return v;
                }
                while (ksh_is_digit(c->expr[c->pos])) {
                        v = v * 10 + (c->expr[c->pos] - '0');
                        c->pos++;
                }
                return v;
        }
        if (ksh_is_alpha_under(c->expr[c->pos])) {
                char name[64];
                int n = 0;
                while (ksh_is_alnum_under(c->expr[c->pos])) {
                        if (n < (int)sizeof(name) - 1)
                                name[n++] = c->expr[c->pos];
                        c->pos++;
                }
                name[n] = '\0';
                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '+' && c->expr[c->pos + 1] == '+') {
                        ksh_int64 cur = ksh_arith_read_var(name);
                        c->pos += 2;
                        ksh_arith_write_var(name, cur + 1);

                        return cur;
                }
                if (c->expr[c->pos] == '-' && c->expr[c->pos + 1] == '-') {
                        ksh_int64 cur = ksh_arith_read_var(name);
                        c->pos += 2;
                        ksh_arith_write_var(name, cur - 1);
                        return cur;
                }
                return ksh_arith_read_var(name);
        }
        c->err = 1;

        return 0;
}

static ksh_int64

ksh_arith_unary(struct ksh_arith_ctx *c)
{
        ksh_arith_skip_ws(c);
        if (c->expr[c->pos] == '+' && c->expr[c->pos + 1] != '+') {
                c->pos++;
                return +ksh_arith_unary(c);
        }
        if (c->expr[c->pos] == '-' && c->expr[c->pos + 1] != '-') {
                c->pos++;
                return -ksh_arith_unary(c);

        }
        if (c->expr[c->pos] == '~') {
                c->pos++;
                return ~ksh_arith_unary(c);
        }
        if (c->expr[c->pos] == '!') {
                c->pos++;
                return !ksh_arith_unary(c);
        }
        if (c->expr[c->pos] == '+' && c->expr[c->pos + 1] == '+') {
                char name[64];
                int n = 0;
                ksh_int64 nv;
                c->pos += 2;
                ksh_arith_skip_ws(c);
                while (ksh_is_alnum_under(c->expr[c->pos])) {

                        if (n < (int)sizeof(name) - 1) name[n++] = c->expr[c->pos];
                        c->pos++;

                }
                name[n] = '\0';
                nv = ksh_arith_read_var(name) + 1;
                ksh_arith_write_var(name, nv);

                return nv;
        }
        if (c->expr[c->pos] == '-' && c->expr[c->pos + 1] == '-') {
                char name[64];
                int n = 0;

                ksh_int64 nv;
                c->pos += 2;
                ksh_arith_skip_ws(c);
                while (ksh_is_alnum_under(c->expr[c->pos])) {
                        if (n < (int)sizeof(name) - 1) name[n++] = c->expr[c->pos];
                        c->pos++;
                }
                name[n] = '\0';

                nv = ksh_arith_read_var(name) - 1;
                ksh_arith_write_var(name, nv);

                return nv;
        }
        return ksh_arith_primary(c);
}

static ksh_int64
ksh_arith_mul(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_unary(c);
        for (;;) {
                char op;
                ksh_int64 r;
                ksh_arith_skip_ws(c);
                op = c->expr[c->pos];
                if (op != '*' && op != '/' && op != '%')
                        break;

                c->pos++;
                r = ksh_arith_unary(c);
                if (op == '*') v *= r;
                else if (op == '/') {
                        if (r == 0) { c->err = 1; return 0; }
                        v /= r;
                } else {
                        if (r == 0) { c->err = 1; return 0; }
                        v %= r;
                }
        }
        return v;
}

static ksh_int64
ksh_arith_add(struct ksh_arith_ctx *c)
{

        ksh_int64 v = ksh_arith_mul(c);
        for (;;) {
                char op;
                ksh_arith_skip_ws(c);
                op = c->expr[c->pos];
                if (op != '+' && op != '-')
                        break;
                c->pos++;
                if (op == '+') v += ksh_arith_mul(c);
                else v -= ksh_arith_mul(c);

        }
        return v;
}

static ksh_int64
ksh_arith_shift(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_add(c);
        for (;;) {
                ksh_arith_skip_ws(c);

                if (c->expr[c->pos] == '<' && c->expr[c->pos + 1] == '<') {
                        c->pos += 2;
                        v <<= (ksh_arith_add(c) & 63);
                } else if (c->expr[c->pos] == '>' && c->expr[c->pos + 1] == '>') {
                        c->pos += 2;
                        v >>= (ksh_arith_add(c) & 63);
                } else {
                        break;

                }
        }
        return v;
}

static ksh_int64
ksh_arith_rel(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_shift(c);

        for (;;) {

                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '<' && c->expr[c->pos + 1] == '=') {
                        c->pos += 2;
                        v = (v <= ksh_arith_shift(c)) ? 1 : 0;
                } else if (c->expr[c->pos] == '>' && c->expr[c->pos + 1] == '=') {
                        c->pos += 2;
                        v = (v >= ksh_arith_shift(c)) ? 1 : 0;
                } else if (c->expr[c->pos] == '<' && c->expr[c->pos + 1] != '<') {

                        c->pos += 1;
                        v = (v < ksh_arith_shift(c)) ? 1 : 0;
                } else if (c->expr[c->pos] == '>' && c->expr[c->pos + 1] != '>') {
                        c->pos += 1;
                        v = (v > ksh_arith_shift(c)) ? 1 : 0;
                } else {
                        break;
                }
        }
        return v;
}


static ksh_int64
ksh_arith_eq(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_rel(c);
        for (;;) {
                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '=' && c->expr[c->pos + 1] == '=') {
                        c->pos += 2;

                        v = (v == ksh_arith_rel(c)) ? 1 : 0;
                } else if (c->expr[c->pos] == '!' && c->expr[c->pos + 1] == '=') {

                        c->pos += 2;
                        v = (v != ksh_arith_rel(c)) ? 1 : 0;
                } else {
                        break;
                }
        }
        return v;
}

static ksh_int64
ksh_arith_bitand(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_eq(c);
        for (;;) {
                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '&' && c->expr[c->pos + 1] != '&') {
                        c->pos++;
                        v &= ksh_arith_eq(c);
                } else {

                        break;
                }
        }
        return v;
}

static ksh_int64
ksh_arith_bitxor(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_bitand(c);
        for (;;) {
                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '^') {
                        c->pos++;
                        v ^= ksh_arith_bitand(c);

                } else {
                        break;
                }
        }

        return v;
}

static ksh_int64
ksh_arith_bitor(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_bitxor(c);
        for (;;) {
                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '|' && c->expr[c->pos + 1] != '|') {
                        c->pos++;

                        v |= ksh_arith_bitxor(c);
                } else {
                        break;
                }
        }
        return v;
}

static ksh_int64
ksh_arith_land(struct ksh_arith_ctx *c)
{
        ksh_int64 v = ksh_arith_bitor(c);

        for (;;) {

                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '&' && c->expr[c->pos + 1] == '&') {
                        ksh_int64 r;
                        c->pos += 2;
                        r = ksh_arith_bitor(c);
                        v = (v != 0 && r != 0) ? 1 : 0;
                } else {
                        break;
                }
        }
        return v;
}

static ksh_int64

ksh_arith_lor(struct ksh_arith_ctx *c)

{
        ksh_int64 v = ksh_arith_land(c);
        for (;;) {
                ksh_arith_skip_ws(c);
                if (c->expr[c->pos] == '|' && c->expr[c->pos + 1] == '|') {
                        ksh_int64 r;
                        c->pos += 2;
                        r = ksh_arith_land(c);
                        v = (v != 0 || r != 0) ? 1 : 0;
                } else {
                        break;
                }
        }
        return v;

}


static ksh_int64
ksh_arith_assign(struct ksh_arith_ctx *c)
{
        int save_pos = c->pos;
        char name[64];

        int n = 0;
        ksh_int64 v;


        ksh_arith_skip_ws(c);
        while (ksh_is_alnum_under(c->expr[c->pos])) {
                if (n < (int)sizeof(name) - 1)
                        name[n++] = c->expr[c->pos];
                c->pos++;
        }
        name[n] = '\0';

        ksh_arith_skip_ws(c);

        if (n > 0 && c->expr[c->pos] == '=' && c->expr[c->pos + 1] != '=') {
                c->pos++;
                v = ksh_arith_assign(c);
                ksh_arith_write_var(name, v);

                return v;
        }
        if (n > 0 && c->expr[c->pos + 1] == '=' &&
            (c->expr[c->pos] == '+' || c->expr[c->pos] == '-' ||
             c->expr[c->pos] == '*' || c->expr[c->pos] == '/' ||

             c->expr[c->pos] == '%')) {

                char op = c->expr[c->pos];
                ksh_int64 cur = ksh_arith_read_var(name);
                ksh_int64 rhs;

                c->pos += 2;
                rhs = ksh_arith_assign(c);

                if (op == '+') v = cur + rhs;
                else if (op == '-') v = cur - rhs;
                else if (op == '*') v = cur * rhs;
                else if (op == '/') {
                        if (rhs == 0) { c->err = 1; return 0; }
                        v = cur / rhs;
                } else {
                        if (rhs == 0) { c->err = 1; return 0; }
                        v = cur % rhs;
                }
                ksh_arith_write_var(name, v);
                return v;
        }


        c->pos = save_pos;
        return ksh_arith_lor(c);
}

static int
ksh_eval_arith_str(const char *expr, ksh_int64 *out_val)
{
        struct ksh_arith_ctx c;
        ksh_int64 val;


        c.expr = expr ? expr : "0";
        c.pos = 0;
        c.err = 0;
        val = ksh_arith_assign(&c);
        ksh_arith_skip_ws(&c);

        if (c.err || c.expr[c.pos] != '\0')
                return -1;

        *out_val = val;

        return 0;
}

/* ---------------- ksh88 Parameter & $((...)) Expansion ---------------- */


static void
ksh_expand_word(const char *src, char *dst, int cap)
{

        int i = 0;

        if (!dst || cap <= 0)
                return;

        dst[0] = '\0';
        if (!src)

                return;

        while (src[i] != '\0') {
                if (src[i] == '$') {
                        if (src[i + 1] == '?') {
                                char sbuf[32];

                                ksh_i64_to_str((ksh_int64)g_last_status, sbuf, sizeof(sbuf));
                                ksh_str_append(dst, sbuf, cap);
                                i += 2;
                                continue;
                        }
                        if (src[i + 1] == '(' && src[i + 2] == '(') {
                                char expr[SASH_MAX_WLEN];

                                int elen = 0, depth = 2;
                                ksh_int64 aval = 0;
                                i += 3;
                                while (src[i] != '\0' && depth > 0) {
                                        if (src[i] == '(') depth++;
                                        else if (src[i] == ')') {
                                                depth--;
                                                if (depth == 0) {
                                                        i++;
                                                        break;
                                                }
                                        }
                                        if (elen < (int)sizeof(expr) - 1)

                                                expr[elen++] = src[i];
                                        i++;
                                }
                                expr[elen] = '\0';
                                if (ksh_eval_arith_str(expr, &aval) == 0) {
                                        char abuf[32];
                                        ksh_i64_to_str(aval, abuf, sizeof(abuf));
                                        ksh_str_append(dst, abuf, cap);
                                }
                                continue;

                        }
                        if (src[i + 1] == '{') {
                                char name[64];
                                int n = 0;
                                char mode = 0;
                                char mod_val[SASH_MAX_WLEN];
                                int mlen = 0;
                                const char *cur;


                                i += 2;
                                if (src[i] == '#') {
                                        i++;
                                        while (ksh_is_alnum_under(src[i])) {
                                                if (n < (int)sizeof(name) - 1)
                                                        name[n++] = src[i];
                                                i++;
                                        }
                                        name[n] = '\0';
                                        if (src[i] == '}') i++;
                                        cur = env_get(name);
                                        {
                                                char lbuf[32];
                                                ksh_i64_to_str((ksh_int64)ksh_strlen(cur), lbuf, sizeof(lbuf));
                                                ksh_str_append(dst, lbuf, cap);
                                        }
                                        continue;
                                }
                                while (ksh_is_alnum_under(src[i])) {
                                        if (n < (int)sizeof(name) - 1)
                                                name[n++] = src[i];
                                        i++;

                                }
                                name[n] = '\0';
                                if (src[i] == ':' && (src[i + 1] == '-' || src[i + 1] == '=' || src[i + 1] == '+')) {
                                        mode = src[i + 1];
                                        i += 2;

                                } else if (src[i] == '-' || src[i] == '=' || src[i] == '+') {
                                        mode = src[i];
                                        i += 1;
                                }
                                while (src[i] != '\0' && src[i] != '}') {
                                        if (mlen < (int)sizeof(mod_val) - 1)
                                                mod_val[mlen++] = src[i];
                                        i++;
                                }
                                mod_val[mlen] = '\0';
                                if (src[i] == '}') i++;

                                cur = env_get(name);
                                if (mode == '-') {
                                        ksh_str_append(dst, (cur && cur[0]) ? cur : mod_val, cap);
                                } else if (mode == '=') {
                                        if (!cur || !cur[0]) {
                                                env_set(name, mod_val);
                                                cur = env_get(name);
                                        }
                                        ksh_str_append(dst, cur ? cur : "", cap);

                                } else if (mode == '+') {
                                        ksh_str_append(dst, (cur && cur[0]) ? mod_val : "", cap);
                                } else {
                                        ksh_str_append(dst, cur ? cur : "", cap);
                                }

                                continue;
                        }
                        if (ksh_is_alpha_under(src[i + 1])) {
                                char name[64];
                                int n = 0;
                                const char *cur;

                                i++;

                                while (ksh_is_alnum_under(src[i])) {
                                        if (n < (int)sizeof(name) - 1)
                                                name[n++] = src[i];
                                        i++;

                                }
                                name[n] = '\0';
                                cur = env_get(name);
                                if (cur)
                                        ksh_str_append(dst, cur, cap);
                                continue;
                        }
                }
                {
                        char ch[2];
                        ch[0] = src[i++];
                        ch[1] = '\0';
                        ksh_str_append(dst, ch, cap);
                }
        }

}


/* ---------------- Builtins & Command Execution ---------------- */


static int ksh_exec_line(const char *line);

static int
ksh_builtin_echo(int argc, char **argv)
{

        int i = 1;
        int newline = 1;


        if (argc > 1 && ksh_streq(argv[1], "-n")) {
                newline = 0;
                i = 2;
        }
        for (; i < argc; i++) {
                if (i > (newline ? 1 : 2))
                        ksh_putc(' ');
                ksh_puts(argv[i]);
        }
        if (newline)
                ksh_putc('\n');
        return 0;

}

static int
ksh_builtin_let(int argc, char **argv)
{
        ksh_int64 val = 0;
        int i, rc = 0;


        for (i = 1; i < argc; i++) {

                if (ksh_eval_arith_str(argv[i], &val) < 0) {
                        ksh_puts("sash: let: arithmetic error: ");
                        ksh_puts(argv[i]);
                        ksh_putc('\n');
                        rc = 1;
                }
        }
        if (rc == 0 && argc > 1)
                g_last_status = (val != 0) ? 0 : 1;
        return rc;
}

static int
ksh_builtin_alias(int argc, char **argv)
{
        int i, eq;
        char name[MAX_ALIAS_NAME];

        if (argc == 1) {
                for (i = 0; i < MAX_ALIASES; i++) {
                        if (g_aliases[i].active) {
                                ksh_puts("alias ");

                                ksh_puts(g_aliases[i].name);
                                ksh_puts("='");
                                ksh_puts(g_aliases[i].val);
                                ksh_puts("'\n");
                        }
                }
                return 0;
        }

        for (i = 1; i < argc; i++) {
                eq = 0;
                while (argv[i][eq] != '\0' && argv[i][eq] != '=')
                        eq++;
                if (argv[i][eq] == '=') {
                        int k = eq < MAX_ALIAS_NAME - 1 ? eq : MAX_ALIAS_NAME - 1;

                        int j;
                        for (j = 0; j < k; j++)
                                name[j] = argv[i][j];

                        name[k] = '\0';
                        ksh_alias_set(name, argv[i] + eq + 1);
                } else {
                        const char *v = ksh_alias_get(argv[i]);
                        if (v) {
                                ksh_puts("alias ");
                                ksh_puts(argv[i]);
                                ksh_puts("='");
                                ksh_puts(v);
                                ksh_puts("'\n");
                        }
                }
        }
        return 0;
}

static int
ksh_builtin_help(void)
{
        ksh_puts("sash (ksh88 preboot) builtins:\n");
        ksh_puts("  echo [-n] [args...]   let expr...           env / set / unset\n");
        ksh_puts("  alias [name=val...]   unalias name...      ls (bfs) / boot [path]\n");
        ksh_puts("  help                  exit\n");
        return 0;
}

static int
ksh_run_simple(const struct sash_simple_cmd *scmd)
{
        char expanded[SASH_MAX_ARGV][SASH_MAX_WLEN];
        char *argv[SASH_MAX_ARGV + 1];
        int argc = 0;
        int i;

        if (!scmd || scmd->argc <= 0)
                return 0;


        for (i = 0; i < scmd->argc && i < SASH_MAX_ARGV; i++) {
                ksh_expand_word(scmd->argv[i], expanded[argc], SASH_MAX_WLEN);
                argv[argc] = expanded[argc];
                argc++;
        }
        argv[argc] = 0;

        if (argc == 0)
                return 0;

        /* Single-word alias expansion */
        if (argc == 1) {
                const char *alias_val = ksh_alias_get(argv[0]);
                if (alias_val && alias_val[0] != '\0')
                        return ksh_exec_line(alias_val);
        }


        /* VAR=VAL assignment command */
        {
                int eq = 0;
                while (argv[0][eq] != '\0' && argv[0][eq] != '=')
                        eq++;
                if (eq > 0 && argv[0][eq] == '=') {
                        char vname[64];
                        int k = eq < (int)sizeof(vname) - 1 ? eq : (int)sizeof(vname) - 1;
                        int j;
                        for (j = 0; j < k; j++)
                                vname[j] = argv[0][j];
                        vname[k] = '\0';
                        env_set(vname, argv[0] + eq + 1);

                        return 0;
                }
        }

        if (ksh_streq(argv[0], "echo"))
                return ksh_builtin_echo(argc, argv);
        if (ksh_streq(argv[0], "let"))
                return ksh_builtin_let(argc, argv);
        if (ksh_streq(argv[0], "alias"))
                return ksh_builtin_alias(argc, argv);
        if (ksh_streq(argv[0], "unalias")) {
                int rc = 0;
                for (i = 1; i < argc; i++) {
                        if (ksh_alias_unset(argv[i]) < 0)
                                rc = 1;
                }
                return rc;
        }
        if (ksh_streq(argv[0], "env") || ksh_streq(argv[0], "set"))
                return env_main(argc, argv);
        if (ksh_streq(argv[0], "unset")) {
                int rc = 0;
                for (i = 1; i < argc; i++) {
                        if (env_unset(argv[i]) < 0)
                                rc = 1;
                }
                return rc;
        }
        if (ksh_streq(argv[0], "ls")) {

                bfs_ls();
                return 0;
        }
        if (ksh_streq(argv[0], "boot")) {
                const char *kpath = (argc > 1 && argv[1][0]) ? argv[1] : "vmunix";
                return boot_main(kpath, 0ULL);
        }
        if (ksh_streq(argv[0], "help"))

                return ksh_builtin_help();
        if (ksh_streq(argv[0], "exit")) {
                g_should_exit = 1;
                return (argc > 1) ? (int)ksh_arith_read_var(argv[1]) : 0;
        }

        ksh_puts("sash: command not found: ");
        ksh_puts(argv[0]);
        ksh_putc('\n');
        return 127;
}

static int
ksh_exec_node(const struct sash_ast *ast, int idx)
{
        const struct sash_cmd_node *n;

        int rc;

        if (!ast || idx < 0 || idx >= ast->count)
                return 0;

        n = &ast->nodes[idx];
        switch (n->op) {
        case CMD_OP_EXEC:
                rc = ksh_run_simple(&n->simple);
                g_last_status = rc;
                return rc;

        case CMD_OP_SEQ:
                ksh_exec_node(ast, n->left);
                if (g_should_exit)
                        return g_last_status;
                rc = ksh_exec_node(ast, n->right);
                g_last_status = rc;
                return rc;


        case CMD_OP_AND:
                rc = ksh_exec_node(ast, n->left);
                g_last_status = rc;
                if (rc == 0 && !g_should_exit) {
                        rc = ksh_exec_node(ast, n->right);
                        g_last_status = rc;
                }
                return g_last_status;

        case CMD_OP_OR:
                rc = ksh_exec_node(ast, n->left);
                g_last_status = rc;
                if (rc != 0 && !g_should_exit) {
                        rc = ksh_exec_node(ast, n->right);
                        g_last_status = rc;
                }
                return g_last_status;

        case CMD_OP_PIPE:
                /* Capture left output into g_pipe_buf if needed, then run right */
                g_pipe_len = 0;
                g_pipe_buf[0] = '\0';
                g_pipe_active = 1;
                ksh_exec_node(ast, n->left);
                g_pipe_active = 0;
                if (g_should_exit)
                        return g_last_status;
                rc = ksh_exec_node(ast, n->right);
                g_last_status = rc;
                return rc;
        }

        return 0;
}

static int
ksh_exec_line(const char *line)

{
        struct sash_ast ast;


        if (!line || line[0] == '\0')
                return 0;

        if (sash_parse_line(line, &ast) < 0) {
                ksh_puts("sash: syntax error\n");

                g_last_status = 2;
                return 2;
        }

        if (ast.root < 0)
                return 0;

        return ksh_exec_node(&ast, ast.root);
}


int
sash_main(void)
{
        char line[MAX_LINE_LEN];

        env_init();
        ksh_puts("\nsash (ksh88 preboot) ready. Type 'help' for commands.\n");

        while (!g_should_exit) {
                int n;
                ksh_puts("sash$ ");

                n = prom_readline(line, MAX_LINE_LEN);

                if (n < 0)

                        break;
                if (n == 0)
                        continue;
                ksh_exec_line(line);

        }


        return g_last_status;
}
