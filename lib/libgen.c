#include <libgen.h>
#include <string.h>

char *basename(char *path)
{
	size_t len;
	char *p;

	if(path == NULL || *path == '\0')
		return ".";

	len = strlen(path);
	while(len > 1 && path[len - 1] == '/')
		path[--len] = '\0';

	if(len == 1 && path[0] == '/')
		return "/";

	p = strrchr(path, '/');
	return (p != NULL) ? (p + 1) : path;
}

char *dirname(char *path)
{
	size_t len;
	char *p;

	if(path == NULL || *path == '\0')
		return ".";

	len = strlen(path);
	while(len > 1 && path[len - 1] == '/')
		path[--len] = '\0';

	p = strrchr(path, '/');
	if(p == NULL)
		return ".";
	if(p == path) {
		path[1] = '\0';
		return path;
	}
	while(p > path && *p == '/')
		p--;
	p[1] = '\0';
	return path;
}
