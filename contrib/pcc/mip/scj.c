/*	$OpenBSD$	*/

#include "config.h"

#include <stdio.h>
#include <stdlib.h>

#include "manifest.h"
#include "pass2.h"

void preven(int);
char *memname(int, long);
void setloc(int);
int negrel(int);

void
preven(int n)
{
	if (n <= 1)
		return;
#ifdef ELFABI
	printf("\t.balign %d\n", n);
#else
	printf("\t.align %d\n", n);
#endif
}

char *
memname(int st, long mem)
{
	static char buf[64];

	if (mem < 0)
		snprintf(buf, sizeof(buf), ".L%ld", -mem);
	else
		snprintf(buf, sizeof(buf), "m.%d.%ld", st, mem);
	return buf;
}

void
setloc(int loc)
{
	switch (loc) {
	case 0:
		printf("\t.text\n");
		break;
	case 1:
		printf("\t.data\n");
		break;
	case 2:
		printf("\t.section .rodata\n");
		break;
	default:
		printf("\t.data\n");
		break;
	}
}

int
negrel(int op)
{
	switch (op) {
#if defined(EQ) && defined(NE) && defined(LT) && defined(LE) && defined(GT) && defined(GE)
	case EQ:	return NE;
	case NE:	return EQ;
	case LT:	return GE;
	case LE:	return GT;
	case GT:	return LE;
	case GE:	return LT;
#endif
#if defined(ULT) && defined(ULE) && defined(UGT) && defined(UGE)
	case ULT:	return UGE;
	case ULE:	return UGT;
	case UGT:	return ULE;
	case UGE:	return ULT;
#endif
	default:	return op;
	}
}
