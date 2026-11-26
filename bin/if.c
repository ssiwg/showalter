/*
 * sh: Thompson-compatible shell with /etc/glob delegation.
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define GLOB_PATH   "/etc/glob"
#define MAX_LINE    512
#define MAX_TOKENS  64
#define MAX_CMDS    16
#define MAX_ARGS    32

struct cmd {
	char *argv[MAX_ARGS];
	int argc;
	char *infile;
	char *outfile;
	int append;
	int bg;
	int has_glob;
};

static int has_glob_chars(const char *s)
{
	for(; *s; s++) {
		if(*s == '*' || *s == '?' || *s == '[')
			return (1);
	}
	return (0);
}

static int read_cmd_line(char *buf, int cap)
{
	int n = 0;
	char c;

	while(n < cap - 1) {
		int r = read(0, &c, 1);
		if(r < 0)
			return (-1);
		if(r == 0)
			return (n > 0 ? 1 : 0);
		if(c == '\n')
			break;
		if(c == '\r')
			continue;
		if(c == '\b' || c == 127) {
			if(n > 0) {
				n--;
				write(1, "\b \b", 3);
			}
			continue;
		}
		buf[n++] = c;
	}
	buf[n] = '\0';
	return (1);
}

static int tokenize(char *line, char **toks, int max_toks)
{
	int n = 0;
	char *p = line;

	while(*p && n < max_toks - 1) {
		while(*p == ' ' || *p == '\t')
			p++;
		if(!*p || *p == '#')
			break;

		if(*p == '|' || *p == ';' || *p == '&' || *p == '<') {
			toks[n++] = p;
			if(*p) {
				char *next = p + 1;
				*p = '\0';
				p = next;
			}
			continue;
		}

		if(*p == '>') {
			toks[n++] = p;
			if(p[1] == '>') {
				p[1] = '\0';
				p += 2;
			} else {
				*p = '\0';
				p += 1;
			}
			continue;
		}

		if(*p == '"' || *p == '\'') {
			char q = *p++;
			toks[n++] = p;
			while(*p && *p != q)
				p++;
			if(*p == q)
				*p++ = '\0';
			continue;
		}

		toks[n++] = p;
		while(*p && *p != ' ' && *p != '\t' &&
		      *p != '|' && *p != ';' && *p != '&' &&
		      *p != '<' && *p != '>' && *p != '#')
			p++;
		if(*p == '#') {
			*p = '\0';
			break;
		}
		if(*p)
			*p++ = '\0';
	}
	toks[n] = NULL;
	return (n);
}

static void exec_cmd_image(struct cmd *c)
{
	char *gargv[MAX_ARGS + 2];
	int i, gi = 0;

	if(c->infile) {
		int fd = open(c->infile, O_RDONLY);
		if(fd < 0) {
			printf("sh: cannot open %s\n", c->infile);
			exit(1);
		}
		close(0);
		dup(fd);
		close(fd);
	}

	if(c->outfile) {
		int flags =
		    O_WRONLY | O_CREAT | (c->append ? O_APPEND : O_TRUNC);
		int fd = open(c->outfile, flags);
		if(fd < 0) {
			printf("sh: cannot create %s\n", c->outfile);
			exit(1);
		}
		close(1);
		dup(fd);
		close(fd);
	}

	if(c->has_glob) {
		struct stat st;
		if(stat(GLOB_PATH, &st) == 0) {
			gargv[gi++] = GLOB_PATH;
			for(i = 0; i < c->argc && gi < MAX_ARGS + 1; i++)
				gargv[gi++] = c->argv[i];
			gargv[gi] = NULL;
			exec(GLOB_PATH, gargv);
		}
	}

	exec(c->argv[0], c->argv);
	printf("sh: %s: not found\n", c->argv[0]);
	exit(1);
}

static void run_pipeline(struct cmd *cmds, int ncmds)
{
	int i, pid;
	int prev_read = -1;
	int pfd[2];

	for(i = 0; i < ncmds; i++) {
		int has_next = (i + 1 < ncmds);

		if(has_next && pipe(pfd) < 0) {
			printf("sh: pipe failed\n");
			return;
		}

		pid = fork();
		if(pid < 0) {
			printf("sh: fork failed\n");
			return;
		}

		if(pid == 0) {
			if(prev_read >= 0) {
				close(0);
				dup(prev_read);
				close(prev_read);
			}
			if(has_next) {
				close(pfd[0]);
				close(1);
				dup(pfd[1]);
				close(pfd[1]);
			}
			exec_cmd_image(&cmds[i]);
		}

		if(prev_read >= 0)
			close(prev_read);
		if(has_next) {
			close(pfd[1]);
			prev_read = pfd[0];
		} else {
			prev_read = -1;
		}
	}

	if(!cmds[ncmds - 1].bg) {
		for(i = 0; i < ncmds; i++)
			wait((int *) 0);
	}
}

static void eval_tokens(char **toks, int ntoks)
{
	struct cmd cmds[MAX_CMDS];
	int ncmds = 0;
	int idx = 0;

	memset(cmds, 0, sizeof(cmds));
	cmds[0].argc = 0;

	while(idx < ntoks) {
		char *t = toks[idx];

		if(strcmp(t, ";") == 0 || strcmp(t, "&") == 0) {
			int is_bg = (strcmp(t, "&") == 0);
			if(cmds[ncmds].argc > 0) {
				cmds[ncmds].bg = is_bg;
				ncmds++;
				if(ncmds >= MAX_CMDS)
					break;
				memset(&cmds[ncmds], 0, sizeof(cmds[ncmds]));
			}
			if(is_bg && ncmds > 0) {
				run_pipeline(cmds, ncmds);
				ncmds = 0;
				memset(&cmds[0], 0, sizeof(cmds[0]));
			}
			idx++;
			continue;
		}

		if(strcmp(t, "|") == 0) {
			if(cmds[ncmds].argc > 0 && ncmds + 1 < MAX_CMDS) {
				ncmds++;
				memset(&cmds[ncmds], 0, sizeof(cmds[ncmds]));
			}
			idx++;
			continue;
		}

		if(strcmp(t, "<") == 0) {
			if(idx + 1 < ntoks) {
				cmds[ncmds].infile = toks[++idx];
			}
			idx++;
			continue;
		}

		if(strcmp(t, ">") == 0 || strcmp(t, ">>") == 0) {
			int app = (strcmp(t, ">>") == 0);
			if(idx + 1 < ntoks) {
				cmds[ncmds].outfile = toks[++idx];
				cmds[ncmds].append = app;
			}
			idx++;
			continue;
		}

		if(cmds[ncmds].argc < MAX_ARGS - 1) {
			if(has_glob_chars(t))
				cmds[ncmds].has_glob = 1;
			cmds[ncmds].argv[cmds[ncmds].argc++] = t;
			cmds[ncmds].argv[cmds[ncmds].argc] = NULL;
		}
		idx++;
	}

	if(cmds[ncmds].argc > 0)
		ncmds++;

	if(ncmds > 0) {
		if(ncmds == 1 && strcmp(cmds[0].argv[0], "exit") == 0)
			exit(0);
		if(ncmds == 1 && (strcmp(cmds[0].argv[0], "chdir") == 0 ||
				  strcmp(cmds[0].argv[0], "cd") == 0)) {
			const char *dir =
			    cmds[0].argc > 1 ? cmds[0].argv[1] : "/";
			if(chdir(dir) < 0)
				printf("sh: cannot cd %s\n", dir);
			return;
		}
		run_pipeline(cmds, ncmds);
	}
}

int main(int argc, char *argv[])
{
	char line[MAX_LINE];
	char *toks[MAX_TOKENS];
	int interactive = isatty(0);
	int r;

	(void) argc;
	(void) argv;

	for(;;) {
		if(interactive)
			write(1, "@ ", 2);
		r = read_cmd_line(line, sizeof(line));
		if(r <= 0)
			break;
		int ntoks = tokenize(line, toks, MAX_TOKENS);
		if(ntoks > 0)
			eval_tokens(toks, ntoks);
	}
	return (0);
}
