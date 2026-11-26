#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <crypt.h>

#define PASS_MAX 128

enum algo_mode {
	ALGO_DEFAULT = 0,
	ALGO_1321,		/* RFC 1321 (MD5) */
	ALGO_3174,		/* RFC 3174 (SHA-1) */
	ALGO_163		/* FIPS 163 (SHA-0) */
};

static void usage(void)
{
	fprintf(stderr,
		"usage: crypt [-1321 | -3174 | -163] [password [salt]]\n");
	exit(1);
}

static int parse_rfc_flag(const char *arg, enum algo_mode *mode)
{
	if(strcmp(arg, "-1321") == 0) {
		*mode = ALGO_1321;
		return 1;
	}
	if(strcmp(arg, "-3174") == 0) {
		*mode = ALGO_3174;
		return 1;
	}
	if(strcmp(arg, "-163") == 0) {
		*mode = ALGO_163;
		return 1;
	}
	return 0;
}

static int is_salt_char(char c)
{
	return (c == '.' || c == '/' ||
		(c >= '0' && c <= '9') ||
		(c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'));
}

static void normalize_salt(const char *raw, char out[3])
{
	if(raw && is_salt_char(raw[0]))
		out[0] = raw[0];
	else
		out[0] = '.';

	if(raw && raw[0] && is_salt_char(raw[1]))
		out[1] = raw[1];
	else
		out[1] = '.';

	out[2] = '\0';
}

static int read_pass_line(char *buf, int max)
{
	int i = 0;
	char c;

	while(i < max - 1) {
		int n = read(0, &c, 1);
		if(n <= 0) {
			if(i == 0)
				return -1;
			break;
		}
		if(c == '\n' || c == '\r')
			break;
		buf[i++] = c;
	}
	buf[i] = '\0';
	return i;
}

static char *dispatch_crypt(enum algo_mode mode, const char *pw,
			    const char *salt)
{
	switch (mode) {
	case ALGO_1321:
		return crypt_md5(pw, salt);
	case ALGO_3174:
		return crypt_sha1(pw, salt);
	case ALGO_163:
		return crypt_sha0(pw, salt);
	case ALGO_DEFAULT:
	default:
		return crypt(pw, salt);
	}
}

int main(int argc, char *argv[])
{
	char pass[PASS_MAX];
	char salt[3];
	const char *pw_ptr = 0;
	const char *raw_salt = 0;
	enum algo_mode mode = ALGO_DEFAULT;
	int idx = 1;

	if(argc >= 2) {
		if(strcmp(argv[1], "-h") == 0)
			usage();

		if(argv[1][0] == '-') {
			if(!parse_rfc_flag(argv[1], &mode)) {
				fprintf(stderr, "crypt: unknown option %s\n",
					argv[1]);
				usage();
			}
			idx++;
		}
	}

	int rem = argc - idx;
	if(rem > 2)
		usage();

	if(rem >= 1) {
		pw_ptr = argv[idx];
		if(rem >= 2)
			raw_salt = argv[idx + 1];
	} else {
		if(read_pass_line(pass, sizeof(pass)) < 0)
			exit(1);
		pw_ptr = pass;
	}

	normalize_salt(raw_salt, salt);

	char *hashed = dispatch_crypt(mode, pw_ptr, salt);
	printf("%s\n", hashed);
	exit(0);
}
