/*
 * ls -- list directory contents and file status (POSIX-style).
 */

#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/fs.h>
#include <sys/fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <pwd.h>
#include <unistd.h>
#include <string.h>

#define FLG_LONG        (1u << 0)	/* -l */
#define FLG_ONE         (1u << 1)	/* -1 */
#define FLG_COLS        (1u << 2)	/* -C */
#define FLG_ALL         (1u << 3)	/* -a */
#define FLG_ALMOST_ALL  (1u << 4)	/* -A */
#define FLG_DIR_ONLY    (1u << 5)	/* -d */
#define FLG_CLASSIFY    (1u << 6)	/* -F */
#define FLG_HUMAN       (1u << 7)	/* -h */
#define FLG_INODE       (1u << 8)	/* -i */
#define FLG_REVERSE     (1u << 9)	/* -r */
#define FLG_RECURSIVE   (1u << 10)	/* -R */
#define FLG_SORT_SIZE   (1u << 11)	/* -S */
#define FLG_SORT_MTIME  (1u << 12)	/* -t */
#define FLG_KIB         (1u << 13)	/* -k */
#define FLG_NUMERIC_ID  (1u << 14)	/* -n */
#define FLG_NO_OWNER    (1u << 15)	/* -g */
#define FLG_NO_GROUP    (1u << 16)	/* -o */

#ifndef S_IFMT
#define S_IFMT          0170000u
#endif
#ifndef S_IFIFO
#define S_IFIFO         0010000u
#endif
#ifndef S_IFCHR
#define S_IFCHR         0020000u
#endif
#ifndef S_IFDIR
#define S_IFDIR         0040000u
#endif
#ifndef S_IFBLK
#define S_IFBLK         0060000u
#endif
#ifndef S_IFREG
#define S_IFREG         0100000u
#endif
#ifndef S_IFLNK
#define S_IFLNK         0120000u
#endif

#ifndef S_ISREG
#define S_ISREG(m)      (((m) & S_IFMT) == S_IFREG)
#endif
#ifndef S_ISDIR
#define S_ISDIR(m)      (((m) & S_IFMT) == S_IFDIR)
#endif
#ifndef S_ISCHR
#define S_ISCHR(m)      (((m) & S_IFMT) == S_IFCHR)
#endif
#ifndef S_ISBLK
#define S_ISBLK(m)      (((m) & S_IFMT) == S_IFBLK)
#endif
#ifndef S_ISFIFO
#define S_ISFIFO(m)     (((m) & S_IFMT) == S_IFIFO)
#endif
#ifndef S_ISLNK
#define S_ISLNK(m)      (((m) & S_IFMT) == S_IFLNK)
#endif

#ifndef S_ISUID
#define S_ISUID         04000u
#endif
#ifndef S_ISGID
#define S_ISGID         02000u
#endif
#ifndef S_ISVTX
#define S_ISVTX         01000u
#endif

#define TERM_WIDTH      80u
#define COL_GAP         2u

struct ls_entry {
	char name[DIRENT_NAME_MAX + 1u];
	struct stat st;
};

static unsigned int ls_flags = 0u;

static void usage(int err)
{
	FILE *fp = err ? stderr : stdout;

	fprintf(fp,
		"usage: ls [-1aACdFghiklnorRSt] [file ...]\n"
		"  -1          one entry per line\n"
		"  -a          include entries starting with '.' (. and .. included)\n"
		"  -A          include entries starting with '.' except '.' and '..'\n"
		"  -C          multi-column vertical output\n"
		"  -d          list directories themselves, not their contents\n"
		"  -F          append '/' to directories, '@' to symlinks, '|' to FIFOs, '*' to executables\n"
		"  -g          in long format, omit owner column\n"
		"  -h          human-readable sizes (with -l)\n"
		"  -i          print index (inode) number of each file\n"
		"  -k          print sizes in 1024-byte blocks where applicable\n"
		"  -l          long format (mode, links, owner, group, size, name)\n"
		"  -n          numeric UID/GID in long format\n"
		"  -o          in long format, omit group column\n"
		"  -r          reverse sort order\n"
		"  -R          recursively list subdirectories\n"
		"  -S          sort by file size (largest first)\n"
		"  -t          sort by modification time (newest first)\n");
	exit(err ? 1 : 0);
}

