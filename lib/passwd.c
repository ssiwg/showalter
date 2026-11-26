#include <sys/types.h>
#include <sys/fcntl.h>
#include <unistd.h>
#include <string.h>
#include <pwd.h>
#include <grp.h>

#define PASSWD_PATH    "/etc/passwd"
#define GROUP_PATH     "/etc/group"
#define LINE_MAX_LEN   512
#define IO_BUF_SIZE    512
#define GR_MEM_MAX     64

struct line_reader {
	int fd;
	const char *path;
	char iobuf[IO_BUF_SIZE];
	int io_pos;
	int io_len;
};

static void lr_close(struct line_reader *lr)
{
	if(lr->fd >= 0) {
		close(lr->fd);
		lr->fd = -1;
	}
	lr->io_pos = 0;
	lr->io_len = 0;
}

static void lr_rewind(struct line_reader *lr)
{
	lr_close(lr);
	lr->fd = open(lr->path, O_RDONLY);
}

static int lr_getchar(struct line_reader *lr, char *out)
{
	if(lr->io_pos >= lr->io_len) {
		int n;
		if(lr->fd < 0)
			return -1;
		n = read(lr->fd, lr->iobuf, sizeof(lr->iobuf));
		if(n <= 0) {
			lr->io_pos = 0;
			lr->io_len = 0;
			return -1;
		}
		lr->io_pos = 0;
		lr->io_len = n;
	}
	*out = lr->iobuf[lr->io_pos++];
	return 0;
}

/*
 * Read one logical line into buf (up to max - 1 chars).
 * Returns line length (>= 0), or -1 on EOF / error.
 * If a line exceeds max - 1 chars, drains to '\n' or EOF so the next
 * read starts cleanly at the next line.
 */
static int lr_readline(struct line_reader *lr, char *buf, int max)
{
	int len = 0;
	int truncated = 0;
	char c;

	if(max <= 0)
		return -1;

	while(lr_getchar(lr, &c) == 0) {
		if(c == '\n')
			break;
		if(c == '\r')
			continue;
		if(len < max - 1) {
			buf[len++] = c;
		} else {
			truncated = 1;
		}
	}

	if(len == 0 && !truncated && c != '\n') {
		/* Check if any bytes were read at all */
		buf[0] = '\0';
		return -1;
	}

	buf[len] = '\0';
	return len;
}

static char *trim_leading_ws(char *s)
{
	while(*s == ' ' || *s == '\t')
		s++;
	return s;
}

static uint parse_uint(const char *s)
{
	uint v = 0;
	if(!s)
		return 0;
	s = trim_leading_ws((char *) s);
	while(*s >= '0' && *s <= '9') {
		v = v * 10u + (uint) (*s - '0');
		s++;
	}
	return v;
}

/*
 * Split s in-place on up to (max_fields - 1) colons.
 * Returns number of fields found.
 */
static int split_colons(char *s, char **fields, int max_fields)
{
	int n = 0;
	if(!s || max_fields <= 0)
		return 0;
	fields[n++] = s;
	while(*s != '\0' && n < max_fields) {
		if(*s == ':') {
			*s = '\0';
			fields[n++] = s + 1;
		}
		s++;
	}
	return n;
}

static struct line_reader pw_lr = { -1, PASSWD_PATH, { 0 }, 0, 0 };

static char pw_line[LINE_MAX_LEN];
static struct passwd pw_entry;

void setpwent(void)
{
	lr_rewind(&pw_lr);
}

void endpwent(void)
{
	lr_close(&pw_lr);
}

struct passwd *getpwent(void)
{
	if(pw_lr.fd < 0) {
		setpwent();
		if(pw_lr.fd < 0)
			return 0;
	}

