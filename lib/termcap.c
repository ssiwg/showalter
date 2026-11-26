#include <ctype.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <term.h>

char *UP = NULL;
char *BC = NULL;
char PC = '\0';

static int is_ansi = 1;
static char tgoto_buf[64];

static char *copy_str(const char *src, char **area)
{
	size_t len;
	char *dst;

	if(src == NULL)
		return NULL;
	len = strlen(src) + 1;
	if(area != NULL && *area != NULL) {
		dst = *area;
		memcpy(dst, src, len);
		*area += len;
		return dst;
	}
	dst = malloc(len);
	if(dst != NULL)
		memcpy(dst, src, len);
	return dst;
}

int tgetent(char *bp, const char *name)
{
	const char *term = name;

	if(bp != NULL)
		bp[0] = '\0';
	if(term == NULL || *term == '\0')
		term = getenv("TERM");
	if(term == NULL || *term == '\0') {
		is_ansi = 0;
		return 0;
	}
	if(strcmp(term, "dumb") == 0 || strcmp(term, "unknown") == 0) {
		is_ansi = 0;
		return 0;
	}
	is_ansi = 1;
	if(bp != NULL)
		strcpy(bp,
		       "ansi|vt100:co#80:li#24:am:cm=\\E[%i%d;%dH:ce=\\E[K:cl=\\E[H\\E[J:");
	return 1;
}

int tgetnum(const char *id)
{
	const char *env;
	int val;

	if(id == NULL)
		return -1;
	if(strcmp(id, "co") == 0) {
		env = getenv("COLUMNS");
		if(env != NULL && *env != '\0') {
			val = atoi(env);
			if(val > 0)
				return val;
		}
		return 80;
	}
	if(strcmp(id, "li") == 0) {
		env = getenv("LINES");
		if(env != NULL && *env != '\0') {
			val = atoi(env);
			if(val > 0)
				return val;
		}
		return 24;
	}
	return -1;
}

int tgetflag(const char *id)
{
	if(!is_ansi || id == NULL)
		return 0;
	if(strcmp(id, "am") == 0 || strcmp(id, "bs") == 0
	   || strcmp(id, "km") == 0)
		return 1;
	return 0;
}

char *tgetstr(const char *id, char **area)
{
	const char *cap = NULL;

	if(!is_ansi || id == NULL)
		return NULL;

	if(strcmp(id, "cm") == 0)
		cap = "\033[%i%d;%dH";
	else if(strcmp(id, "ce") == 0)
		cap = "\033[K";
	else if(strcmp(id, "cl") == 0)
		cap = "\033[H\033[J";
	else if(strcmp(id, "cd") == 0)
		cap = "\033[J";
	else if(strcmp(id, "ho") == 0)
		cap = "\033[H";
	else if(strcmp(id, "le") == 0 || strcmp(id, "bc") == 0)
		cap = "\b";
	else if(strcmp(id, "nd") == 0)
		cap = "\033[C";
	else if(strcmp(id, "up") == 0)
		cap = "\033[A";
	else if(strcmp(id, "do") == 0)
		cap = "\n";
	else if(strcmp(id, "cr") == 0)
		cap = "\r";
	else if(strcmp(id, "bl") == 0)
		cap = "\a";
	else if(strcmp(id, "so") == 0 || strcmp(id, "md") == 0)
		cap = "\033[1m";
	else if(strcmp(id, "se") == 0 || strcmp(id, "me") == 0)
		cap = "\033[0m";
	else if(strcmp(id, "ti") == 0)
		cap = "\033[?1049h";
	else if(strcmp(id, "te") == 0)
		cap = "\033[?1049l";
	else if(strcmp(id, "ks") == 0 || strcmp(id, "ke") == 0)
		cap = "";

	if(cap == NULL)
		return NULL;
	return copy_str(cap, area);
}

char *tgoto(const char *cap, int col, int row)
{
	char *out = tgoto_buf;
	char *end = tgoto_buf + sizeof(tgoto_buf) - 1;
	int args[2];
	int arg_idx = 0;

	if(cap == NULL) {
		tgoto_buf[0] = '\0';
		return tgoto_buf;
	}

	/* Termcap cm passes (dest_line, dest_col) -> (row, col). */
	args[0] = row;
	args[1] = col;

	while(*cap != '\0' && out < end) {
		if(*cap != '%') {
			*out++ = *cap++;
			continue;
		}
		cap++;
		if(*cap == '\0')
			break;

		switch (*cap) {
		case '%':
			*out++ = '%';
			break;
		case 'i':
			args[0]++;
			args[1]++;
			break;
		case 'd':{
				int n = args[arg_idx < 2 ? arg_idx++ : 1];
				char num[16];
				int i = 0;
				if(n < 0) {
					if(out < end)
						*out++ = '-';
					n = -n;
				}
				do {
					num[i++] = (char) ('0' + (n % 10));
					n /= 10;
				} while(n > 0 && i < (int) sizeof(num));
				while(i > 0 && out < end)
					*out++ = num[--i];
				break;
			}
		case '+':{
				int n = args[arg_idx < 2 ? arg_idx++ : 1];
				cap++;
				if(*cap != '\0')
					*out++ =
					    (char) (n + (unsigned char) *cap);
				break;
			}
		case '.':{
				int n = args[arg_idx < 2 ? arg_idx++ : 1];
				*out++ = (char) n;
				break;
			}
		case 'r':{
				int tmp = args[0];
				args[0] = args[1];
				args[1] = tmp;
				break;
			}
		case '>':{
				int thresh = (unsigned char) cap[1];
				int add = (unsigned char) cap[2];
				int *cur = &args[arg_idx < 2 ? arg_idx : 1];
				if(*cur > thresh)
					*cur += add;
				cap += 2;
				break;
			}
		case 'B':{
				int *cur = &args[arg_idx < 2 ? arg_idx++ : 1];
				*cur = ((*cur / 10) << 4) + (*cur % 10);
				break;
			}
		case 'D':{
				int *cur = &args[arg_idx < 2 ? arg_idx++ : 1];
				*cur = *cur - 2 * (*cur & 15);
				break;
			}
		default:
			*out++ = *cap;
			break;
		}
		if(*cap != '\0')
			cap++;
	}
	*out = '\0';
	return tgoto_buf;
}

int tputs(const char *str, int affcnt, int (*outc)(int))
{
	(void) affcnt;
	if(str == NULL || outc == NULL)
		return 0;
	while(*str != '\0') {
		/* Skip leading numeric padding digits if present. */
		while(isdigit((unsigned char) *str))
			str++;
		if(*str == '*')
			str++;
		if(*str == '\0')
			break;
		(*outc) ((unsigned char) *str);
		str++;
	}
	return 0;
}

void *cur_term = NULL;

int clear_screen(void)
{
	char *cl = tgetstr("cl", NULL);

	if(!cl)
		return -1;
	return tputs(cl, 1, putchar);
}

int setupterm(const char *term, int filedes, int *errret)
{
	int rc;

	(void) filedes;
	rc = tgetent(NULL, term);
	if(rc <= 0) {
		if(errret)
			*errret = rc;
		return -1;
	}
	cur_term = (void *) &is_ansi;
	if(errret)
		*errret = 1;
	return 0;
}

int del_curterm(void *oterm)
{
	(void) oterm;
	cur_term = NULL;
	return 0;
}