static void init_default_mode(void)
{

	if(isatty(1))
		ls_flags |= FLG_COLS;
	else
		ls_flags |= FLG_ONE;
}

static int is_dir_stat(const struct stat *st)
{

	if(S_ISDIR(st->st_mode))
		return (1);
#ifdef T_DIR
	if(st->st_mode == T_DIR)
		return (1);
#endif
	return (0);
}

static int is_chr_stat(const struct stat *st)
{

	if(S_ISCHR(st->st_mode))
		return (1);
#ifdef T_DEVICE
	if(st->st_mode == T_DEVICE)
		return (1);
#endif
	return (0);
}

static char type_char(const struct stat *st)
{

	if(is_dir_stat(st))
		return ('d');
	if(is_chr_stat(st))
		return ('c');
	if(S_ISBLK(st->st_mode))
		return ('b');
	if(S_ISFIFO(st->st_mode))
		return ('p');
	if(S_ISLNK(st->st_mode))
		return ('l');
	if(S_ISREG(st->st_mode))
		return ('-');
	return ('?');
}

static void format_mode(const struct stat *st, char out[11])
{
	unsigned int m = (unsigned int) st->st_mode;

	out[0] = type_char(st);

	out[1] = (m & 0400u) ? 'r' : '-';
	out[2] = (m & 0200u) ? 'w' : '-';
	if(m & S_ISUID)
		out[3] = (m & 0100u) ? 's' : 'S';
	else
		out[3] = (m & 0100u) ? 'x' : '-';

	out[4] = (m & 0040u) ? 'r' : '-';
	out[5] = (m & 0020u) ? 'w' : '-';
	if(m & S_ISGID)
		out[6] = (m & 0010u) ? 's' : 'l';
	else
		out[6] = (m & 0010u) ? 'x' : '-';

	out[7] = (m & 0004u) ? 'r' : '-';
	out[8] = (m & 0002u) ? 'w' : '-';
	if(m & S_ISVTX)
		out[9] = (m & 0001u) ? 't' : 'T';
	else
		out[9] = (m & 0001u) ? 'x' : '-';

	out[10] = '\0';
}

static void format_owner(unsigned int uid, char *out, unsigned int cap)
{
	struct passwd *pw;

	if(cap == 0u)
		return;

	if(!(ls_flags & FLG_NUMERIC_ID)) {
		pw = getpwuid(uid);
		if(pw != NULL && pw->pw_name != NULL && pw->pw_name[0] != '\0') {
			unsigned int n = strlen(pw->pw_name);
			if(n >= cap)
				n = cap - 1u;
			memmove(out, pw->pw_name, n);
			out[n] = '\0';
			return;
		}
	}

	snprintf(out, cap, "%d", (int) uid);
}

static void format_group(unsigned int gid, char *out, unsigned int cap)
{

	if(cap == 0u)
		return;
	snprintf(out, cap, "%d", (int) gid);
}

static char classify_char(const struct stat *st)
{

	if(!(ls_flags & FLG_CLASSIFY))
		return ('\0');
	if(is_dir_stat(st))
		return ('/');
	if(S_ISLNK(st->st_mode))
		return ('@');
	if(S_ISFIFO(st->st_mode))
		return ('|');
	if(!is_dir_stat(st) && !is_chr_stat(st) && !S_ISBLK(st->st_mode) &&
	   ((unsigned int) st->st_mode & 0111u))
		return ('*');
	return ('\0');
}