	for(;;) {
		char *line;
		char *fields[8];
		int nfields;

		if(lr_readline(&pw_lr, pw_line, sizeof(pw_line)) < 0)
			return 0;

		line = trim_leading_ws(pw_line);
		if(line[0] == '\0' || line[0] == '#')
			continue;

		/* Standard passwd line has exactly 7 colon-separated fields */
		nfields = split_colons(line, fields, 8);
		if(nfields != 7)
			continue;
		if(fields[0][0] == '\0' || fields[2][0] == '\0'
		   || fields[3][0] == '\0')
			continue;

		pw_entry.pw_name = fields[0];
		pw_entry.pw_passwd = fields[1];
		pw_entry.pw_uid = parse_uint(fields[2]);
		pw_entry.pw_gid = parse_uint(fields[3]);
		pw_entry.pw_gecos = fields[4];
		pw_entry.pw_dir = fields[5];
		pw_entry.pw_shell = fields[6];
		return &pw_entry;
	}
}

struct passwd *getpwnam(const char *name)
{
	struct passwd *pw;
	if(!name || name[0] == '\0')
		return 0;
	setpwent();
	while((pw = getpwent()) != 0) {
		if(strcmp(pw->pw_name, name) == 0) {
			endpwent();
			return pw;
		}
	}
	endpwent();
	return 0;
}

struct passwd *getpwuid(uint uid)
{
	struct passwd *pw;
	setpwent();
	while((pw = getpwent()) != 0) {
		if(pw->pw_uid == uid) {
			endpwent();
			return pw;
		}
	}
	endpwent();
	return 0;
}

static struct line_reader gr_lr = { -1, GROUP_PATH, { 0 }, 0, 0 };

static char gr_line[LINE_MAX_LEN];
static char *gr_mem_list[GR_MEM_MAX];
static struct group gr_entry;

static int parse_group_members(char *mem_str, char **out_mem, int max_mem)
{
	int count = 0;
	char *p;

	if(!mem_str || *mem_str == '\0' || max_mem <= 1) {
		if(max_mem > 0)
			out_mem[0] = 0;
		return 0;
	}

	p = mem_str;
	out_mem[count++] = p;

	while(*p != '\0' && count < max_mem - 1) {
		if(*p == ',') {
			*p = '\0';
			if(*(p + 1) != '\0')
				out_mem[count++] = p + 1;
		}
		p++;
	}

	out_mem[count] = 0;
	return count;
}

void setgrent(void)
{
	lr_rewind(&gr_lr);
}

void endgrent(void)
{
	lr_close(&gr_lr);
}

struct group *getgrent(void)
{
	if(gr_lr.fd < 0) {
		setgrent();
		if(gr_lr.fd < 0)
			return 0;
	}

	for(;;) {
		char *line;
		char *fields[5];
		int nfields;

		if(lr_readline(&gr_lr, gr_line, sizeof(gr_line)) < 0)
			return 0;

		line = trim_leading_ws(gr_line);
		if(line[0] == '\0' || line[0] == '#')
			continue;

		/* Standard group line has 4 colon-separated fields: name:passwd:gid:members */
		nfields = split_colons(line, fields, 5);
		if(nfields != 4)
			continue;
		if(fields[0][0] == '\0' || fields[2][0] == '\0')
			continue;

		gr_entry.gr_name = fields[0];
		gr_entry.gr_passwd = fields[1];
		gr_entry.gr_gid = parse_uint(fields[2]);
		parse_group_members(fields[3], gr_mem_list, GR_MEM_MAX);
		gr_entry.gr_mem = gr_mem_list;
		return &gr_entry;
	}
}

struct group *getgrnam(const char *name)
{
	struct group *gr;
	if(!name || name[0] == '\0')
		return 0;
	setgrent();
	while((gr = getgrent()) != 0) {
		if(strcmp(gr->gr_name, name) == 0) {
			endgrent();
			return gr;
		}
	}
	endgrent();
	return 0;
}

struct group *getgrgid(uint gid)
{
	struct group *gr;
	setgrent();
	while((gr = getgrent()) != 0) {
		if(gr->gr_gid == gid) {
			endgrent();
			return gr;
		}
	}
	endgrent();
	return 0;
}
