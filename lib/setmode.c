#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>

struct _mode_op {
	mode_t bits;
};

void *setmode(const char *p)
{
	struct _mode_op *op;
	mode_t val = 0;
	int i = 0;

	if(p == NULL || *p == '\0')
		return NULL;

	if(p[0] >= '0' && p[0] <= '7') {
		while(p[i] >= '0' && p[i] <= '7') {
			val = (val << 3) | (mode_t) (p[i] - '0');
			i++;
		}
		if(p[i] != '\0')
			return NULL;
		op = malloc(sizeof(*op));
		if(op == NULL)
			return NULL;
		op->bits = val & 07777;
		return op;
	}

	return NULL;
}

mode_t getmode(const void *bbox, mode_t omode)
{
	const struct _mode_op *op = bbox;

	if(op == NULL)
		return omode;
	return (omode & ~07777) | (op->bits & 07777);
}