static void
format_human_size(unsigned long long sz, char *out, unsigned int cap)
{
	static const char suffixes[] = "BKMGT";
	unsigned int idx = 0;
	unsigned long long whole = sz;
	unsigned long long rem = 0;

	while(whole >= 1024u && idx + 1u < sizeof(suffixes) - 1u) {
		rem = whole % 1024u;
		whole /= 1024u;
		idx++;
	}

	if(idx > 0 && whole < 10u) {
		unsigned int tenths =
		    (unsigned int) ((rem * 10u + 512u) / 1024u);
		if(tenths == 10u) {
			whole++;
			tenths = 0;
		}
		if(whole < 10u && cap >= 5u) {
			out[0] = (char) ('0' + (whole % 10u));
			out[1] = '.';
			out[2] = (char) ('0' + tenths);
			out[3] = suffixes[idx];
			out[4] = '\0';
			return;
		}
	}

	if(cap > 0u) {
		int len = 0;
		char tmp[32];
		unsigned long long n = whole;
		int k = 0;

		if(n == 0u)
			tmp[k++] = '0';
		while(n > 0u && k < (int) sizeof(tmp)) {
			tmp[k++] = (char) ('0' + (n % 10u));
			n /= 10u;
		}
		while(k > 0 && len < (int) cap - 2)
			out[len++] = tmp[--k];
		if(len < (int) cap - 1)
			out[len++] = suffixes[idx];
		out[len] = '\0';
	}
}

static int skip_dot_entry(const char *name)
{

	if(strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
		if(ls_flags & FLG_ALL)
			return (0);
		return (1);
	}
	if(name[0] == '.') {
		if((ls_flags & FLG_ALL) || (ls_flags & FLG_ALMOST_ALL))
			return (0);
		return (1);
	}
	return (0);
}

static int cmp_entry(const void *a, const void *b)
{
	const struct ls_entry *ea = (const struct ls_entry *) a;
	const struct ls_entry *eb = (const struct ls_entry *) b;
	int cmp = 0;

	if(ls_flags & FLG_SORT_SIZE) {
		if(ea->st.st_size > eb->st.st_size)
			cmp = -1;
		else if(ea->st.st_size < eb->st.st_size)
			cmp = 1;
		else
			cmp = strcmp(ea->name, eb->name);
	} else if(ls_flags & FLG_SORT_MTIME) {
		if(ea->st.st_mtime > eb->st.st_mtime)
			cmp = -1;
		else if(ea->st.st_mtime < eb->st.st_mtime)
			cmp = 1;
		else
			cmp = strcmp(ea->name, eb->name);
	} else {
		cmp = strcmp(ea->name, eb->name);
	}

	return ((ls_flags & FLG_REVERSE) ? -cmp : cmp);
}

static void
format_label(const struct ls_entry *ent, char *out, unsigned int cap)
{
	char cls = classify_char(&ent->st);
	unsigned int pos = 0;

	if(cap == 0u)
		return;

	if(ls_flags & FLG_INODE) {
		char nbuf[16];
		unsigned int ino = (unsigned int) ent->st.st_ino;
		int k = 0;

		if(ino == 0u)
			nbuf[k++] = '0';
		while(ino > 0u && k < (int) sizeof(nbuf)) {
			nbuf[k++] = (char) ('0' + (ino % 10u));
			ino /= 10u;
		}
		while(k > 0 && pos + 1u < cap)
			out[pos++] = nbuf[--k];
		if(pos + 1u < cap)
			out[pos++] = ' ';
	}

	{
		const char *s = ent->name;
		while(*s != '\0' && pos + 1u < cap)
			out[pos++] = *s++;
	}
	if(cls != '\0' && pos + 1u < cap)
		out[pos++] = cls;
	out[pos] = '\0';
}

