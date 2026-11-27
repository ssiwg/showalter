/*
 * Standalone ELF64 kernel loader ("boot") for arch/pmax/stand.
 */

#include <sys/types.h>

#include <stdint.h>

extern void prom_puts(const char *s);

extern void prom_puthex64(uint64 val);
extern const char *env_get(const char *key);

extern int elf64_load_buf(const void *img, uint64 img_size, uint64 *entry_out);

/* Optional hook provided by disk/FS backend or embedded image. */
extern int stand_read_file(const char *path, void *buf, uint64 cap, uint64 *out_size);


static uint8 g_kernel_img_buf[2 * 1024 * 1024];

typedef void (*kernel_entry_fn)(uint64 cpuid, uint64 arg1);

static void
jump_to_kernel(uint64 entry, uint64 cpuid, uint64 arg1)
{
        kernel_entry_fn fn = (kernel_entry_fn)(uintptr_t)entry;

        prom_puts("boot: jumping to entry ");
        prom_puthex64(entry);
        prom_puts("\n");
        fn(cpuid, arg1);
        for (;;)
                ;
}


int
boot_main(const char *kernel_path, uint64 arg1)
{
        const char *path = kernel_path;
        uint64 nread = 0;
        uint64 entry = 0;

        if (!path || !path[0])
                path = env_get("bootfile");
        if (!path || !path[0])
                path = "/boot/kernel/vmunix";

        prom_puts("boot: loading ");
        prom_puts(path);
        prom_puts("\n");


        if (stand_read_file(path, g_kernel_img_buf, sizeof(g_kernel_img_buf), &nread) < 0 ||

            nread == 0) {
                prom_puts("boot: failed to read kernel image\n");
                return -1;
        }

        if (elf64_load_buf(g_kernel_img_buf, nread, &entry) < 0) {
                prom_puts("boot: ELF64 load failed\n");
                return -1;
        }

        jump_to_kernel(entry, 0ULL, arg1);
        return 0;
}
