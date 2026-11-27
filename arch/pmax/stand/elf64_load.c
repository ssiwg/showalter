/*
 * Standalone big-endian ELF64 segment loader for arch/pmax/stand.
 */

#include <sys/types.h>
#include <hal.h>
#include <stdint.h>

extern void prom_puts(const char *s);
extern void prom_puthex64(uint64 val);

#define EI_NIDENT       16
#define ELFMAG0         0x7f
#define ELFMAG1         'E'
#define ELFMAG2         'L'
#define ELFMAG3         'F'
#define ELFCLASS64      2

#define ELFDATA2MSB     2
#define PT_LOAD         1U


typedef uint16 Elf64_Half;

typedef uint32 Elf64_Word;

typedef uint64 Elf64_Addr;

typedef uint64 Elf64_Off;
typedef uint64 Elf64_Xword;


typedef struct {
        unsigned char   e_ident[EI_NIDENT];
        Elf64_Half      e_type;
        Elf64_Half      e_machine;
        Elf64_Word      e_version;
        Elf64_Addr      e_entry;
        Elf64_Off       e_phoff;
        Elf64_Off       e_shoff;
        Elf64_Word      e_flags;
        Elf64_Half      e_ehsize;
        Elf64_Half      e_phentsize;
        Elf64_Half      e_phnum;
        Elf64_Half      e_shentsize;
        Elf64_Half      e_shnum;
        Elf64_Half      e_shstrndx;
} Elf64_Ehdr;


typedef struct {
        Elf64_Word      p_type;
        Elf64_Word      p_flags;
        Elf64_Off       p_offset;
        Elf64_Addr      p_vaddr;

        Elf64_Addr      p_paddr;
        Elf64_Xword     p_filesz;
        Elf64_Xword     p_memsz;
        Elf64_Xword     p_align;
} Elf64_Phdr;

static uint16
rd16_be(const uint8 *p)
{
        return (uint16)(((uint16)p[0] << 8) | (uint16)p[1]);
}


static uint32
rd32_be(const uint8 *p)
{
        return ((uint32)p[0] << 24) | ((uint32)p[1] << 16) |
               ((uint32)p[2] << 8)  | (uint32)p[3];
}

static uint64
rd64_be(const uint8 *p)

{
        return ((uint64)rd32_be(p) << 32) | (uint64)rd32_be(p + 4);
}


static uint64
pa_to_kseg0(uint64 pa)

{
        if ((pa & 0xffffffff00000000ULL) == 0xffffffff00000000ULL)
                return pa;
        return 0xffffffff80000000ULL | (pa & 0x1fffffffULL);
}


int
elf64_load_buf(const void *img, uint64 img_size, uint64 *entry_out)
{
        const uint8 *buf = (const uint8 *)img;
        const Elf64_Ehdr *eh;
        uint64 phoff;
        uint16 phentsize, phnum, i;

        if (!buf || !entry_out || img_size < sizeof(Elf64_Ehdr)) {
                prom_puts("elf64: invalid image buffer\n");

                return -1;
        }

        eh = (const Elf64_Ehdr *)buf;
        if (eh->e_ident[0] != ELFMAG0 || eh->e_ident[1] != ELFMAG1 ||
            eh->e_ident[2] != ELFMAG2 || eh->e_ident[3] != ELFMAG3) {

                prom_puts("elf64: bad ELF magic\n");

                return -1;
        }
        if (eh->e_ident[4] != ELFCLASS64 || eh->e_ident[5] != ELFDATA2MSB) {
                prom_puts("elf64: expected big-endian ELF64\n");
                return -1;
        }

        phoff = rd64_be((const uint8 *)&eh->e_phoff);

        phentsize = rd16_be((const uint8 *)&eh->e_phentsize);
        phnum = rd16_be((const uint8 *)&eh->e_phnum);

        if (phentsize < sizeof(Elf64_Phdr) ||
            phoff + (uint64)phnum * (uint64)phentsize > img_size) {
                prom_puts("elf64: corrupt program headers\n");
                return -1;
        }

        for (i = 0; i < phnum; i++) {

                const uint8 *pent = buf + phoff + (uint64)i * (uint64)phentsize;
                uint32 p_type = rd32_be(pent + 0);
                uint64 p_offset = rd64_be(pent + 8);
                uint64 p_paddr = rd64_be(pent + 24);
                uint64 p_filesz = rd64_be(pent + 32);
                uint64 p_memsz = rd64_be(pent + 40);

                if (p_type != PT_LOAD)
                        continue;

                if (p_offset + p_filesz > img_size || p_memsz < p_filesz) {
                        prom_puts("elf64: segment out of bounds\n");
                        return -1;
                }

                uint8 *dst = (uint8 *)(uintptr_t)pa_to_kseg0(p_paddr);
                const uint8 *src = buf + p_offset;
                uint64 k;

                prom_puts("  LOAD -> ");
                prom_puthex64((uint64)(uintptr_t)dst);
                prom_puts(" (filesz=");
                prom_puthex64(p_filesz);
                prom_puts(", memsz=");

                prom_puthex64(p_memsz);
                prom_puts(")\n");


                for (k = 0; k < p_filesz; k++)
                        dst[k] = src[k];
                for (; k < p_memsz; k++)
                        dst[k] = 0;
        }

        hal_fence_rw();
        *entry_out = rd64_be((const uint8 *)&eh->e_entry);
        return 0;
}
