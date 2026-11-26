/*	$Id: conf.c,v 1.3 2026/11/24 15:26:00 dec Exp $	*/

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>

#include "resolvd.h"

size_t
nr_strlcpy(char *dst, const char *src, size_t dsize)
{
#ifdef USE_LIBBSD
	return strlcpy(dst, src, dsize);
#else
	const char *osrc = src;
	size_t nleft = dsize;

	if (nleft != 0) {
		while (--nleft != 0) {
			if ((*dst++ = *src++) == '\0')
				break;
		}
	}
	if (nleft == 0) {
		if (dsize != 0)
			*dst = '\0';
		while (*src++)
			;
	}
	return (size_t)(src - osrc - 1);
#endif
}

int
nr_strcasecmp(const char *s1, const char *s2)
{
	const unsigned char *u1 = (const unsigned char *)s1;
	const unsigned char *u2 = (const unsigned char *)s2;
	unsigned char c1, c2;

	for (;;) {
		c1 = (unsigned char)tolower(*u1++);
		c2 = (unsigned char)tolower(*u2++);
		if (c1 != c2)
			return (int)c1 - (int)c2;
		if (c1 == '\0')
			return 0;
	}
}

static char *
trim_line(char *s)
{
	char *p;
	size_t len;

	while (*s != '\0' && isspace((unsigned char)*s))
		s++;

	p = strchr(s, '#');
	if (p != NULL)
		*p = '\0';

	len = strlen(s);
	while (len > 0 && isspace((unsigned char)s[len - 1])) {
		s[--len] = '\0';
	}
	return s;
}

static void
normalize_qname(char *name)
{
	size_t len;
	char *p;

	for (p = name; *p != '\0'; p++)
		*p = (char)tolower((unsigned char)*p);

	len = strlen(name);
	if (len > 0 && name[len - 1] == '.')
		name[len - 1] = '\0';
}

void
cfg_init_defaults(struct resolver_cfg *cfg)
{
	memset(cfg, 0, sizeof(*cfg));
	cfg->listen_addr.s_addr = htonl(INADDR_ANY);
	cfg->listen_port = RESOLVR_DEF_PORT;
	cfg->default_ttl = RESOLVR_DEF_TTL;
	cfg->nzones = 0;
}

