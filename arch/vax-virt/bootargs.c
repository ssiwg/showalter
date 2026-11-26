#include <sys/types.h>
#include <sys/param.h>
#include <hal.h>
#include <stdint.h>

#define VAX_BOOTINFO_MAGIC 0x56415842U /* "VAXB" */

struct vax_bootinfo {
        uint32 magic;
        uint32 flags;
        uint32 mem_bytes;
        uint32 cmdline_off;
        char   cmdline[256];
};

static uint64 g_boot_hartid;
static uint64 g_boot_info;
static char g_boot_cmdline[256];

static void
copy_cstr(const char *src, uint32 max_len)
{
        uint32 i = 0;
        if (src == 0) {
                g_boot_cmdline[0] = '\0';
                return;
        }
        while (i < max_len && i < (uint32)(sizeof(g_boot_cmdline) - 1) && src[i] != '\0') {
                g_boot_cmdline[i] = src[i];
                i++;
        }
        g_boot_cmdline[i] = '\0';
}

static void
parse_vax_bootinfo(uint64 bootinfo)
{
        g_boot_cmdline[0] = '\0';
        if (bootinfo == 0)
                return;

        const struct vax_bootinfo *bi = (const struct vax_bootinfo *)(uintptr_t)bootinfo;
        if (bi->magic == VAX_BOOTINFO_MAGIC) {
                if (bi->cmdline_off < sizeof(bi->cmdline))
                        copy_cstr(bi->cmdline + bi->cmdline_off,
                                  (uint32)(sizeof(bi->cmdline) - bi->cmdline_off));
                else
                        copy_cstr(bi->cmdline, (uint32)sizeof(bi->cmdline));
                return;
        }

        copy_cstr((const char *)(uintptr_t)bootinfo, (uint32)sizeof(g_boot_cmdline));
}

void
arch_boot_init(uint64 hartid, uint64 bootinfo)
{
        if (hartid == 0) {
                g_boot_hartid = hartid;
                g_boot_info = bootinfo;
                parse_vax_bootinfo(bootinfo);
        }
}

uint64
arch_boot_hartid(void)
{
        return g_boot_hartid;
}

uint64
arch_boot_dtb(void)
{
        return g_boot_info;
}

const char *
arch_boot_cmdline(void)
{
        return g_boot_cmdline;
}