static void print_long_entry(const struct ls_entry *ent)
{
	char mode_str[11];
	char owner[32];
	char group[32];
	char hbuf[16];
	char cls = classify_char(&ent->st);
	const char *sz_str;
	char sz_raw[32];
	int show_owner = !(ls_flags & FLG_NO_OWNER);
	int show_group = !(ls_flags & FLG_NO_GROUP);

	format_mode(&ent->st, mode_str);
	format_owner((unsigned int) ent->st.st_uid, owner, sizeof(owner));
	format_group((unsigned int) ent->st.st_gid, group, sizeof(group));

	if(ls_flags & FLG_HUMAN) {
		format_human_size((unsigned long long) ent->st.st_size, hbuf,
				  sizeof(hbuf));
		sz_str = hbuf;
	} else if(ls_flags & FLG_KIB) {
		int kib =
		    (int) (((unsigned long long) ent->st.st_size +
			    1023u) / 1024u);
		snprintf(sz_raw, sizeof(sz_raw), "%d", kib);
		sz_str = sz_raw;
	} else {
		snprintf(sz_raw, sizeof(sz_raw), "%d", (int) ent->st.st_size);
		sz_str = sz_raw;
	}

	if(ls_flags & FLG_INODE)
		printf("%d ", (int) ent->st.st_ino);

	printf("%s %d", mode_str, (int) ent->st.st_nlink);
	if(show_owner)
		printf(" %s", owner);
	if(show_group)
		printf(" %s", group);
	printf(" %s %s", sz_str, ent->name);
	if(cls != '\0')
		printf("%c", cls);
	printf("\n");
}

static void print_entries(struct ls_entry *ents, unsigned int count, int is_dir)
{
	unsigned int idx;
	unsigned long long total_blocks = 0;

	if(count == 0u)
		return;

	if(ls_flags & FLG_LONG) {
		if(is_dir) {
			for(idx = 0; idx < count; idx++)
				total_blocks +=
				    ((unsigned long long) ents[idx].st.st_size +
				     1023u) / 1024u;
			printf("total %d\n", (int) total_blocks);
		}
		for(idx = 0; idx < count; idx++)
			print_long_entry(&ents[idx]);
		return;
	}

	if((ls_flags & FLG_COLS) && !(ls_flags & FLG_ONE)) {
		unsigned int maxw = 1u;
		unsigned int colw;
		unsigned int cols;
		unsigned int rows;
		unsigned int r, c;
		char lbl[DIRENT_NAME_MAX + 32u];

		for(idx = 0; idx < count; idx++) {
			unsigned int len;
			format_label(&ents[idx], lbl, sizeof(lbl));
			len = strlen(lbl);
			if(len > maxw)
				maxw = len;
		}

		colw = maxw + COL_GAP;
		cols = TERM_WIDTH / colw;
		if(cols < 1u)
			cols = 1u;
		if(cols > count)
			cols = count;
		rows = (count + cols - 1u) / cols;

		for(r = 0; r < rows; r++) {
			unsigned int last_in_row = 0;
			for(c = 0; c < cols; c++) {
				if(c * rows + r < count)
					last_in_row = c;
			}
			for(c = 0; c <= last_in_row; c++) {
				unsigned int i = c * rows + r;
				unsigned int len;
				format_label(&ents[i], lbl, sizeof(lbl));
				len = strlen(lbl);
				write(1, lbl, len);
				if(c < last_in_row) {
					unsigned int pad = colw - len;
					while(pad-- > 0u)
						write(1, " ", 1);
				}
			}
			write(1, "\n", 1);
		}
		return;
	}

	for(idx = 0; idx < count; idx++) {
		char lbl[DIRENT_NAME_MAX + 32u];
		format_label(&ents[idx], lbl, sizeof(lbl));
		printf("%s\n", lbl);
	}
}

