#ifndef RV_ROS_H
#define RV_ROS_H

#include <stdio.h>
#include <stddef.h>
#include "oplist.h"

#define RV_ROS_MAGIC0      ((rv_u8)'R')
#define RV_ROS_MAGIC1      ((rv_u8)'O')
#define RV_ROS_MAGIC2      ((rv_u8)'S')
#define RV_ROS_MAGIC3      ((rv_u8)'2')

#define RV_ROS_HDR_SIZE     16UL
#define RV_ROS_REC_HDR_SIZE  8UL

typedef enum {
    RV_ROS_REC_INVOKE = 1,
    RV_ROS_REC_KV = 2
} rv_ros_rec_kind_t;

typedef struct rv_ros_rec {
    rv_u8  kind;
    rv_u8  flags;
    rv_u16 reserved16;
    rv_u32 payload_len;
    rv_u8 *payload;
} rv_ros_rec_t;

typedef struct {
    rv_u16        version;
    rv_u16        flags;
    rv_u32        rec_count;
    rv_u32        rec_cap;
    rv_ros_rec_t *recs;
} rv_ros_file_t;

rv_u16         rv_get_be16(/* const rv_u8 *p */);
rv_u32         rv_get_be32(/* const rv_u8 *p */);
void           rv_put_be16(/* rv_u8 *p, rv_u16 v */);
void           rv_put_be32(/* rv_u8 *p, rv_u32 v */);


rv_ros_file_t *rv_ros_new(/* rv_u16 version, rv_u16 flags */);
void           rv_ros_free(/* rv_ros_file_t *rf */);
int            rv_ros_add_rec(/* rv_ros_file_t *rf, rv_u8 kind, rv_u8 flags, const rv_u8 *payload, rv_u32 len */);
int            rv_ros_write_file(/* const rv_ros_file_t *rf, const char *path */);
rv_ros_file_t *rv_ros_read_file(/* const char *path */);
void           rv_ros_dump(/* const rv_ros_file_t *rf, FILE *out */);

#endif /* RV_ROS_H */
