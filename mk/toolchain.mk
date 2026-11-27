TOOLPREFIX?=	mips-linux-gnu-

CC?=		${TOOLPREFIX}gcc
LD?=		${TOOLPREFIX}ld
OBJCOPY?=	${TOOLPREFIX}objcopy
OBJDUMP?=	${TOOLPREFIX}objdump
STRIP?=		${TOOLPREFIX}strip
HOSTCC?=	cc

QEMU?=		qemu-system-mips64
CPUS?=		1

.CURDIR_REL=	.
DETFLAGS=	-ffile-prefix-map=${.CURDIR}=${.CURDIR_REL}

CFLAGS=		-Wall -Werror -Wno-unknown-attributes -O -fno-omit-frame-pointer -ggdb -gdwarf-2
CFLAGS+=	${DETFLAGS}
CFLAGS+=	-std=gnu99 -MD -ffreestanding
CFLAGS+=	-fno-common -nostdlib -fno-delete-null-pointer-checks
CFLAGS+=	-fno-builtin-strncpy -fno-builtin-strncmp -fno-builtin-strlen -fno-builtin-memset
CFLAGS+=	-fno-builtin-memmove -fno-builtin-memcmp -fno-builtin-log -fno-builtin-bzero
CFLAGS+=	-fno-builtin-strchr -fno-builtin-exit -fno-builtin-malloc -fno-builtin-putc
CFLAGS+=	-fno-builtin-free -fno-builtin-memcpy -Wno-main
CFLAGS+=	-fno-builtin-printf -fno-builtin-fprintf -fno-builtin-vprintf
CFLAGS+=	-include ${H}/sys/opt_config.h -I${H}
CFLAGS+=	-I. -Iarch

LDFLAGS=
