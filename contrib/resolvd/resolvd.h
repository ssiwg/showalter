/*	$Id: resolvd.h,v 1.3 2026/11/24 15:26:00 giw Exp $	*/

#ifndef RESOLVD_H
#define RESOLVD_H

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include <stdint.h>

#ifdef USE_LIBBSD
#include <bsd/string.h>
#include <bsd/unistd.h>
#endif

#define RESOLVR_CONF_PATH	"/etc/resolvr.conf"
#define RESOLVR_DEF_PORT	5353
#define RESOLVR_DEF_TTL		300
#define RESOLVR_MAX_PKT		512
#define RESOLVR_MAX_NAME	255
#define RESOLVR_MAX_ZONES	256
#define RESOLVR_MAX_LINE	512

struct zone_entry {
	char		name[RESOLVR_MAX_NAME + 1];
	uint32_t	addr_net;
	uint32_t	ttl;
};

struct resolver_cfg {
	struct in_addr	listen_addr;
	uint16_t	listen_port;
	uint32_t	default_ttl;
	size_t		nzones;
	struct zone_entry zones[RESOLVR_MAX_ZONES];
};

/* conf.c */
void	cfg_init_defaults(struct resolver_cfg *);
int	cfg_load(const char *, struct resolver_cfg *);
const struct zone_entry *cfg_find_zone(const struct resolver_cfg *,
	    const char *);

/* wire.c */
size_t	wire_handle_query(const struct resolver_cfg *, uint8_t *, size_t,
	    size_t);

/* compat helpers */
size_t	nr_strlcpy(char *, const char *, size_t);
int	nr_strcasecmp(const char *, const char *);

#endif /* RESOLVD_H */
