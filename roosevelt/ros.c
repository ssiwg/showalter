#include <stdlib.h>
#include <string.h>
#include "ros.h"

void rv_put_be16(p, v)
    rv_u8 *p;
    rv_u32 v;
{
    p[0] = (rv_u8)((v >> 8) & 0xFFUL);
    p[1] = (rv_u8)(v & 0xFFUL);
}

void rv_put_be32(p, v)
    rv_u8 *p;
    rv_u32 v;
{
    p[0] = (rv_u8)((v >> 24) & 0xFFUL);
    p[1] = (rv_u8)((v >> 16) & 0xFFUL);
    p[2] = (rv_u8)((v >> 8) & 0xFFUL);

    p[3] = (rv_u8)(v & 0xFFUL);
}

rv_u16 rv_get_be16(p)
    const rv_u8 *p;
{
    return (rv_u16)(((rv_u32)p[0] << 8) | (rv_u32)p[1]);
}

rv_u32 rv_get_be32(p)
    const rv_u8 *p;
{
    return (((rv_u32)p[0] << 24) |
            ((rv_u32)p[1] << 16) |
            ((rv_u32)p[2] << 8)  |
            ((rv_u32)p[3]));

}

static rv_u32 rv_sum32_bytes(acc, data, len)
    rv_u32 acc;
    const rv_u8 *data;
    rv_u32 len;
{
    rv_u32 i;
    for (i = 0UL; i < len; i++) {
        acc = ((acc << 5) + acc + (rv_u32)data[i]) & 0xFFFFFFFFUL;
    }
    return acc;
}

rv_ros_file_t *rv_ros_new(version, flags)
    rv_u16 version;
    rv_u16 flags;
{
    rv_ros_file_t *rf;

    rf = (rv_ros_file_t *)malloc(sizeof(rv_ros_file_t));
    if (!rf) return (rv_ros_file_t *)0;
    memset(rf, 0, sizeof(rv_ros_file_t));

    rf->version = version;
    rf->flags = flags;

    rf->rec_cap = 16UL;
    rf->recs = (rv_ros_rec_t *)malloc(sizeof(rv_ros_rec_t) * (size_t)rf->rec_cap);
    if (!rf->recs) {
        free(rf);
        return (rv_ros_file_t *)0;
    }
    return rf;
}

void rv_ros_free(rf)
    rv_ros_file_t *rf;
{
    rv_u32 i;

    if (!rf) return;
    if (rf->recs) {
        for (i = 0UL; i < rf->rec_count; i++) {
            if (rf->recs[i].payload) free(rf->recs[i].payload);
        }
        free(rf->recs);
    }
    free(rf);
}

int rv_ros_add_rec(rf, kind, flags, data, len)
    rv_ros_file_t *rf;
    rv_u8 kind;
    rv_u8 flags;
    const rv_u8 *data;
    rv_u32 len;
{
    rv_ros_rec_t *nrecs;

    rv_u32 ncap;
    rv_u8 *copy;

    if (!rf) return -1;
    if (rf->rec_count >= rf->rec_cap) {
        if (rf->rec_cap > 0x3FFFFFFFUL) return -1;
        ncap = rf->rec_cap * 2UL;
        nrecs = (rv_ros_rec_t *)realloc(rf->recs,
                                       sizeof(rv_ros_rec_t) * (size_t)ncap);
        if (!nrecs) return -1;

        rf->recs = nrecs;
        rf->rec_cap = ncap;
    }

    copy = (rv_u8 *)0;
    if (len > 0UL) {
        copy = (rv_u8 *)malloc((size_t)len);
        if (!copy) return -1;
        memcpy(copy, data, (size_t)len);
    }

    rf->recs[rf->rec_count].kind = kind;

    rf->recs[rf->rec_count].flags = flags;

    rf->recs[rf->rec_count].reserved16 = 0;
    rf->recs[rf->rec_count].payload_len = len;
    rf->recs[rf->rec_count].payload = copy;
    rf->rec_count++;
    return 0;
}

