/*
 * Boot argument and device-tree parsing for arch/pmax.
 */

#include <sys/types.h>
#include <sys/param.h>
#include <hal.h>
#include <pmax.h>
#include <stdint.h>

#define FDT_MAGIC       0xd00dfeedU
#define FDT_BEGIN_NODE  0x00000001U
#define FDT_END_NODE    0x00000002U
#define FDT_PROP        0x00000003U
#define FDT_NOP         0x00000004U

#define FDT_END         0x00000009U

struct fdt_header {
	uint32 magic;
	uint32 totalsize;

	uint32 off_dt_struct;
	uint32 off_dt_strings;
	uint32 off_mem_rsvmap;
	uint32 version;
	uint32 last_comp_version;
	uint32 boot_cpuid_phys;
	uint32 size_dt_strings;
	uint32 size_dt_struct;
};

static uint64 g_boot_cpuid;
static uint64 g_boot_arg1;
static char g_boot_cmdline[256];


static inline uint32
be32(const void *p)
{

	const uint8 *b = (const uint8 *)p;
	return ((uint32)b[0] << 24) |
	       ((uint32)b[1] << 16) |
	       ((uint32)b[2] << 8)  |
	       ((uint32)b[3]);

}

static inline uint32
align4(uint32 x)
{
	return (x + 3U) & ~3U;
}

static int
str_eq(const char *a, const char *b)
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
copy_cmdline(const char *src, uint32 len)
{
	uint32 i = 0;
	while (i < len && i < (uint32)(sizeof(g_boot_cmdline) - 1) && src[i] != '\0') {
		g_boot_cmdline[i] = src[i];

		i++;
	}
	g_boot_cmdline[i] = '\0';

}

static void
parse_fdt_bootargs(uint64 arg1)
{
	g_boot_cmdline[0] = '\0';

	if (arg1 == 0)
		return;


	const struct fdt_header *hdr = (const struct fdt_header *)(uintptr_t)arg1;
	if (be32(&hdr->magic) != FDT_MAGIC)
		return;

	uint32 totalsize = be32(&hdr->totalsize);
	uint32 off_struct = be32(&hdr->off_dt_struct);
	uint32 off_strings = be32(&hdr->off_dt_strings);
	uint32 size_struct = be32(&hdr->size_dt_struct);

	uint32 size_strings = be32(&hdr->size_dt_strings);


	if (totalsize < sizeof(*hdr) ||
	    (uint64)off_struct + size_struct > totalsize ||
	    (uint64)off_strings + size_strings > totalsize)
		return;

	const uint8 *base = (const uint8 *)(uintptr_t)arg1;
	const uint8 *p = base + off_struct;
	const uint8 *end = p + size_struct;

	const char *strings = (const char *)(base + off_strings);


	int depth = 0;
	int in_chosen = 0;
	int chosen_depth = 0;

	while ((uint64)(end - p) >= 4ULL) {

		uint32 tok = be32(p);
		p += 4;

		if (tok == FDT_BEGIN_NODE) {
			const char *name = (const char *)p;
			uint32 nlen = 0;
			while ((const uint8 *)(name + nlen) < end && name[nlen] != '\0')
				nlen++;
			if ((const uint8 *)(name + nlen) >= end)
				return;


			depth++;
			if (depth == 2 && str_eq(name, "chosen")) {
				in_chosen = 1;
				chosen_depth = depth;
			}
			uint32 step = align4(nlen + 1);
			if ((uint64)step > (uint64)(end - p))
				return;
			p += step;
		} else if (tok == FDT_END_NODE) {
			if (in_chosen && depth == chosen_depth) {

				in_chosen = 0;
				chosen_depth = 0;
			}
			depth--;
			if (depth < 0)
				return;
		} else if (tok == FDT_PROP) {

			if ((uint64)(end - p) < 8ULL)
				return;
			uint32 len = be32(p);

			uint32 nameoff = be32(p + 4);
			p += 8;
			uint32 step = align4(len);
			if ((uint64)step > (uint64)(end - p))
				return;


			if (in_chosen && nameoff < size_strings) {
				const char *propname = strings + nameoff;
				if (str_eq(propname, "bootargs")) {
					copy_cmdline((const char *)p, len);

					return;
				}
			}

			p += step;
		} else if (tok == FDT_NOP) {
			continue;
		} else if (tok == FDT_END) {

			return;
		} else {
			return;
		}

	}
}

void
arch_boot_init(uint64 cpuid, uint64 arg1)
{
	if (cpuid == 0) {
		g_boot_cpuid = cpuid;
		g_boot_arg1 = arg1;

		parse_fdt_bootargs(arg1);
	}

}


uint64
arch_boot_hartid(void)
{
	return g_boot_cpuid;
}

uint64
arch_boot_dtb(void)

{
	return g_boot_arg1;
}

const char *
arch_boot_cmdline(void)
{
	return g_boot_cmdline;
}
