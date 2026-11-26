/*-
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef PS_MAX_PROCS
#define PS_MAX_PROCS 64
#endif

#ifndef PS_COMM_LEN
#define PS_COMM_LEN 32
#endif

#ifndef PS_TTY_LEN
#define PS_TTY_LEN 16
#endif

struct kps_info {
	int pid;
	int ppid;
	int uid;
	int state;
	uint64 vsz_kb;
	uint64 rss_kb;
	uint64 ticks;
	char tty[PS_TTY_LEN];
	char comm[PS_COMM_LEN];
};

int ps_snapshot(struct kps_info *buf, int max) __attribute__((weak));

struct ps_opts {
	int all_users;
	int include_orphans;
	int long_fmt;
	int user_fmt;
	int no_header;
	int target_pid;
};

static void usage(void)
{
	fprintf(stderr, "usage: ps [-axluh] [-p pid]\n");
	exit(1);
}

static char state_to_bsd_char(int state)
{
	switch (state) {
	case 3:		/* RUNNABLE */
	case 4:		/* RUNNING */
		return 'R';
	case 2:		/* SLEEPING */
		return 'S';
	case 5:		/* ZOMBIE */
		return 'Z';
	case 1:		/* USED */
		return 'W';
	default:
		return '?';
	}
}

static void format_time(uint64 ticks, char *buf, size_t len)
{
	uint64 total_sec = ticks / 100;
	uint64 mins = total_sec / 60;
	uint64 secs = total_sec % 60;
	uint64 tenths = (ticks % 100) / 10;

	snprintf(buf, len, "%llu:%02llu.%llu",
		 (unsigned long long) mins,
		 (unsigned long long) secs, (unsigned long long) tenths);
}

static void user_label(int uid, char *buf, size_t len)
{
	if(uid == 0) {
		snprintf(buf, len, "root");
		return;
	}
	snprintf(buf, len, "%d", uid);
}

static int collect_fallback_self(struct kps_info *out)
{
	int pid = getpid();
	int uid = (int) getuid();
	struct stat st;

	memset(out, 0, sizeof(*out));
	out->pid = pid > 0 ? pid : 1;
	out->ppid = out->pid > 1 ? 1 : 0;
	out->uid = uid;
	out->state = 4;
	out->vsz_kb = 0;
	out->rss_kb = 0;
	out->ticks = 0;

	if(fstat(0, &st) == 0 && S_ISCHR(st.st_mode))
		snprintf(out->tty, sizeof(out->tty), "con");
	else
		snprintf(out->tty, sizeof(out->tty), "?");

	snprintf(out->comm, sizeof(out->comm), "ps");
	return 1;
}

static int collect_procs(struct kps_info *table, int max)
{
	int n = 0;

	if(ps_snapshot != NULL) {
		n = ps_snapshot(table, max);
		if(n > 0)
			return n;
	}

	return collect_fallback_self(&table[0]);
}

static int
should_show(const struct kps_info *p, const struct ps_opts *opts, int self_uid)
{
	int has_tty = (p->tty[0] != '\0' && strcmp(p->tty, "?") != 0);

	if(p->state == 0 || p->pid <= 0)
		return 0;

	if(opts->target_pid > 0)
		return p->pid == opts->target_pid;

	if(!opts->include_orphans && !has_tty)
		return 0;

	if(!opts->all_users && p->uid != self_uid && self_uid != 0)
		return 0;

	return 1;
}

static void print_header(const struct ps_opts *opts)
{
	if(opts->no_header)
		return;

	if(opts->long_fmt) {
		printf("%5s %5s %5s %6s %6s %-4s %-6s %8s %s\n",
		       "UID", "PID", "PPID", "VSZ", "RSS", "STAT", "TTY",
		       "TIME", "COMMAND");
	} else if(opts->user_fmt) {
		printf("%-8s %5s %-4s %-6s %8s %s\n",
		       "USER", "PID", "STAT", "TTY", "TIME", "COMMAND");
	} else {
		printf("%5s %-6s %-4s %8s %s\n",
		       "PID", "TTY", "STAT", "TIME", "COMMAND");
	}
}

static void print_entry(const struct kps_info *p, const struct ps_opts *opts)
{
	char tbuf[16];
	char ubuf[16];
	char st = state_to_bsd_char(p->state);
	const char *tty = (p->tty[0] != '\0') ? p->tty : "?";
	const char *comm = (p->comm[0] != '\0') ? p->comm : "<unknown>";

	format_time(p->ticks, tbuf, sizeof(tbuf));

	if(opts->long_fmt) {
		printf("%5d %5d %5d %6llu %6llu %-4c %-6s %8s %s\n",
		       p->uid,
		       p->pid,
		       p->ppid,
		       (unsigned long long) p->vsz_kb,
		       (unsigned long long) p->rss_kb, st, tty, tbuf, comm);
	} else if(opts->user_fmt) {
		user_label(p->uid, ubuf, sizeof(ubuf));
		printf("%-8s %5d %-4c %-6s %8s %s\n",
		       ubuf, p->pid, st, tty, tbuf, comm);
	} else {
		printf("%5d %-6s %-4c %8s %s\n", p->pid, tty, st, tbuf, comm);
	}
}

static void
parse_flag_cluster(const char *s, struct ps_opts *opts, int argc,
		   char **argv, int *arg_idx)
{
	for(size_t i = 0; s[i] != '\0'; i++) {
		switch (s[i]) {
		case 'a':
			opts->all_users = 1;
			break;
		case 'x':
			opts->include_orphans = 1;
			break;
		case 'l':
			opts->long_fmt = 1;
			break;
		case 'u':
			opts->user_fmt = 1;
			break;
		case 'h':
			opts->no_header = 1;
			break;
		case 'p':
			if(s[i + 1] != '\0') {
				opts->target_pid = atoi(s + i + 1);
				return;
			}
			if(*arg_idx + 1 >= argc)
				usage();
			(*arg_idx)++;
			opts->target_pid = atoi(argv[*arg_idx]);
			return;
		default:
			usage();
		}
	}
}

int main(int argc, char *argv[])
{
	struct ps_opts opts;
	struct kps_info procs[PS_MAX_PROCS];
	int count;
	int self_uid = (int) getuid();

	memset(&opts, 0, sizeof(opts));

	for(int i = 1; i < argc; i++) {
		const char *arg = argv[i];
		if(arg[0] == '-') {
			if(arg[1] == '\0')
				usage();
			parse_flag_cluster(arg + 1, &opts, argc, argv, &i);
		} else {
			parse_flag_cluster(arg, &opts, argc, argv, &i);
		}
	}

	if(opts.target_pid < 0)
		usage();

	count = collect_procs(procs, PS_MAX_PROCS);
	print_header(&opts);

	for(int i = 0; i < count; i++) {
		if(should_show(&procs[i], &opts, self_uid))
			print_entry(&procs[i], &opts);
	}

	return 0;
}