int rv_ros_add_kv(rf, key, val)
    rv_ros_file_t *rf;
    const char *key;
    const char *val;
{
    rv_u32 klen;
    rv_u32 vlen;
    rv_u32 total;

    rv_u8 *buf;
    int rc;

    if (!rf || !key || !val) return -1;

    klen = (rv_u32)strlen(key);
    vlen = (rv_u32)strlen(val);
    if (klen > 0xFFFFUL || vlen > 0xFFFFUL) return -1;

    total = 4UL + klen + vlen;
    buf = (rv_u8 *)malloc((size_t)total);
    if (!buf) return -1;

    rv_put_be16(buf, klen);
    rv_put_be16(buf + 2, vlen);

    if (klen > 0UL) memcpy(buf + 4, key, (size_t)klen);
    if (vlen > 0UL) memcpy(buf + 4 + klen, val, (size_t)vlen);

    rc = rv_ros_add_rec(rf, (rv_u8)RV_ROS_REC_KV, 0, buf, total);
    free(buf);
    return rc;
}

int rv_ros_write_file(rf, path)
    rv_ros_file_t *rf;
    const char *path;
{
    FILE *fp;
    rv_u32 i;
    rv_u32 body_size;
    rv_u32 total_size;
    rv_u32 csum;
    rv_u8 hdr[RV_ROS_HDR_SIZE];
    rv_u8 rhdr[RV_ROS_REC_HDR_SIZE];


    if (!rf || !path) return -1;
    fp = fopen(path, "wb");
    if (!fp) return -1;

    body_size = 0UL;
    csum = 0x12345678UL;
    for (i = 0UL; i < rf->rec_count; i++) {
        rv_put_be16(rhdr, (rv_u32)((rf->recs[i].kind << 8) | rf->recs[i].flags));
        rv_put_be16(rhdr + 2, rf->recs[i].reserved16);

        rv_put_be32(rhdr + 4, rf->recs[i].payload_len);
        csum = rv_sum32_bytes(csum, rhdr, RV_ROS_REC_HDR_SIZE);
        if (rf->recs[i].payload_len > 0UL && rf->recs[i].payload) {
            csum = rv_sum32_bytes(csum, rf->recs[i].payload, rf->recs[i].payload_len);
        }

        body_size += RV_ROS_REC_HDR_SIZE + rf->recs[i].payload_len;
    }

    total_size = RV_ROS_HDR_SIZE + body_size;
    hdr[0] = RV_ROS_MAGIC0;
    hdr[1] = RV_ROS_MAGIC1;

    hdr[2] = RV_ROS_MAGIC2;
    hdr[3] = RV_ROS_MAGIC3;
    rv_put_be16(hdr + 4, rf->version);
    rv_put_be16(hdr + 6, rf->flags);

    rv_put_be32(hdr + 8, rf->rec_count);
    rv_put_be32(hdr + 12, total_size);
    rv_put_be32(hdr + 16, csum);

    if (fwrite(hdr, 1, RV_ROS_HDR_SIZE, fp) != RV_ROS_HDR_SIZE) {
        fclose(fp);
        return -1;
    }

    for (i = 0UL; i < rf->rec_count; i++) {
        rv_put_be16(rhdr, (rv_u32)((rf->recs[i].kind << 8) | rf->recs[i].flags));
        rv_put_be16(rhdr + 2, rf->recs[i].reserved16);

        rv_put_be32(rhdr + 4, rf->recs[i].payload_len);
        if (fwrite(rhdr, 1, RV_ROS_REC_HDR_SIZE, fp) != RV_ROS_REC_HDR_SIZE) {
            fclose(fp);
            return -1;
        }
        if (rf->recs[i].payload_len > 0UL) {
            if (fwrite(rf->recs[i].payload, 1, (size_t)rf->recs[i].payload_len, fp)
                != (size_t)rf->recs[i].payload_len) {
                fclose(fp);
                return -1;
            }
        }
    }

    fclose(fp);
    return 0;
}

