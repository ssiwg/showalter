#include <ctype.h>

static const unsigned char _C_ctype_[1 + 256] = {
	0,
	_C, _C, _C, _C, _C, _C, _C, _C,
	_C, _C | _S, _C | _S, _C | _S, _C | _S, _C | _S, _C, _C,
	_C, _C, _C, _C, _C, _C, _C, _C,
	_C, _C, _C, _C, _C, _C, _C, _C,
	_S | _B, _P, _P, _P, _P, _P, _P, _P,
	_P, _P, _P, _P, _P, _P, _P, _P,
	_N, _N, _N, _N, _N, _N, _N, _N,
	_N, _N, _P, _P, _P, _P, _P, _P,
	_P, _U | _X, _U | _X, _U | _X, _U | _X, _U | _X, _U | _X, _U,
	_U, _U, _U, _U, _U, _U, _U, _U,
	_U, _U, _U, _U, _U, _U, _U, _U,
	_U, _U, _U, _P, _P, _P, _P, _P,
	_P, _L | _X, _L | _X, _L | _X, _L | _X, _L | _X, _L | _X, _L,
	_L, _L, _L, _L, _L, _L, _L, _L,
	_L, _L, _L, _L, _L, _L, _L, _L,
	_L, _L, _L, _P, _P, _P, _P, _C
};

const unsigned char *_ctype_ = _C_ctype_;

int isupper(int c)
{
	return ((unsigned int) c <= 0377
		&& (_ctype_[(unsigned char) c] & _U) != 0);
}

int islower(int c)
{
	return ((unsigned int) c <= 0377
		&& (_ctype_[(unsigned char) c] & _L) != 0);
}

int isalpha(int c)
{
	return ((unsigned int) c <= 0377
		&& (_ctype_[(unsigned char) c] & (_U | _L)) != 0);
}

int isalnum(int c)
{
	return ((unsigned int) c <= 0377
		&& (_ctype_[(unsigned char) c] & (_U | _L | _N)) != 0);
}

int _tolower(int c)
{
	return (c + ('a' - 'A'));
}

int _toupper(int c)
{
	return (c - ('a' - 'A'));
}

int tolower(int c)
{
	if((unsigned int) c <= 0177 && isupper(c))
		return (_tolower(c));
	return (c);
}

int toupper(int c)
{
	if((unsigned int) c <= 0177 && islower(c))
		return (_toupper(c));
	return (c);
}

int isspace(int c)
{
	return ((unsigned int) c <= 0177
		&& (_ctype_[(unsigned char) c] & _S) != 0);
}

int isdigit(int c)
{
	return ((unsigned int) c <= 0177
		&& (_ctype_[(unsigned char) c] & _N) != 0);
}

int isprint(int c)
{
	return ((unsigned int) c <= 0177 &&
		(_ctype_[(unsigned char) c] & (_P | _U | _L | _N | _B)) != 0);
}

int iscntrl(int c)
{
	return ((unsigned int) c <= 0177
		&& (_ctype_[(unsigned char) c] & _C) != 0);
}

int ispunct(int c)
{
	return ((unsigned int) c <= 0177
		&& (_ctype_[(unsigned char) c] & _P) != 0);
}

int isgraph(int c)
{
	return ((unsigned int) c <= 0177 &&
		(_ctype_[(unsigned char) c] & (_P | _U | _L | _N)) != 0);
}

int isxdigit(int c)
{
	return ((unsigned int) c <= 0177
		&& (_ctype_[(unsigned char) c] & _X) != 0);
}
