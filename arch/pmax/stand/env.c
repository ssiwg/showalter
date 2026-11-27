/*
 * Standalone PROM/boot environment table for arch/pmax/stand.
 */


#include <sys/types.h>

extern void prom_puts(const char *s);

#define MAX_ENV_VARS    16

#define MAX_ENV_KEY     32
#define MAX_ENV_VAL     128

struct env_entry {
        int active;
        char key[MAX_ENV_KEY];
        char val[MAX_ENV_VAL];
};

static struct env_entry g_env[MAX_ENV_VARS];
static int g_env_inited;

static int
s_eq(const char *a, const char *b)

{
        while (*a && *b) {
                if (*a != *b)
                        return 0;
                a++;
                b++;
        }
        return *a == *b;
}

static void
s_copy(char *dst, const char *src, int cap)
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

void
env_init(void)
{
        if (g_env_inited)
                return;

        g_env_inited = 1;

        g_env[0].active = 1;
        s_copy(g_env[0].key, "bootfile", MAX_ENV_KEY);
        s_copy(g_env[0].val, "/boot/kernel/vmunix", MAX_ENV_VAL);


        g_env[1].active = 1;
        s_copy(g_env[1].key, "bootargs", MAX_ENV_KEY);
        s_copy(g_env[1].val, "", MAX_ENV_VAL);

        g_env[2].active = 1;
        s_copy(g_env[2].key, "console", MAX_ENV_KEY);
        s_copy(g_env[2].val, "tty0", MAX_ENV_VAL);
}

const char *
env_get(const char *key)
{
        int i;
        env_init();
        if (!key || !key[0])
                return 0;
        for (i = 0; i < MAX_ENV_VARS; i++) {
                if (g_env[i].active && s_eq(g_env[i].key, key))
                        return g_env[i].val;
        }
        return 0;
}

int
env_set(const char *key, const char *val)
{
        int i, free_slot = -1;
        env_init();
        if (!key || !key[0])
                return -1;
        for (i = 0; i < MAX_ENV_VARS; i++) {
                if (g_env[i].active && s_eq(g_env[i].key, key)) {
                        s_copy(g_env[i].val, val, MAX_ENV_VAL);
                        return 0;
                }
                if (!g_env[i].active && free_slot < 0)

                        free_slot = i;
        }
        if (free_slot < 0)
                return -1;
        g_env[free_slot].active = 1;
        s_copy(g_env[free_slot].key, key, MAX_ENV_KEY);

        s_copy(g_env[free_slot].val, val, MAX_ENV_VAL);
        return 0;
}

int
env_unset(const char *key)
{
        int i;
        env_init();
        if (!key || !key[0])
                return -1;
        for (i = 0; i < MAX_ENV_VARS; i++) {
                if (g_env[i].active && s_eq(g_env[i].key, key)) {
                        g_env[i].active = 0;
                        g_env[i].key[0] = '\0';

                        g_env[i].val[0] = '\0';
                        return 0;
                }
        }
        return -1;
}

void
env_print_all(void)
{
        int i;
        env_init();
        for (i = 0; i < MAX_ENV_VARS; i++) {
                if (g_env[i].active) {
                        prom_puts(g_env[i].key);
                        prom_puts("=");
                        prom_puts(g_env[i].val);
                        prom_puts("\n");
                }
        }
}


int
env_main(int argc, char **argv)

{
        env_init();

        if (argc <= 1) {

                env_print_all();
                return 0;
        }

        if (s_eq(argv[1], "set") && argc >= 4) {
                if (env_set(argv[2], argv[3]) < 0) {
                        prom_puts("env: table full\n");
                        return 1;

                }
                return 0;
        }
        if (s_eq(argv[1], "unset") && argc >= 3) {
                if (env_unset(argv[2]) < 0) {
                        prom_puts("env: not found\n");
                        return 1;

                }
                return 0;
        }
        if (argc == 2) {
                const char *v = env_get(argv[1]);
                if (!v) {
                        prom_puts("env: not found\n");
                        return 1;
                }
                prom_puts(v);
                prom_puts("\n");
                return 0;
        }


        prom_puts("usage: env [VAR | set VAR VAL | unset VAR]\n");
        return 1;

}
