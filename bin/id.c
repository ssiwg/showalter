#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <string.h>
#include <pwd.h>

#define MAX_GROUPS 32

static void usage(void)
{
	fprintf(stderr, "usage: id [user]\n");
	fprintf(stderr, "       id -G [-n] [user]\n");
	fprintf(stderr, "       id -g [-nr] [user]\n");
	fprintf(stderr, "       id -u [-nr] [user]\n");
	exit(1);
}

static int parse_uid_num(const char *s, uint *out)
{
	uint v = 0;

	if(!s || *s == '\0')
		return 0;
	for(int i = 0; s[i] != '\0'; i++) {
		if(s[i] < '0' || s[i] > '9')
			return 0;
		v = v * 10 + (uint) (s[i] - '0');
	}
	*out = v;
	return 1;
}

static const char *user_name_for_uid(uint uid, const struct passwd *pw)
{
	if(pw && pw->pw_uid == uid && pw->pw_name && pw->pw_name[0] != '\0')
		return pw->pw_name;
	struct passwd *by_uid = getpwuid(uid);
	if(by_uid && by_uid->pw_name && by_uid->pw_name[0] != '\0')
		return by_uid->pw_name;
	return 0;
}

static void print_id_val(uint id, const char *name, int name_flag)
{
	if(name_flag) {
		if(name && name[0] != '\0')
			printf("%s", name);
		else
			printf("%u", id);
	} else {
		printf("%u", id);
	}
}

static int collect_groups(uint uid, uint primary_gid, uint *gids, int max_gids)
{
	int ngroups = 0;
	struct passwd *pw;

	if(max_gids <= 0)
		return 0;

	gids[ngroups++] = primary_gid;

	setpwent();
	while((pw = getpwent()) != 0) {
		if(pw->pw_uid == uid && pw->pw_gid != primary_gid) {
			int dup = 0;
			for(int i = 0; i < ngroups; i++) {
				if(gids[i] == pw->pw_gid) {
					dup = 1;
					break;
				}
			}
			if(!dup && ngroups < max_gids)
				gids[ngroups++] = pw->pw_gid;
		}
	}
	endpwent();

	return ngroups;
}

int main(int argc, char *argv[])
{
	int g_flag = 0;		/* -G: all different group IDs */
	int g_only = 0;		/* -g: effective group ID only */
	int n_flag = 0;		/* -n: print name instead of numeric ID */
	int r_flag = 0;		/* -r: real ID instead of effective ID */
	int u_flag = 0;		/* -u: effective user ID only */
	int idx = 1;

	while(idx < argc) {
		const char *arg = argv[idx];
		if(arg[0] != '-' || strcmp(arg, "-") == 0)
			break;
		if(strcmp(arg, "--") == 0) {
			idx++;
			break;
		}
		for(int j = 1; arg[j] != '\0'; j++) {
			switch (arg[j]) {
			case 'G':
				g_flag = 1;
				break;
			case 'g':
				g_only = 1;
				break;
			case 'n':
				n_flag = 1;
				break;
			case 'r':
				r_flag = 1;
				break;
			case 'u':
				u_flag = 1;
				break;
			default:
				usage();
			}
		}
		idx++;
	}

	if(argc - idx > 1)
		usage();

	if(g_flag + g_only + u_flag > 1)
		usage();

	if(r_flag && !(g_only || u_flag))
		usage();

	if(n_flag && !(g_flag || g_only || u_flag))
		usage();

	uint uid;
	uint gid;
	const struct passwd *pw = 0;

	if(idx < argc) {
		const char *target = argv[idx];
		pw = getpwnam(target);
		if(pw) {
			uid = pw->pw_uid;
			gid = pw->pw_gid;
		} else {
			uint num_uid;
			if(!parse_uid_num(target, &num_uid)) {
				fprintf(stderr, "id: %s: no such user\n",
					target);
				exit(1);
			}
			pw = getpwuid(num_uid);
			uid = num_uid;
			gid = pw ? pw->pw_gid : 0;
		}
	} else {
		int cur_uid = getuid();
		int cur_gid = getgid();
		if(cur_uid < 0 || cur_gid < 0) {
			fprintf(stderr,
				"id: failed to query current identity\n");
			exit(1);
		}
		uid = (uint) cur_uid;
		gid = (uint) cur_gid;
		pw = getpwuid(uid);
	}

	/* xv6 currently tracks a single uid/gid pair per process; -r uses the same ID. */
	(void) r_flag;

	if(u_flag) {
		print_id_val(uid, user_name_for_uid(uid, pw), n_flag);
		printf("\n");
		exit(0);
	}

	if(g_only) {
		print_id_val(gid, 0, n_flag);
		printf("\n");
		exit(0);
	}

	if(g_flag) {
		uint gids[MAX_GROUPS];
		int ngroups = collect_groups(uid, gid, gids, MAX_GROUPS);
		for(int i = 0; i < ngroups; i++) {
			if(i > 0)
				printf(" ");
			print_id_val(gids[i], 0, n_flag);
		}
		printf("\n");
		exit(0);
	}

	/* Default POSIX format: uid=N(name) gid=N(name) */
	const char *uname = user_name_for_uid(uid, pw);
	printf("uid=%u", uid);
	if(uname && uname[0] != '\0')
		printf("(%s)", uname);

	printf(" gid=%u", gid);
	if(n_flag) {
		/* Kept no-op in default mode per POSIX. */
	}
	printf("\n");
	exit(0);
}