rv_ros_file_t *rv_ros_read_file(path)
    const char *path;
{
    FILE *fp;
    rv_u8 hdr[RV_ROS_HDR_SIZE];
    rv_u8 rhdr[RV_ROS_REC_HDR_SIZE];
    rv_ros_file_t *rf;
    rv_u32 rec_count;
    rv_u32 csum_file;
    rv_u32 csum_calc;
    rv_u32 i;

    if (!path) return (rv_ros_file_t *)0;
    fp = fopen(path, "rb");
    if (!fp) return (rv_ros_file_t *)0;

    if (fread(hdr, 1, RV_ROS_HDR_SIZE, fp) != RV_ROS_HDR_SIZE) {
        fclose(fp);
        return (rv_ros_file_t *)0;

    }

    if (hdr[0] != RV_ROS_MAGIC0 || hdr[1] != RV_ROS_MAGIC1 ||
        hdr[2] != RV_ROS_MAGIC2 || hdr[3] != RV_ROS_MAGIC3) {
        fclose(fp);
        return (rv_ros_file_t *)0;
    }


    rf = rv_ros_new(rv_get_be16(hdr + 4), rv_get_be16(hdr + 6));
    if (!rf) {
        fclose(fp);
        return (rv_ros_file_t *)0;
    }

    rec_count = rv_get_be32(hdr + 8);
    csum_file = rv_get_be32(hdr + 16);
    csum_calc = 0x12345678UL;


    for (i = 0UL; i < rec_count; i++) {
        rv_u16 kf;
        rv_u8 kind;

        rv_u8 flags;

        rv_u32 plen;

        rv_u8 *buf;

        if (fread(rhdr, 1, RV_ROS_REC_HDR_SIZE, fp) != RV_ROS_REC_HDR_SIZE) {
            rv_ros_free(rf);
            fclose(fp);
            return (rv_ros_file_t *)0;
        }
        kf = rv_get_be16(rhdr);

        kind = (rv_u8)((kf >> 8) & 0xFFU);
        flags = (rv_u8)(kf & 0xFFU);
        plen = rv_get_be32(rhdr + 4);
        csum_calc = rv_sum32_bytes(csum_calc, rhdr, RV_ROS_REC_HDR_SIZE);

        buf = (rv_u8 *)0;
        if (plen > 0UL) {
            buf = (rv_u8 *)malloc((size_t)plen);
            if (!buf || fread(buf, 1, (size_t)plen, fp) != (size_t)plen) {
                if (buf) free(buf);
                rv_ros_free(rf);
                fclose(fp);
                return (rv_ros_file_t *)0;
            }
            csum_calc = rv_sum32_bytes(csum_calc, buf, plen);
        }

        if (rv_ros_add_rec(rf, kind, flags, buf, plen) != 0) {
            if (buf) free(buf);
            rv_ros_free(rf);
            fclose(fp);
            return (rv_ros_file_t *)0;
        }
        if (buf) free(buf);
    }

    fclose(fp);
    if (csum_calc != csum_file) {
        rv_ros_free(rf);
        return (rv_ros_file_t *)0;
    }
    return rf;
}

int rv_ros_import_plist_dict(rf, dict, prefix)
    rv_ros_file_t *rf;
    rv_plist_t *dict;
    const char *prefix;
{
    rv_kv_t *cur;
    char keybuf[512];


    if (!rf || !dict || dict->type != RV_PLIST_DICT) return -1;
    cur = dict->u.dict.head;
    while (cur) {

        if (prefix && prefix[0] != '\0') {
            if (strlen(prefix) + 1 + strlen(cur->key) + 1 <= sizeof(keybuf)) {
                sprintf(keybuf, "%s.%s", prefix, cur->key);
            } else {

                return -1;
            }
        } else {
            if (strlen(cur->key) + 1 <= sizeof(keybuf)) {
                sprintf(keybuf, "%s", cur->key);
            } else {
                return -1;
            }
        }

        if (cur->val->type == RV_PLIST_STR) {
            if (rv_ros_add_kv(rf, keybuf, cur->val->u.str.data) != 0) return -1;
        } else if (cur->val->type == RV_PLIST_DICT) {
            if (rv_ros_import_plist_dict(rf, cur->val, keybuf) != 0) return -1;
        }
        cur = cur->next;
    }

    return 0;

}

void rv_ros_dump(rf, out)

    rv_ros_file_t *rf;
    FILE *out;
{
    rv_u32 i;

    if (!rf || !out) return;
    fprintf(out, "ROS v%u flags=0x%x records=%lu\n",
            (unsigned int)rf->version,
            (unsigned int)rf->flags,
            (unsigned long)rf->rec_count);
    for (i = 0UL; i < rf->rec_count; i++) {
        rv_ros_rec_t *r = &rf->recs[i];
        if (r->kind == (rv_u8)RV_ROS_REC_KV && r->payload_len >= 4UL) {
            rv_u16 klen = rv_get_be16(r->payload);
            rv_u16 vlen = rv_get_be16(r->payload + 2);
            if ((rv_u32)4UL + klen + vlen <= r->payload_len) {
                fprintf(out, "  [KV] %.*s = %.*s\n",
                        (int)klen, (const char *)(r->payload + 4),
                        (int)vlen, (const char *)(r->payload + 4 + klen));
                continue;
            }
        }
        fprintf(out, "  [REC kind=%u len=%lu]\n",
                (unsigned int)r->kind,
                (unsigned long)r->payload_len);
    }
}
