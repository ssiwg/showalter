/*	$Id: wire.c,v 1.3 2026/11/24 15:26:00 dec Exp $	*/

#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "resolvd.h"

#define DNS_HDR_LEN		12
#define DNS_FLAG_QR		0x8000U
#define DNS_FLAG_AA		0x0400U
#define DNS_RCODE_NOERROR	0U
#define DNS_RCODE_NXDOMAIN	3U
#define DNS_TYPE_A		1U
#define DNS_CLASS_IN		1U

static uint16_t
rd_u16(const uint8_t *p)
{
	return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static void
wr_u16(uint8_t *p, uint16_t v)
{
	p[0] = (uint8_t)((v >> 8) & 0xffU);
	p[1] = (uint8_t)(v & 0xffU);
}

static void
wr_u32(uint8_t *p, uint32_t v)
{
	p[0] = (uint8_t)((v >> 24) & 0xffU);
	p[1] = (uint8_t)((v >> 16) & 0xffU);
	p[2] = (uint8_t)((v >> 8) & 0xffU);
	p[3] = (uint8_t)(v & 0xffU);
}

static int
decode_name(const uint8_t *buf, size_t pkt_len, size_t off,
    char *out, size_t out_sz, size_t *next_off)
{
	size_t pos;
	size_t w;
	int jumped;
	size_t ret_off;
	int ptr_hops;

	if (out_sz == 0)
		return -1;

	pos = off;
	w = 0;
	jumped = 0;
	ret_off = off;
	ptr_hops = 0;
	out[0] = '\0';

	while (pos < pkt_len) {
		uint8_t len = buf[pos];

		if ((len & 0xc0U) == 0xc0U) {
			size_t target;

			if (pos + 1 >= pkt_len)
				return -1;
			if (++ptr_hops > 16)
				return -1;
			if (!jumped) {
				ret_off = pos + 2;
				jumped = 1;
			}
			target = (((size_t)(len & 0x3fU)) << 8) |
			    (size_t)buf[pos + 1];
			if (target >= pkt_len)
				return -1;
			pos = target;
			continue;
		}

		if (len == 0) {
			if (!jumped)
				ret_off = pos + 1;
			if (w > 0 && out[w - 1] == '.')
				out[w - 1] = '\0';
			if (next_off != NULL)
				*next_off = ret_off;
			return 0;
		}

		if (len > 63U || pos + 1U + (size_t)len >= pkt_len)
			return -1;

		if (w > 0) {
			if (w + 1U >= out_sz)
				return -1;
			out[w++] = '.';
		}

		pos++;
		while (len > 0) {
			char ch = (char)tolower((unsigned char)buf[pos]);

			if (w + 1U >= out_sz)
				return -1;
			out[w++] = ch;
			pos++;
			len--;
		}
	}

	return -1;
}

size_t
wire_handle_query(const struct resolver_cfg *cfg, uint8_t *pkt, size_t pkt_len,
    size_t buf_cap)
{
	uint16_t qdcount;
	uint16_t qtype;
	uint16_t qclass;
	uint16_t flags;
	size_t qend;
	char qname[RESOLVR_MAX_NAME + 1];
	const struct zone_entry *ze;

	if (pkt_len < DNS_HDR_LEN || pkt_len > buf_cap)
		return 0;

	qdcount = rd_u16(&pkt[4]);
	if (qdcount == 0)
		return 0;

	if (decode_name(pkt, pkt_len, DNS_HDR_LEN, qname, sizeof(qname),
	    &qend) != 0)
		return 0;

	if (qend + 4 > pkt_len)
		return 0;

	qtype = rd_u16(&pkt[qend]);
	qclass = rd_u16(&pkt[qend + 2]);
	ze = cfg_find_zone(cfg, qname);

	wr_u16(&pkt[8], 0);
	wr_u16(&pkt[10], 0);

	if (ze != NULL && qtype == DNS_TYPE_A && qclass == DNS_CLASS_IN) {
		size_t ans_off = qend + 4;

		if (ans_off + 16 > buf_cap)
			return 0;

		flags = DNS_FLAG_QR | DNS_FLAG_AA | DNS_RCODE_NOERROR;
		wr_u16(&pkt[2], flags);
		wr_u16(&pkt[6], 1);

		pkt[ans_off + 0] = 0xc0U;
		pkt[ans_off + 1] = 0x0cU;
		wr_u16(&pkt[ans_off + 2], DNS_TYPE_A);
		wr_u16(&pkt[ans_off + 4], DNS_CLASS_IN);
		wr_u32(&pkt[ans_off + 6], ze->ttl);
		wr_u16(&pkt[ans_off + 10], 4);
		memcpy(&pkt[ans_off + 12], &ze->addr_net, 4);

		return ans_off + 16;
	}

	flags = DNS_FLAG_QR | DNS_FLAG_AA |
	    (ze != NULL ? DNS_RCODE_NOERROR : DNS_RCODE_NXDOMAIN);
	wr_u16(&pkt[2], flags);
	wr_u16(&pkt[6], 0);

	return qend + 4;
}
