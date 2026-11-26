#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include "sys/param.h"
#include "sys/types.h"
#include "sys/stat.h"
#include "sys/fs.h"

#ifndef O_CREATE
#define O_CREATE (O_CREAT | O_RDWR)
#endif

static unsigned long rand_next = 1;
static int opt_quiet = 0;
static long opt_iters = -1;	/* -1 means run until stop condition */
static int opt_workers = 2;
static const char *opt_workdir = "/tmp";

static void usage(FILE *fp, const char *prog)
{
	fprintf(fp,
		"usage: %s [-hq] [-d dir] [-n iters] [-s seed] [-w workers]\n"
		"  -d dir      base directory for test operations (default: /tmp)\n"
		"  -h          display this help message and exit\n"
		"  -n iters    number of iterations per worker (default: unlimited)\n"
		"  -q          suppress periodic worker progress characters\n"
		"  -s seed     initial random seed (default: 1)\n"
		"  -w workers  number of parallel worker processes (default: 2)\n",
		prog ? prog : "grind");
}

static void worker_loop(int worker_idx, unsigned long seed, long max_iters)
{
	int fd = -1;
	static char buf[999];
	char *break0 = (char *) sbrk(0);
	long iters = 0;

	srand((unsigned int) (seed ^ (unsigned long) (worker_idx * 7177 + 31)));

	mkdir("grindir", 0777);
	if(chdir("grindir") != 0) {
		fprintf(stderr, "grind: chdir grindir failed\n");
		exit(1);
	}
	if(chdir(opt_workdir) != 0) {
		fprintf(stderr, "grind: chdir %s failed\n", opt_workdir);
		exit(1);
	}

	while(max_iters < 0 || iters < max_iters) {
		int what;

		iters++;
		if(!opt_quiet && (iters % 500) == 0) {
			char tag = (char) ('A' + (worker_idx % 26));
			(void) write(1, &tag, 1);
		}

		what = rand() % 23;
		if(what == 1) {
			close(open("grindir/../a", O_CREATE, 0666));
		} else if(what == 2) {
			close(open("grindir/../grindir/../b", O_CREATE, 0666));
		} else if(what == 3) {
			unlink("grindir/../a");
		} else if(what == 4) {
			if(chdir("grindir") != 0) {
				fprintf(stderr,
					"grind: chdir grindir failed\n");
				exit(1);
			}
			unlink("../b");
			if(chdir(opt_workdir) != 0) {
				fprintf(stderr, "grind: chdir %s failed\n",
					opt_workdir);
				exit(1);
			}
		} else if(what == 5) {
			if(fd >= 0)
				close(fd);
			fd = open("grindir/../a", O_CREATE, 0666);
		} else if(what == 6) {
			if(fd >= 0)
				close(fd);
			fd = open("grindir/./../b", O_CREATE, 0666);
		} else if(what == 7) {
			if(fd >= 0)
				(void) write(fd, buf, sizeof(buf));
		} else if(what == 8) {
			if(fd >= 0)
				(void) read(fd, buf, sizeof(buf));
		} else if(what == 9) {
			mkdir("grindir/../a", 0777);
			close(open("a/../a/./a", O_CREATE, 0666));
			unlink("a/a");
		} else if(what == 10) {
			mkdir("grindir/../b", 0777);
			close(open("grindir/../b/b", O_CREATE, 0666));
			unlink("b/b");
		} else if(what == 11) {
			unlink("b");
			link("grindir/./../a", "b");
		} else if(what == 12) {
			unlink("grindir/../a");
			link("./b", "grindir/../a");
		} else if(what == 13) {
			int pid = fork();
			if(pid == 0) {
				exit(0);
			} else if(pid < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(1);
			}
			wait(0);
		} else if(what == 14) {
			int pid = fork();
			if(pid == 0) {
				(void) fork();
				(void) fork();
				exit(0);
			} else if(pid < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(1);
			}
			wait(0);
		} else if(what == 15) {
			(void) sbrk(6011);
		} else if(what == 16) {
			char *cur = (char *) sbrk(0);
			if(cur > break0)
				(void) sbrk(-(int) (cur - break0));
		} else if(what == 17) {
			int pid = fork();
			if(pid == 0) {
				close(open("a", O_CREATE, 0666));
				exit(0);
			} else if(pid < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(1);
			}
			if(chdir("grindir/..") != 0) {
				fprintf(stderr, "grind: chdir failed\n");
				exit(1);
			}
			(void) kill(pid, SIGTERM);
			wait(0);
		} else if(what == 18) {
			int pid = fork();
			if(pid == 0) {
				(void) kill(getpid(), SIGTERM);
				exit(0);
			} else if(pid < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(1);
			}
			wait(0);
		} else if(what == 19) {
			int fds[2];
			if(pipe(fds) < 0) {
				fprintf(stderr, "grind: pipe failed\n");
				exit(1);
			}
			int pid = fork();
			if(pid == 0) {
				char c;
				(void) fork();
				(void) fork();
				if(write(fds[1], "x", 1) != 1)
					fprintf(stderr,
						"grind: pipe write failed\n");
				if(read(fds[0], &c, 1) != 1)
					fprintf(stderr,
						"grind: pipe read failed\n");
				exit(0);
			} else if(pid < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(1);
			}
			close(fds[0]);
			close(fds[1]);
			wait(0);
		} else if(what == 20) {
			int pid = fork();
			if(pid == 0) {
				int tfd;
				unlink("a");
				mkdir("a", 0777);
				if(chdir("a") == 0) {
					unlink("../a");
					tfd = open("x", O_CREATE, 0666);
					if(tfd >= 0)
						close(tfd);
					unlink("x");
				}
				exit(0);
			} else if(pid < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(1);
			}
			wait(0);
		} else if(what == 21) {
			int fd1;
			struct stat st;

			unlink("c");
			fd1 = open("c", O_CREATE, 0666);
			if(fd1 < 0) {
				fprintf(stderr, "grind: create c failed\n");
				exit(1);
			}
			if(write(fd1, "x", 1) != 1) {
				fprintf(stderr, "grind: write c failed\n");
				exit(1);
			}
			if(fstat(fd1, &st) != 0) {
				fprintf(stderr, "grind: fstat failed\n");
				exit(1);
			}
			if(st.st_size != 1) {
				fprintf(stderr,
					"grind: fstat reports wrong size %d\n",
					(int) st.st_size);
				exit(1);
			}
			close(fd1);
			unlink("c");
		} else if(what == 22) {
			int aa[2], bb[2];
			int pid1, pid2;
			char outbuf[4] = { 0, 0, 0, 0 };
			int st1 = 0, st2 = 0;

			if(pipe(aa) < 0 || pipe(bb) < 0) {
				fprintf(stderr, "grind: pipe failed\n");
				exit(1);
			}
			pid1 = fork();
			if(pid1 == 0) {
				char *args[3] = { "echo", "hi", 0 };
				close(bb[0]);
				close(bb[1]);
				close(aa[0]);
				close(1);
				if(dup(aa[1]) != 1) {
					fprintf(stderr, "grind: dup failed\n");
					exit(1);
				}
				close(aa[1]);
				exec("grindir/../echo", args);
				fprintf(stderr, "grind: echo: not found\n");
				exit(2);
			} else if(pid1 < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(3);
			}
			pid2 = fork();
			if(pid2 == 0) {
				char *args[2] = { "cat", 0 };
				close(aa[1]);
				close(bb[0]);
				close(0);
				if(dup(aa[0]) != 0) {
					fprintf(stderr, "grind: dup failed\n");
					exit(4);
				}
				close(aa[0]);
				close(1);
				if(dup(bb[1]) != 1) {
					fprintf(stderr, "grind: dup failed\n");
					exit(5);
				}
				close(bb[1]);
				exec("/cat", args);
				fprintf(stderr, "grind: cat: not found\n");
				exit(6);
			} else if(pid2 < 0) {
				fprintf(stderr, "grind: fork failed\n");
				exit(7);
			}
			close(aa[0]);
			close(aa[1]);
			close(bb[1]);
			(void) read(bb[0], outbuf + 0, 1);
			(void) read(bb[0], outbuf + 1, 1);
			(void) read(bb[0], outbuf + 2, 1);
			close(bb[0]);
			wait(&st1);
			wait(&st2);
			if(st1 != 0 || st2 != 0 || strcmp(outbuf, "hi\n") != 0) {
				fprintf(stderr,
					"grind: exec pipeline failed %d %d \"%s\"\n",
					st1, st2, outbuf);
				exit(1);
			}
		}
	}

	if(fd >= 0)
		close(fd);
	exit(0);
}

