/* -- do not edit! */

MACHINE=	rv64gc-virt
IDENT=		Showalter
TOOLPREFIX=		mips-linux-gnu-
QEMU=		qemu-system-mips64
CPUS=		3
XV6_OPT_SMP=	1
XV6_OPT_VIRTIO_BLK=	1
XV6_OPT_POSIX_ULIB=	1
XV6_OPT_STDIO_EXT=	1
SHELL=		/bin/ash
SHLDIR=		/bin/ash/Makefile
SHLDIR_SUBDIR=	1
