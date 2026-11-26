#include <sys/types.h>
#include <sys/param.h>
#include <sys/boothowto.h>
#include <stddef.h>
#include <string.h>

int boothowto = RB_AUTOBOOT;
char boot_init_prog[64];

static int
tok_eq(const char *tok, size_t len, const char *lit)
{
	size_t i = 0;

	while (i < len && lit[i] != '\0') {
		if (tok[i] != lit[i])
			return 0;
		i++;
	}
	return i == len && lit[i] == '\0';
}

void
boothowto_init(const char *cmdline)
{
	const char *p = cmdline;

	boothowto = RB_AUTOBOOT;
	boot_init_prog[0] = '\0';

	if (p == NULL || *p == '\0')
		return;

	while (*p != '\0') {
		while (*p == ' ' || *p == '\t')
			p++;
		if (*p == '\0')
			break;

		const char *tok = p;
		size_t len = 0;
		while (*p != '\0' && *p != ' ' && *p != '\t') {
			p++;
			len++;
		}

		if (tok_eq(tok, len, "single") || tok_eq(tok, len, "-s")) {
			boothowto |= RB_SINGLE;
		} else if (tok_eq(tok, len, "verbose") || tok_eq(tok, len, "-v")) {
			boothowto |= RB_VERBOSE;
		} else if (tok_eq(tok, len, "debug") || tok_eq(tok, len, "-d")) {
			boothowto |= RB_DEBUG;
		} else if (tok_eq(tok, len, "ask") || tok_eq(tok, len, "-a")) {
			boothowto |= RB_ASKNAME;
		} else if (len > 5 && tok_eq(tok, 5, "init=")) {
			size_t vlen = len - 5;
			if (vlen >= sizeof(boot_init_prog))
				vlen = sizeof(boot_init_prog) - 1;
			memcpy(boot_init_prog, tok + 5, vlen);
			boot_init_prog[vlen] = '\0';
		}
	}
}

const char *
boothowto_init_prog(void)
{
	return (boot_init_prog[0] != '\0') ? boot_init_prog : NULL;
}