static void list_dir(const char *path, int show_header, int *first_section)
{
	char buf[512], *p;
	DIR *dirp;
	struct dirent *de;
	struct stat st;
	struct ls_entry *ents = NULL;
	unsigned int count = 0;
	unsigned int cap = 0;
	unsigned int idx;

	if(stat(path, &st) < 0) {
		fprintf(stderr, "ls: cannot stat %s\n", path);
		return;
	}

	if(!is_dir_stat(&st)) {
		fprintf(stderr, "ls: %s: not a directory\n", path);
		return;
	}

	dirp = opendir(path);
	if(dirp == NULL) {
		fprintf(stderr, "ls: cannot open %s\n", path);
		return;
	}

	if(strlen(path) + 1u + DIRENT_NAME_MAX + 1u > sizeof(buf)) {
		fprintf(stderr, "ls: path too long\n");
		closedir(dirp);
		return;
	}

	strcpy(buf, path);
	p = buf + strlen(buf);
	if(p > buf && *(p - 1) != '/')
		*p++ = '/';

	while((de = readdir(dirp)) != NULL) {
		struct ls_entry *next;
		unsigned int nlen = strlen(de->d_name);

		if(skip_dot_entry(de->d_name))
			continue;

		memmove(p, de->d_name, nlen + 1u);
		if(stat(buf, &st) < 0) {
			fprintf(stderr, "ls: cannot stat %s\n", buf);
			continue;
		}

		if(count == cap) {
			unsigned int ncap = (cap == 0u) ? 16u : cap * 2u;
			next = (struct ls_entry *) malloc(ncap * sizeof(*ents));
			if(next == NULL) {
				fprintf(stderr, "ls: out of memory\n");
				if(ents != NULL)
					free(ents);
				closedir(dirp);
				return;
			}
			if(count > 0u)
				memmove(next, ents, count * sizeof(*ents));
			if(ents != NULL)
				free(ents);
			ents = next;
			cap = ncap;
		}

		memmove(ents[count].name, de->d_name, nlen + 1u);
		ents[count].st = st;
		count++;
	}
	closedir(dirp);

	if(count > 1u)
		qsort(ents, count, sizeof(*ents), cmp_entry);

	if(!(*first_section) && (show_header || (ls_flags & FLG_RECURSIVE)))
		write(1, "\n", 1);
	*first_section = 0;

	if(show_header || (ls_flags & FLG_RECURSIVE))
		printf("%s:\n", path);

	print_entries(ents, count, 1);

	if(ls_flags & FLG_RECURSIVE) {
		for(idx = 0; idx < count; idx++) {
			if(is_dir_stat(&ents[idx].st) &&
			   strcmp(ents[idx].name, ".") != 0 &&
			   strcmp(ents[idx].name, "..") != 0) {
				char sub[512];
				unsigned int plen = strlen(path);
				unsigned int nlen = strlen(ents[idx].name);
				int need_slash = (plen > 0u
						  && path[plen - 1u] != '/');

				if(plen + (unsigned int) need_slash + nlen +
				   1u < sizeof(sub)) {
					strcpy(sub, path);
					if(need_slash)
						sub[plen++] = '/';
					sub[plen] = '\0';
					memmove(sub + plen, ents[idx].name,
						nlen + 1u);
					list_dir(sub, 1, first_section);
				}
			}
		}
	}

	if(ents != NULL)
		free(ents);
}

