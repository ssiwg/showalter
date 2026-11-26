#ifndef _SYS_BOOTHOWTO_H_
#define _SYS_BOOTHOWTO_H_

/* BSD-style boot flags (boothowto) */
#define RB_AUTOBOOT     0x0000
#define RB_ASKNAME      0x0001
#define RB_SINGLE       0x0002
#define RB_NOSYNC       0x0004
#define RB_HALT         0x0008
#define RB_INITNAME     0x0010
#define RB_DFLTROOT     0x0020
#define RB_KDB          0x0040
#define RB_RDONLY       0x0080
#define RB_DUMP         0x0100
#define RB_MINIROOT     0x0200
#define RB_CONFIG       0x0400
#define RB_VERBOSE      0x0800
#define RB_SERIAL       0x1000
#define RB_CD9660       0x2000
#define RB_POWEROFF     0x4000
#define RB_GDB          0x8000
#define RB_MUTE         0x10000
#define RB_SELFTEST     0x20000
#define RB_DEBUG        0x80000

extern int boothowto;
extern char boot_init_prog[];

void boothowto_init(const char *cmdline);
const char *boothowto_init_prog(void);

#endif				/* _SYS_BOOTHOWTO_H_ */