int
cfg_load(const char *path, struct resolver_cfg *cfg)
{
	FILE *fp;
	struct resolver_cfg next;
	char buf[RESOLVR_MAX_LINE];
	unsigned long lineno = 0;

	fp = fopen(path, "r");
	if (fp == NULL) {
		syslog(LOG_ERR, "fopen %s: %s", path, strerror(errno));
		return -1;
	}

	cfg_init_defaults(&next);

	while (fgets(buf, sizeof(buf), fp) != NULL) {
		char *line;
		char *tok1, *tok2, *tok3, *tok4, *tok5;

		lineno++;
		if (strchr(buf, '\n') == NULL && !feof(fp)) {
			syslog(LOG_WARNING, "%s:%lu: line too long, skipping",
			    path, lineno);
			continue;
		}

		line = trim_line(buf);
		if (*line == '\0')
			continue;

		tok1 = strtok(line, " \t");
		if (tok1 == NULL)
			continue;

		if (strcmp(tok1, "listen") == 0) {
			unsigned long pval;
			char *endp;
			struct in_addr ia;

			tok2 = strtok(NULL, " \t");
			tok3 = strtok(NULL, " \t");
			tok4 = strtok(NULL, " \t");
			if (tok2 == NULL || tok3 == NULL || tok4 != NULL) {
				syslog(LOG_ERR, "%s:%lu: invalid listen directive",
				    path, lineno);
				fclose(fp);
				return -1;
			}
			if (inet_pton(AF_INET, tok2, &ia) != 1) {
				syslog(LOG_ERR, "%s:%lu: bad IPv4 address %s",
				    path, lineno, tok2);
				fclose(fp);
				return -1;
			}
			errno = 0;
			pval = strtoul(tok3, &endp, 10);
			if (errno != 0 || *endp != '\0' || pval == 0 ||
			    pval > 65535UL) {
				syslog(LOG_ERR, "%s:%lu: bad port %s",
				    path, lineno, tok3);
				fclose(fp);
				return -1;
			}
			next.listen_addr = ia;
			next.listen_port = (uint16_t)pval;
		} else if (strcmp(tok1, "default_ttl") == 0) {
			unsigned long tval;
			char *endp;

			tok2 = strtok(NULL, " \t");
			tok3 = strtok(NULL, " \t");
			if (tok2 == NULL || tok3 != NULL) {
				syslog(LOG_ERR, "%s:%lu: invalid default_ttl",
				    path, lineno);
				fclose(fp);
				return -1;
			}
			errno = 0;
			tval = strtoul(tok2, &endp, 10);
			if (errno != 0 || *endp != '\0' || tval == 0 ||
			    tval > 86400UL) {
				syslog(LOG_ERR, "%s:%lu: bad default_ttl %s",
				    path, lineno, tok2);
				fclose(fp);
				return -1;
			}
			next.default_ttl = (uint32_t)tval;
		} else if (strcmp(tok1, "zone") == 0) {
			struct zone_entry ze;
			struct in_addr ia;
			unsigned long tval;
			char *endp;

			tok2 = strtok(NULL, " \t");
			tok3 = strtok(NULL, " \t");
			tok4 = strtok(NULL, " \t");
			tok5 = strtok(NULL, " \t");
			if (tok2 == NULL || tok3 == NULL || tok5 != NULL) {
				syslog(LOG_ERR, "%s:%lu: invalid zone entry",
				    path, lineno);
				fclose(fp);
				return -1;
			}
			if (next.nzones >= RESOLVR_MAX_ZONES) {
				syslog(LOG_ERR, "%s:%lu: zone table full",
				    path, lineno);
				fclose(fp);
				return -1;
			}
			if (strlen(tok2) > RESOLVR_MAX_NAME) {
				syslog(LOG_ERR, "%s:%lu: name too long",
				    path, lineno);
				fclose(fp);
				return -1;
			}
			if (inet_pton(AF_INET, tok3, &ia) != 1) {
				syslog(LOG_ERR, "%s:%lu: bad zone IP %s",
				    path, lineno, tok3);
				fclose(fp);
				return -1;
			}

			memset(&ze, 0, sizeof(ze));
			nr_strlcpy(ze.name, tok2, sizeof(ze.name));
			normalize_qname(ze.name);
			ze.addr_net = ia.s_addr;

			if (tok4 != NULL) {
				errno = 0;
				tval = strtoul(tok4, &endp, 10);
				if (errno != 0 || *endp != '\0' ||
				    tval > 86400UL) {
					syslog(LOG_ERR,
					    "%s:%lu: bad zone TTL %s",
					    path, lineno, tok4);
					fclose(fp);
					return -1;
				}
				ze.ttl = (uint32_t)tval;
			} else {
				ze.ttl = next.default_ttl;
			}

			next.zones[next.nzones++] = ze;
		} else {
			syslog(LOG_ERR, "%s:%lu: unknown keyword %s",
			    path, lineno, tok1);
			fclose(fp);
			return -1;
		}
	}

	if (ferror(fp)) {
		syslog(LOG_ERR, "read error on %s: %s", path, strerror(errno));
		fclose(fp);
		return -1;
	}

	fclose(fp);
	*cfg = next;
	syslog(LOG_INFO, "loaded %lu zone entries from %s",
	    (unsigned long)cfg->nzones, path);
	return 0;
}

const struct zone_entry *
cfg_find_zone(const struct resolver_cfg *cfg, const char *qname)
{
	size_t i;

	for (i = 0; i < cfg->nzones; i++) {
		if (nr_strcasecmp(cfg->zones[i].name, qname) == 0)
			return &cfg->zones[i];
	}
	return NULL;
}
