#include <sys/types.h>

static uint64
vax_divmod64(uint64 dividend, uint64 divisor, uint64 *rem_out)
{
	uint64 quotient, remainder;
	int bit;

	quotient = 0ULL;
	remainder = 0ULL;
	if (divisor == 0ULL) {
		if (rem_out != NULL)
			*rem_out = 0ULL;
		return (0ULL);
	}

	for (bit = 63; bit >= 0; bit--) {
		remainder <<= 1;
		remainder |= (dividend >> bit) & 1ULL;
		if (remainder >= divisor) {
			remainder -= divisor;
			quotient |= (1ULL << bit);
		}
	}

	if (rem_out != NULL)
		*rem_out = remainder;
	return (quotient);
}

uint64
__udivdi3(uint64 a, uint64 b)
{

	return (vax_divmod64(a, b, NULL));
}

uint64
__umoddi3(uint64 a, uint64 b)
{
	uint64 rem;

	(void)vax_divmod64(a, b, &rem);
	return (rem);
}