static int run_round(unsigned long seed, long max_iters, int workers)
{
	int *pids;
	int i;
	int failed = 0;

	if(workers <= 0)
		workers = 1;

	pids = (int *) malloc(sizeof(int) * (size_t) workers);
	if(!pids) {
		fprintf(stderr, "grind: malloc failed\n");
		return 1;
	}

	unlink("a");
	unlink("b");

	for(i = 0; i < workers; i++) {
		int pid = fork();
		if(pid < 0) {
			fprintf(stderr, "grind: fork failed\n");
			failed = 1;
			break;
		}
		if(pid == 0) {
			worker_loop(i, seed, max_iters);
			exit(0);
		}
		pids[i] = pid;
	}

	for(i = 0; i < workers; i++) {
		int st = 0;
		if(pids[i] <= 0)
			continue;
		wait(&st);
		if(st != 0)
			failed = 1;
	}

	if(failed) {
		for(i = 0; i < workers; i++) {
			if(pids[i] > 0)
				(void) kill(pids[i], SIGTERM);
		}
	}

	free(pids);
	return failed ? 1 : 0;
}

int main(int argc, char *argv[])
{
	int ch;

	while((ch = getopt(argc, argv, "d:hn:qs:w:")) != -1) {
		switch (ch) {
		case 'd':
			opt_workdir = optarg;
			break;
		case 'h':
			usage(stdout, argv[0]);
			return 0;
		case 'n':
			opt_iters = atol(optarg);
			if(opt_iters <= 0) {
				fprintf(stderr,
					"grind: invalid iteration count: %s\n",
					optarg);
				usage(stderr, argv[0]);
				return 1;
			}
			break;
		case 'q':
			opt_quiet = 1;
			break;
		case 's':
			rand_next = (unsigned long) atol(optarg);
			break;
		case 'w':
			opt_workers = atoi(optarg);
			if(opt_workers <= 0) {
				fprintf(stderr,
					"grind: invalid worker count: %s\n",
					optarg);
				usage(stderr, argv[0]);
				return 1;
			}
			break;
		default:
			usage(stderr, argv[0]);
			return 1;
		}
	}

	if(optind < argc) {
		fprintf(stderr, "grind: unexpected operand: %s\n",
			argv[optind]);
		usage(stderr, argv[0]);
		return 1;
	}

	if(chdir(opt_workdir) != 0) {
		mkdir(opt_workdir, 0777);
		if(chdir(opt_workdir) != 0) {
			fprintf(stderr, "grind: cannot enter workdir %s\n",
				opt_workdir);
			return 1;
		}
	}

	if(opt_iters > 0) {
		return run_round(rand_next, opt_iters, opt_workers);
	}

	for(;;) {
		int pid = fork();
		if(pid == 0) {
			int rc = run_round(rand_next, -1, opt_workers);
			exit(rc);
		}
		if(pid > 0) {
			int st = 0;
			wait(&st);
			if(st != 0)
				return 1;
		}
		(void) pause();
		rand_next += 1;
	}
}
