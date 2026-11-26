#include <sys/fcntl.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <pwd.h>
#include <crypt.h>

#define NAME_MAX 64
#define PASS_MAX 64

extern char *getenv(const char *name);

static int readline(char *buf, int max)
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
		if(c == '\r' || c == '\n') {
			printf("\n");
			break;
		}
		if(c == '\b' || c == 127) {
			if(i > 0) {
				i--;
				printf("\b \b");
			}
			continue;
		}
		buf[i++] = c;
		printf("%c", c);
	}
	buf[i] = '\0';
	return i;
}

static int read_secret(char *buf, int max)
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

static const char *select_salt(const char *stored)
{
	if(stored && strncmp(stored, "$sha1$", 6) == 0)
		return stored;
	if(stored && strncmp(stored, "$sha0$", 6) == 0)
		return stored;
	if(stored && strncmp(stored, "$1$", 3) == 0)
		return stored;

	const char *algo = getenv("passwd_algo");
	if(algo) {
		if(strcmp(algo, "RFC3174") == 0 || strcmp(algo, "sha1") == 0)
			return "$sha1$..$";
		if(strcmp(algo, "RFC163") == 0 || strcmp(algo, "sha0") == 0)
			return "$sha0$..$";
		if(strcmp(algo, "RFC1321") == 0 || strcmp(algo, "md5") == 0)
			return "$1$..$";
	}
	return stored;
}

static int verify_password(const char *stored, const char *attempt)
{
	if(!stored || stored[0] == '\0')
		return 1;
	if(stored[0] == '*')
		return 0;

	const char *salt = select_salt(stored);
	char *hashed = crypt(attempt, salt);
	return strcmp(hashed, stored) == 0;
}

int main(int argc, char *argv[])
{
	char name[NAME_MAX];
	char pass[PASS_MAX];
	char *preset = (argc > 1) ? argv[1] : 0;
	struct utsname uts;

	for(;;) {
		if(preset && preset[0] != '\0') {
			strncpy(name, preset, NAME_MAX - 1);
			name[NAME_MAX - 1] = '\0';
			preset = 0;
		} else {
			if(uname(&uts) == 0)
				printf("%s %s\n", uts.sysname, uts.release);
			printf("login: ");
			if(readline(name, sizeof(name)) < 0)
				continue;
			if(name[0] == '\0')
				continue;
		}

		struct passwd *pw = getpwnam(name);
		if(!pw) {
			printf("Login incorrect\n");
			continue;
		}

		if(pw->pw_passwd[0] != '\0') {
			printf("Password: ");
			if(read_secret(pass, sizeof(pass)) < 0)
				continue;
		} else {
			pass[0] = '\0';
		}

		if(!verify_password(pw->pw_passwd, pass)) {
			printf("Login incorrect\n");
			continue;
		}

		if(setgid((int) pw->pw_gid) < 0 || setuid((int) pw->pw_uid) < 0) {
			printf("login: cannot set credentials\n");
			continue;
		}

		if(pw->pw_dir[0] != '\0' && chdir(pw->pw_dir) < 0) {
			printf("login: cannot chdir to %s\n", pw->pw_dir);
		}

		char *shell =
		    (pw->pw_shell[0] != '\0') ? pw->pw_shell : "/bin/sh";
		const char *base = strrchr(shell, '/');
		base = base ? base + 1 : shell;
		char arg0[NAME_MAX];
		arg0[0] = '-';
		strncpy(arg0 + 1, base, sizeof(arg0) - 2);
		arg0[sizeof(arg0) - 1] = '\0';

		char *sh_argv[2];
		sh_argv[0] = arg0;
		sh_argv[1] = 0;
		exec(shell, sh_argv);
		printf("login: exec %s failed\n", shell);
		exit(1);
	}
}
