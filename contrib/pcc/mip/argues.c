/*	$OpenBSD$	*/

#include "config.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "strlist.h"
#include "argues.h"

#ifndef CXXPROGNAME
#define	CXXPROGNAME		"CC"
#endif
#ifndef CPPROGNAME
#define	CPPROGNAME		"cpp"
#endif

#ifndef F_PIC
#define	F_PIC			1
#endif
#ifndef F_pic
#define	F_pic			2
#endif

#ifdef CHAR_UNSIGNED
#define	DEF_XCHAR		1
#else
#define	DEF_XCHAR		0
#endif

#define	match(a, b)		(strcmp((a), (b)) == 0)

extern struct strlist	 preprocessor_flags;
extern struct strlist	 incdirs;
extern struct strlist	 crtdirs;
extern struct strlist	 libdirs;
extern struct strlist	 progdirs;
extern struct strlist	 middle_linker_flags;
extern struct strlist	 inputs;
extern struct strlist	 assembler_flags;
extern struct strlist	 compiler_flags;

extern char	*cat(const char *, const char *);
extern int	 getsuf(char *);
extern void	 errorx(int, const char *, ...);

struct argues	 opts;

static char	**lav;
static int	  lac;

static const char *
base_name(const char *path)
{
	const char *p;

	p = strrchr(path, '/');
	return (p != NULL ? p + 1 : path);
}

void
argues_init(const char *progname)
{
	const char *bn;

	memset(&opts, 0, sizeof(opts));
	opts.xuchar = DEF_XCHAR;

	bn = base_name(progname);
	if (match(bn, CXXPROGNAME))
		opts.cxxflag = 1;
	else if (match(bn, CPPROGNAME)) {
		opts.Eflag = 1;
		opts.cppflag = 1;
	}
}

char *
argues_nxtopt(const char *opt)
{
	if (lac > 1) {
		--lac;
		return (*++lav);
	}
	errorx(8, "missing argument to %s", opt ? opt : "option");
	/* NOTREACHED */
	return (NULL);
}

void
argues_oerror(const char *opt)
{
	fprintf(stderr, "%s: unknown flag %s\n", PACKAGE_TARNAME, opt);
	exit(8);
}

void
argues_parse(int argc, char *argv[])
{
	struct string *s;
	char *argp, *t;
	int dup;

	lav = argv;
	lac = argc;

	while (--lac > 0) {
		argp = *++lav;

		if (*argp != '-' || match(argp, "-")) {
			if (getsuf(argp) == 'o') {
				dup = 0;
				STRLIST_FOREACH(s, &inputs) {
					if (match(argp, s->value))
						dup++;
				}
				if (dup)
					continue;
			}
			strlist_append(&inputs, argp);
			opts.ninput++;
			continue;
		}

		if (argp[2] != '\0') {
			switch (argp[1]) {
			case 'D':
			case 'U':
			case 'I':
			case 'L':
			case 'l':
			case 'O':
			case 'g':
			case 'k':
			case 'R':
				break;
			default:
				argues_oerror(argp);
				break;
			}
		}

		switch (argp[1]) {
		case 'V':
			printf("%s\n", VERSSTR);
			exit(0);
		case 'v':
			printf("%s\n", VERSSTR);
			opts.vflag++;
			break;
		case '#':
			if (match(argp, "-###")) {
				printf("%s\n", VERSSTR);
				opts.vflag++;
				opts.noexec++;
			} else
				argues_oerror(argp);
			break;
		case 'o':
			if (opts.outfile != NULL)
				errorx(8, "too many -o");
			opts.outfile = argues_nxtopt("-o");
			break;
		case 'c':
			opts.cflag++;
			break;
		case 'S':
			opts.Sflag++;
			opts.cflag++;
			break;
		case 'E':
			opts.Eflag++;
			break;
		case 'O':
			if (argp[2] == '\0')
				opts.Oflag = 1;
			else if (argp[3] == '\0' &&
			    isdigit((unsigned char)argp[2]))
				opts.Oflag = argp[2] - '0';
			else
				argues_oerror(argp);
			break;
		case 'g':
			if (argp[2] == '\0')
				opts.gflag++;
			else if (argp[2] == '0' && argp[3] == '\0')
				opts.gflag = 0;
			else
				argues_oerror(argp);
			break;
		case 'k':
			if (argp[2] == '\0')
				opts.kflag = F_pic;
			else if (argp[2] == '1' && argp[3] == '\0')
				opts.kflag = F_pic;
			else if (argp[2] == '2' && argp[3] == '\0')
				opts.kflag = F_PIC;
			else
				argues_oerror(argp);
			break;
		case 'D':
		case 'U':
			strlist_append(&preprocessor_flags, argp);
			if (argp[2] == '\0')
				strlist_append(&preprocessor_flags,
				    argues_nxtopt(argp));
			break;
		case 'I':
			if (argp[2] == '\0')
				strlist_append(&incdirs, argues_nxtopt("-I"));
			else
				strlist_append(&incdirs, argp + 2);
			break;
		case 'L':
		case 'l':
			t = (argp[2] == '\0') ?
			    cat(argp, argues_nxtopt(argp)) : argp;
			strlist_append(&inputs, t);
			break;
		case 'B':
			t = argues_nxtopt("-B");
			strlist_append(&crtdirs, t);
			strlist_append(&libdirs, t);
			strlist_append(&progdirs, t);
			break;
		case 'R':
			t = (argp[2] == '\0') ?
			    cat("-R", argues_nxtopt("-R")) : argp;
			strlist_append(&middle_linker_flags, t);
			break;
		case 't':
			opts.tflag++;
			break;
		case 'p':
			opts.pthreads++;
			break;
		case 'X':
			opts.Xflag++;
			break;
		case 'w':
			strlist_append(&compiler_flags, "-w");
			break;
		default:
			argues_oerror(argp);
			break;
		}
	}
}
