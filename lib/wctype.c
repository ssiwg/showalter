#include <ctype.h>
#include <string.h>
#include <wctype.h>

int iswalnum(wint_t wc)
{
	return (wc <= 0377U && isalnum((int) wc));
}

int iswalpha(wint_t wc)
{
	return (wc <= 0377U && isalpha((int) wc));
}

int iswblank(wint_t wc)
{
	return (wc == (wint_t) ' ' || wc == (wint_t) '\t');
}

int iswcntrl(wint_t wc)
{
	return (wc <= 0377U && iscntrl((int) wc));
}

int iswdigit(wint_t wc)
{
	return (wc <= 0177U && isdigit((int) wc));
}

int iswgraph(wint_t wc)
{
	return (wc <= 0177U && isgraph((int) wc));
}

int iswlower(wint_t wc)
{
	return (wc <= 0377U && islower((int) wc));
}

int iswprint(wint_t wc)
{
	return (wc <= 0177U && isprint((int) wc));
}

int iswpunct(wint_t wc)
{
	return (wc <= 0177U && ispunct((int) wc));
}

int iswspace(wint_t wc)
{
	return (wc <= 0177U && isspace((int) wc));
}

int iswupper(wint_t wc)
{
	return (wc <= 0377U && isupper((int) wc));
}

int iswxdigit(wint_t wc)
{
	return (wc <= 0177U && isxdigit((int) wc));
}

wint_t towlower(wint_t wc)
{
	if(wc <= 0177U)
		return ((wint_t) tolower((int) wc));
	return (wc);
}

wint_t towupper(wint_t wc)
{
	if(wc <= 0177U)
		return ((wint_t) toupper((int) wc));
	return (wc);
}

wctype_t wctype(const char *name)
{
	if(name == NULL)
		return (0);
	if(strcmp(name, "alnum") == 0)
		return (1);
	if(strcmp(name, "alpha") == 0)
		return (2);
	if(strcmp(name, "blank") == 0)
		return (3);
	if(strcmp(name, "cntrl") == 0)
		return (4);
	if(strcmp(name, "digit") == 0)
		return (5);
	if(strcmp(name, "graph") == 0)
		return (6);
	if(strcmp(name, "lower") == 0)
		return (7);
	if(strcmp(name, "print") == 0)
		return (8);
	if(strcmp(name, "punct") == 0)
		return (9);
	if(strcmp(name, "space") == 0)
		return (10);
	if(strcmp(name, "upper") == 0)
		return (11);
	if(strcmp(name, "xdigit") == 0)
		return (12);
	return (0);
}

int iswctype(wint_t wc, wctype_t desc)
{
	switch (desc) {
	case 1:
		return (iswalnum(wc));
	case 2:
		return (iswalpha(wc));
	case 3:
		return (iswblank(wc));
	case 4:
		return (iswcntrl(wc));
	case 5:
		return (iswdigit(wc));
	case 6:
		return (iswgraph(wc));
	case 7:
		return (iswlower(wc));
	case 8:
		return (iswprint(wc));
	case 9:
		return (iswpunct(wc));
	case 10:
		return (iswspace(wc));
	case 11:
		return (iswupper(wc));
	case 12:
		return (iswxdigit(wc));
	default:
		return (0);
	}
}

wctrans_t wctrans(const char *name)
{
	static const int lower_op = 1;
	static const int upper_op = 2;

	if(name == NULL)
		return (NULL);
	if(strcmp(name, "tolower") == 0)
		return (&lower_op);
	if(strcmp(name, "toupper") == 0)
		return (&upper_op);
	return (NULL);
}

wint_t towctrans(wint_t wc, wctrans_t desc)
{
	if(desc == NULL)
		return (wc);
	if(*desc == 1)
		return (towlower(wc));
	if(*desc == 2)
		return (towupper(wc));
	return (wc);
}