int main(int argc, char *argv[])
{
	int ch;
	int i;
	int first_section = 1;

	init_default_mode();

	while((ch = getopt(argc, argv, "1aACdFghiklnorRSt")) != -1) {
		switch (ch) {
		case '1':
			ls_flags |= FLG_ONE;
			ls_flags &= ~(FLG_LONG | FLG_COLS);
			break;
		case 'a':
			ls_flags |= FLG_ALL;
			break;
		case 'A':
			ls_flags |= FLG_ALMOST_ALL;
			break;
		case 'C':
			ls_flags |= FLG_COLS;
			ls_flags &= ~(FLG_LONG | FLG_ONE);
			break;
		case 'd':
			ls_flags |= FLG_DIR_ONLY;
			break;
		case 'F':
			ls_flags |= FLG_CLASSIFY;
			break;
		case 'g':
			ls_flags |= (FLG_LONG | FLG_NO_OWNER);
			ls_flags &= ~(FLG_ONE | FLG_COLS);
			break;
		case 'h':
			ls_flags |= FLG_HUMAN;
			break;
		case 'i':
			ls_flags |= FLG_INODE;
			break;
		case 'k':
			ls_flags |= FLG_KIB;
			break;
		case 'l':
			ls_flags |= FLG_LONG;
			ls_flags &= ~(FLG_ONE | FLG_COLS);
			break;
		case 'n':
			ls_flags |= (FLG_LONG | FLG_NUMERIC_ID);
			ls_flags &= ~(FLG_ONE | FLG_COLS);
			break;
		case 'o':
			ls_flags |= (FLG_LONG | FLG_NO_GROUP);
			ls_flags &= ~(FLG_ONE | FLG_COLS);
			break;
		case 'r':
			ls_flags |= FLG_REVERSE;
			break;
		case 'R':
			ls_flags |= FLG_RECURSIVE;
			break;
		case 'S':
			ls_flags |= FLG_SORT_SIZE;
			ls_flags &= ~FLG_SORT_MTIME;
			break;
		case 't':
			ls_flags |= FLG_SORT_MTIME;
			ls_flags &= ~FLG_SORT_SIZE;
			break;
		default:
			usage(1);
		}
	}

	argc -= optind;
	argv += optind;

	if(argc == 0) {
		list_dir(".", 0, &first_section);
		exit(0);
	}

	if(ls_flags & FLG_DIR_ONLY) {
		struct ls_entry *fents = NULL;
		unsigned int fcount = 0;

		fents =
		    (struct ls_entry *) malloc((unsigned int) argc *
					       sizeof(*fents));
		if(fents == NULL) {
			fprintf(stderr, "ls: out of memory\n");
			exit(1);
		}
		for(i = 0; i < argc; i++) {
			struct stat st;
			if(stat(argv[i], &st) < 0) {
				fprintf(stderr, "ls: cannot stat %s\n",
					argv[i]);
				continue;
			}
			memmove(fents[fcount].name, argv[i],
				(strlen(argv[i]) < sizeof(fents[fcount].name)) ?
				strlen(argv[i]) +
				1u : sizeof(fents[fcount].name));
			fents[fcount].name[sizeof(fents[fcount].name) - 1u] =
			    '\0';
			fents[fcount].st = st;
			fcount++;
		}
		if(fcount > 1u)
			qsort(fents, fcount, sizeof(*fents), cmp_entry);
		print_entries(fents, fcount, 0);
		free(fents);
		exit(0);
	}

	{
		struct ls_entry *non_dirs = NULL;
		unsigned int nd_count = 0;
		const char **dirs = NULL;
		unsigned int d_count = 0;
		int multi = (argc > 1);

		non_dirs =
		    (struct ls_entry *) malloc((unsigned int) argc *
					       sizeof(*non_dirs));
		dirs =
		    (const char **) malloc((unsigned int) argc * sizeof(*dirs));
		if(non_dirs == NULL || dirs == NULL) {
			fprintf(stderr, "ls: out of memory\n");
			if(non_dirs != NULL)
				free(non_dirs);
			if(dirs != NULL)
				free(dirs);
			exit(1);
		}

		for(i = 0; i < argc; i++) {
			struct stat st;
			if(stat(argv[i], &st) < 0) {
				fprintf(stderr, "ls: cannot stat %s\n",
					argv[i]);
				continue;
			}
			if(is_dir_stat(&st)) {
				dirs[d_count++] = argv[i];
			} else {
				memmove(non_dirs[nd_count].name, argv[i],
					(strlen(argv[i]) <
					 sizeof(non_dirs[nd_count].
						name)) ? strlen(argv[i]) +
					1u : sizeof(non_dirs[nd_count].name));
				non_dirs[nd_count].
				    name[sizeof(non_dirs[nd_count].name) - 1u] =
				    '\0';
				non_dirs[nd_count].st = st;
				nd_count++;
			}
		}

		if(nd_count > 1u)
			qsort(non_dirs, nd_count, sizeof(*non_dirs), cmp_entry);
		if(nd_count > 0u) {
			print_entries(non_dirs, nd_count, 0);
			first_section = 0;
		}
		free(non_dirs);

		for(i = 0; i < (int) d_count; i++)
			list_dir(dirs[i], multi
				 || (nd_count > 0u), &first_section);

		free(dirs);
	}

	exit(0);
}
