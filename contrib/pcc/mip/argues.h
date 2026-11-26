/*	$OpenBSD$	*/

#ifndef _ARGUES_H_
#define _ARGUES_H_

struct strlist;

/* Parsed driver option state */
struct argues {
	char		*outfile;
	const char	*fname;
	int		 Sflag;
	int		 cflag;
	int		 gflag;
	int		 vflag;
	int		 noexec;
	int		 tflag;
	int		 Eflag;
	int		 Oflag;
	int		 kflag;
	int		 Xflag;
	int		 nostartfiles;
	int		 Bstatic;
	int		 shared;
	int		 nostdinc;
	int		 nostdlib;
	int		 pthreads;
	int		 xuchar;
	int		 cxxflag;
	int		 cppflag;
	int		 printprogname;
	int		 printfilename;
	int		 printsearchdirs;
	int		 ninput;
};

extern struct argues	 opts;

void	 argues_init(const char *progname);
void	 argues_parse(int argc, char *argv[]);
char	*argues_nxtopt(const char *opt);
void	 argues_oerror(const char *opt);

#endif /* !_ARGUES_H_ */
