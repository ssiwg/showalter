#include <sys/types.h>
#include <stdio.h>
#include <sys/fcntl.h>
#include <unistd.h>
#include <unistd.h>
#include <string.h>
#include <pwd.h>
#include <crypt.h>

#define PASSWD_PATH	"/etc/passwd"
#define NAME_MAX	32
#define PASS_MAX	40
#define PASSWD_CAP	1024

enum passwd_algo {
	PALGO_1321 = 0,
	PALGO_3174,
	PALGO_163
};

static char passwd_buf[PASSWD_CAP];

extern char *getenv(const char *name);

static void usage(void)
{
	fprintf(stderr, "usage: passwd [-1321|-3174|-163] [user]\n");
	exit(1);
}

static int parse_algo(const char *arg, enum passwd_algo *algo)
{
	if(strcmp(arg, "-1321") == 0) {
		*algo = PALGO_1321;
		return 1;
	}
	if(strcmp(arg, "-3174") == 0) {
		*algo = PALGO_3174;
		return 1;
	}
	if(strcmp(arg, "-163") == 0) {
		*algo = PALGO_163;
		return 1;
	}
	return 0;
}

static enum passwd_algo algo_from_env(void)
{
	const char *env = getenv("passwd_algo");

	if(!env)
		return PALGO_1321;
	if(strcmp(env, "RFC3174") == 0 || strcmp(env, "sha1") == 0)
		return PALGO_3174;
	if(strcmp(env, "RFC163") == 0 || strcmp(env, "sha0") == 0)
		return PALGO_163;
	return PALGO_1321;
}

static int read_secret(char *buf, int max)
{
	int i = 0;
	char c;

	while(i < max - 1) {
		int n = read(0, &c, 1);
		if(n <= 0)
			return (i == 0) ? -1 : i;
		if(c == '\r' || c == '\n') {
			printf("\n");
			break;
		}
		if(c == '\b' || c == 127) {
			if(i > 0)
				i--;
			continue;
		}
		buf[i++] = c;
	}
	buf[i] = '\0';
	return i;
}

static int write_all(int fd, const void *buf, int len)
{
	const char *p = buf;
	int off = 0;

	while(off < len) {
		int w = write(fd, p + off, len - off);
		if(w <= 0)
			return -1;
		off += w;
	}
	return 0;
}

static void
build_salt(const char *user, enum passwd_algo algo, uint nonce, char out[24])
{
	static const char b64[] =
	    "./0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
	char seed[9];
	uint h = 2166136261u ^ nonce;
	int i;

	for(i = 0; user[i]; i++) {
		h ^= (uint) (unsigned char) user[i];
		h *= 16777619u;
	}
	for(i = 0; i < 8; i++) {
		h = (h * 1103515245u + 12345u) ^ (uint) (i * 2654435761u);
		seed[i] = b64[(h >> 16) & 0x3fU];
	}
	seed[8] = '\0';

	if(algo == PALGO_3174)
		snprintf(out, 24, "$sha1$%s$", seed);
	else if(algo == PALGO_163)
		snprintf(out, 24, "$sha0$%s$", seed);
	else
		snprintf(out, 24, "$1$%s$", seed);
}

