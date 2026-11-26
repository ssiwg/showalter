#include <vis.h>

static int is_cstyle_escape(int c, char *out)
{
	switch (c) {
	case '\n':
		*out = 'n';
		return 1;
	case '\r':
		*out = 'r';
		return 1;
	case '\t':
		*out = 't';
		return 1;
	case '\b':
		*out = 'b';
		return 1;
	case '\a':
		*out = 'a';
		return 1;
	case '\v':
		*out = 'v';
		return 1;
	case '\f':
		*out = 'f';
		return 1;
	case '\\':
		*out = '\\';
		return 1;
	default:
		return 0;
	}
}

static int should_encode(int c, int nextc, int flag)
{
	unsigned char uc = (unsigned char) c;

	if(flag & VIS_SAFE) {
		if(uc == '\n' || uc == '\r' || uc == '\t')
			return 0;
		if(uc >= 0x20 && uc < 0x7f)
			return 0;
		return 1;
	}
	if(uc < 0x20 || uc >= 0x7f)
		return 1;
	if((flag & VIS_SP) && uc == ' ')
		return 1;
	if((flag & VIS_TAB) && uc == '\t')
		return 1;
	if((flag & VIS_NL) && uc == '\n')
		return 1;
	if((flag & VIS_GLOB) &&
	   (uc == '*' || uc == '?' || uc == '[' || uc == '#'))
		return 1;
	if(!(flag & VIS_NOSLASH) && uc == '\\')
		return 1;
	(void) nextc;
	return 0;
}

char *nvis(char *dst, size_t dlen, int c, int flag, int nextc)
{
	char esc;
	unsigned char uc = (unsigned char) c;
	size_t need = 0;

	if(!dst || dlen == 0)
		return 0;

	if(!should_encode(c, nextc, flag)) {
		if(dlen < 2)
			return 0;
		dst[0] = (char) uc;
		dst[1] = '\0';
		return dst + 1;
	}

	if(!(flag & VIS_NOSLASH)) {
		if((flag & VIS_CSTYLE) && is_cstyle_escape(c, &esc)) {
			need = 2;
			if(dlen <= need)
				return 0;
			dst[0] = '\\';
			dst[1] = esc;
			dst[2] = '\0';
			return dst + 2;
		}
		if(!(flag & VIS_OCTAL) && uc < 0x20) {
			need = 2;
			if(dlen <= need)
				return 0;
			dst[0] = '^';
			dst[1] = (char) (uc + '@');
			dst[2] = '\0';
			return dst + 2;
		}
		need = 4;
		if(dlen <= need)
			return 0;
		dst[0] = '\\';
		dst[1] = (char) ('0' + ((uc >> 6) & 7));
		dst[2] = (char) ('0' + ((uc >> 3) & 7));
		dst[3] = (char) ('0' + (uc & 7));
		dst[4] = '\0';
		return dst + 4;
	}

	if(dlen < 2)
		return 0;
	dst[0] = (char) uc;
	dst[1] = '\0';
	return dst + 1;
}

char *vis(char *dst, int c, int flag, int nextc)
{
	return nvis(dst, 16, c, flag, nextc);
}

int strnvis(char *dst, size_t dlen, const char *src, int flag)
{
	char buf[8];
	size_t out_pos = 0;
	const char *p = src;

	if(!dst || !src || dlen == 0)
		return -1;

	while(*p) {
		int nextc = p[1] ? (unsigned char) p[1] : 0;
		char *end =
		    nvis(buf, sizeof(buf), (unsigned char) *p, flag, nextc);
		size_t n;
		if(!end)
			return -1;
		n = (size_t) (end - buf);
		if(out_pos + n >= dlen)
			return -1;
		for(size_t i = 0; i < n; i++)
			dst[out_pos++] = buf[i];
		p++;
	}
	dst[out_pos] = '\0';
	return (int) out_pos;
}

int strvis(char *dst, const char *src, int flag)
{
	return strnvis(dst, (size_t) -1, src, flag);
}

int strvisx(char *dst, const char *src, size_t len, int flag)
{
	char buf[8];
	size_t out_pos = 0;

	if(!dst || !src)
		return -1;

	for(size_t i = 0; i < len; i++) {
		int nextc = (i + 1 < len) ? (unsigned char) src[i + 1] : 0;
		char *end =
		    nvis(buf, sizeof(buf), (unsigned char) src[i], flag, nextc);
		size_t n;
		if(!end)
			return -1;
		n = (size_t) (end - buf);
		for(size_t j = 0; j < n; j++)
			dst[out_pos++] = buf[j];
	}
	dst[out_pos] = '\0';
	return (int) out_pos;
}

int unvis(char *cp, int c, int *astate, int flag)
{
	int state = astate ? *astate : 0;
	unsigned char uc = (unsigned char) c;

	(void) flag;
	if(state == 0) {
		if(c == '\\') {
			if(astate)
				*astate = 1;
			return UNVIS_NOCHAR;
		}
		if(cp)
			*cp = (char) uc;
		return UNVIS_VALID;
	}
	if(state == 1) {
		if(astate)
			*astate = 0;
		if(c >= '0' && c <= '7') {
			if(cp)
				*cp = (char) (c - '0');
			return UNVIS_VALID;
		}
		if(cp) {
			switch (c) {
			case 'n':
				*cp = '\n';
				break;
			case 'r':
				*cp = '\r';
				break;
			case 't':
				*cp = '\t';
				break;
			case 'b':
				*cp = '\b';
				break;
			case 'a':
				*cp = '\a';
				break;
			case 'v':
				*cp = '\v';
				break;
			case 'f':
				*cp = '\f';
				break;
			case '\\':
				*cp = '\\';
				break;
			default:
				*cp = (char) uc;
				break;
			}
		}
		return UNVIS_VALID;
	}
	return UNVIS_SYNBAD;
}

int strnunvis(char *dst, size_t dlen, const char *src)
{
	int state = 0;
	size_t out_pos = 0;
	const char *p = src;

	if(!dst || !src || dlen == 0)
		return -1;

	while(*p) {
		char ch = 0;
		int rc = unvis(&ch, (unsigned char) *p, &state, 0);
		if(rc == UNVIS_VALID) {
			if(out_pos + 1 >= dlen)
				return -1;
			dst[out_pos++] = ch;
		} else if(rc < 0) {
			return -1;
		}
		p++;
	}
	dst[out_pos] = '\0';
	return (int) out_pos;
}

int strunvis(char *dst, const char *src)
{
	return strnunvis(dst, (size_t) -1, src);
}

int stravis(char **outp, const char *src, int flag)
{
	size_t len;
	size_t cap;
	char *buf;
	int n;

	if(!outp || !src)
		return -1;
	len = 0;
	while(src[len] != '\0')
		len++;
	cap = len * 4 + 1;
	buf = (char *) malloc(cap);
	if(!buf)
		return -1;
	n = strnvis(buf, cap, src, flag);
	if(n < 0) {
		free(buf);
		return -1;
	}
	*outp = buf;
	return n;
}
