.if ${ARCH:Mvax*}
TOOLPREFIX=     vax-netbsdelf-
.elif !defined(TOOLPREFIX) || empty(TOOLPREFIX)
TOOLPREFIX!=    sh -c '\
        for p in riscv64-unknown-elf- riscv64-elf- riscv64-none-elf- riscv64-linux-gnu- riscv64-unknown-linux-gnu-; do \
                if $${p}objdump -i 2>/dev/null | grep -q "elf64-big"; then \
                        echo "$$p"; \
                        exit 0; \
                fi; \
        done; \
        echo "*** Error: Could not find a riscv64 toolchain; set TOOLPREFIX in .config." 1>&2; \
        exit 1'
.endif

CC?=            ${TOOLPREFIX}gcc
LD?=            ${TOOLPREFIX}ld
OBJCOPY?=       ${TOOLPREFIX}objcopy
OBJDUMP?=       ${TOOLPREFIX}objdump
STRIP?=         ${TOOLPREFIX}strip
HOSTCC?=        cc

QEMU?=          qemu-system-riscv64
MIN_QEMU_VERSION=       7.2
CPUS?=          3

.CURDIR_REL=    .
DETFLAGS=       -ffile-prefix-map=${.CURDIR}=${.CURDIR_REL}

CFLAGS=         -Wall -Werror -Wno-unknown-attributes -O -fno-omit-frame-pointer -ggdb -gdwarf-2
CFLAGS+=        ${DETFLAGS}
.if ${ARCH:Mrv64*}
CFLAGS+=        -march=rv64gc -mcmodel=medany
.endif
CFLAGS+=        -std=gnu99 -MD -ffreestanding
CFLAGS+=        -fno-common -nostdlib -fno-delete-null-pointer-checks
CFLAGS+=        -fno-builtin-strncpy -fno-builtin-strncmp -fno-builtin-strlen -fno-builtin-memset
CFLAGS+=        -fno-builtin-memmove -fno-builtin-memcmp -fno-builtin-log -fno-builtin-bzero
CFLAGS+=        -fno-builtin-strchr -fno-builtin-exit -fno-builtin-malloc -fno-builtin-putc
CFLAGS+=        -fno-builtin-free -fno-builtin-memcpy -Wno-main
CFLAGS+=        -fno-builtin-printf -fno-builtin-fprintf -fno-builtin-vprintf
CFLAGS+=        -include head/sys/opt_config.h -Ihead
CFLAGS+=        -I. -Iarch -I.

.if ${ARCH:Mrv64*}
LDFLAGS=        -z max-page-size=4096
.else
LDFLAGS=
.endif