static int update_passwd(const char *user, const char *hash)
{
	int fd, n = 0, found = 0, pos = 0;
	char line[128];

	fd = open(PASSWD_PATH, O_RDONLY);
	if(fd < 0) {
		fprintf(stderr, "passwd: open %s failed\n", PASSWD_PATH);
		return -1;
	}
	while(n < (int) sizeof(passwd_buf) - 1) {
		int r =
		    read(fd, passwd_buf + n, (int) sizeof(passwd_buf) - 1 - n);
		if(r < 0) {
			close(fd);
			fprintf(stderr, "passwd: read %s failed\n",
				PASSWD_PATH);
			return -1;
		}
		if(r == 0)
			break;
		n += r;
	}
	close(fd);
	passwd_buf[n] = '\0';

	unlink(PASSWD_PATH);
	fd = open(PASSWD_PATH, O_WRONLY | O_CREATE);
	if(fd < 0) {
		fprintf(stderr, "passwd: create %s failed\n", PASSWD_PATH);
		return -1;
	}

	while(pos < n) {
		int l = 0;

		while(pos < n && passwd_buf[pos] != '\n' &&
		      l < (int) sizeof(line) - 1)
			line[l++] = passwd_buf[pos++];
		line[l] = '\0';
		if(pos < n && passwd_buf[pos] == '\n')
			pos++;

		char *c1 = strchr(line, ':');
		if(c1) {
			*c1 = '\0';
			char *c2 = strchr(c1 + 1, ':');
			if(c2 && strcmp(line, user) == 0) {
				if(write_all(fd, line, strlen(line)) < 0 ||
				   write_all(fd, ":", 1) < 0 ||
				   write_all(fd, hash, strlen(hash)) < 0 ||
				   write_all(fd, c2, strlen(c2)) < 0 ||
				   write_all(fd, "\n", 1) < 0) {
					close(fd);
					return -1;
				}
				found = 1;
				continue;
			}
			*c1 = ':';
		}

		if(write_all(fd, line, strlen(line)) < 0 ||
		   write_all(fd, "\n", 1) < 0) {
			close(fd);
			return -1;
		}
	}

	close(fd);
	if(!found) {
		fprintf(stderr, "passwd: user %s not found\n", user);
		return -1;
	}
	return 0;
}

int main(int argc, char *argv[])
{
	enum passwd_algo algo = algo_from_env();
	int idx = 1;
	char name[NAME_MAX];
	char pass1[PASS_MAX];
	char pass2[PASS_MAX];
	char salt[24];

	if(argc >= 2) {
		if(strcmp(argv[1], "-h") == 0)
			usage();
		if(argv[1][0] == '-') {
			if(!parse_algo(argv[1], &algo))
				usage();
			idx++;
		}
	}

	if(argc - idx > 1)
		usage();

	if(argc - idx == 1) {
		strncpy(name, argv[idx], NAME_MAX - 1);
		name[NAME_MAX - 1] = '\0';
	} else {
		struct passwd *me = getpwuid(getuid());
		if(me && me->pw_name[0]) {
			strncpy(name, me->pw_name, NAME_MAX - 1);
			name[NAME_MAX - 1] = '\0';
		} else {
			strcpy(name, "root");
		}
	}

	struct passwd *pw = getpwnam(name);
	if(!pw) {
		fprintf(stderr, "passwd: unknown user %s\n", name);
		exit(1);
	}

	if(getuid() != 0 && (int) pw->pw_uid != (int) getuid()) {
		fprintf(stderr, "passwd: permission denied\n");
		exit(1);
	}

	printf("Changing password for %s.\n", name);

	if(getuid() != 0 && pw->pw_passwd[0] != '\0' && pw->pw_passwd[0] != '*') {
		printf("Current password: ");
		if(read_secret(pass1, sizeof(pass1)) < 0)
			exit(1);
		char *chk = crypt(pass1, pw->pw_passwd);
		memset(pass1, 0, sizeof(pass1));
		if(strcmp(chk, pw->pw_passwd) != 0) {
			fprintf(stderr, "passwd: auth failed\n");
			exit(1);
		}
	}

	printf("New password: ");
	if(read_secret(pass1, sizeof(pass1)) < 0)
		exit(1);

	printf("Retype new password: ");
	if(read_secret(pass2, sizeof(pass2)) < 0) {
		memset(pass1, 0, sizeof(pass1));
		exit(1);
	}

	if(strcmp(pass1, pass2) != 0) {
		memset(pass1, 0, sizeof(pass1));
		memset(pass2, 0, sizeof(pass2));
		fprintf(stderr, "passwd: mismatch\n");
		exit(1);
	}
	memset(pass2, 0, sizeof(pass2));

	build_salt(name, algo, (uint) uptime(), salt);
	char *hashed = crypt(pass1, salt);
	memset(pass1, 0, sizeof(pass1));

	if(update_passwd(name, hashed) < 0)
		exit(1);

	printf("passwd: updated\n");
	exit(0);
}
