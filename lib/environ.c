#include <stdlib.h>
#include <string.h>
#include "sys/types.h"
#include <unistd.h>

#define MAX_ENV 64

static char *init_environ[MAX_ENV + 1] = {
	"PATH=/bin",
	"TERM=vt100",
	0
};

char **environ = init_environ;
static int env_owned = 0;

static uint env_namelen(const char *s)
{
	uint i = 0;
	while(s[i] && s[i] != '=')
		i++;
	return i;
}

static int env_find(const char *name)
{
	uint nlen;
	int i;

	if(!name || !*name || !environ)
		return -1;
	nlen = strlen(name);
	for(i = 0; environ[i] != 0; i++) {
		if(env_namelen(environ[i]) == nlen &&
		   memcmp(environ[i], name, nlen) == 0 &&
		   environ[i][nlen] == '=') {
			return i;
		}
	}
	return -1;
}

static int env_ensure_owned(void)
{
	char **vec;
	int count = 0;
	int i;

	if(env_owned && environ != 0)
		return 0;

	while(environ && environ[count] != 0)
		count++;
	if(count >= MAX_ENV)
		return -1;

	vec = malloc(sizeof(char *) * (MAX_ENV + 1));
	if(vec == 0)
		return -1;

	for(i = 0; i < count; i++) {
		uint len = strlen(environ[i]);
		vec[i] = malloc(len + 1);
		if(vec[i] == 0) {
			while(--i >= 0)
				free(vec[i]);
			free(vec);
			return -1;
		}
		memcpy(vec[i], environ[i], len + 1);
	}
	for(i = count; i <= MAX_ENV; i++)
		vec[i] = 0;

	environ = vec;
	env_owned = 1;
	return 0;
}

char *getenv(const char *name)
{
	int idx = env_find(name);
	if(idx < 0)
		return 0;
	return strchr(environ[idx], '=') + 1;
}

int setenv(const char *name, const char *value, int overwrite)
{
	int idx;
	char *entry;
	uint nlen, vlen;

	if(!name || !*name || strchr(name, '=') != 0 || !value)
		return -1;

	idx = env_find(name);
	if(idx >= 0 && !overwrite)
		return 0;

	if(env_ensure_owned() < 0)
		return -1;

	nlen = strlen(name);
	vlen = strlen(value);
	entry = malloc(nlen + 1 + vlen + 1);
	if(entry == 0)
		return -1;

	memcpy(entry, name, nlen);
	entry[nlen] = '=';
	memcpy(entry + nlen + 1, value, vlen + 1);

	if(idx >= 0) {
		free(environ[idx]);
		environ[idx] = entry;
		return 0;
	}

	for(idx = 0; idx < MAX_ENV; idx++) {
		if(environ[idx] == 0) {
			environ[idx] = entry;
			environ[idx + 1] = 0;
			return 0;
		}
	}

	free(entry);
	return -1;
}

int unsetenv(const char *name)
{
	int idx, j;

	if(!name || !*name || strchr(name, '=') != 0)
		return -1;

	idx = env_find(name);
	if(idx < 0)
		return 0;

	if(env_ensure_owned() < 0)
		return -1;

	free(environ[idx]);
	for(j = idx; environ[j] != 0; j++)
		environ[j] = environ[j + 1];
	return 0;
}
