CC         ?= cc

LD         ?= ld
OBJCOPY    ?= objcopy
OBJDUMP    ?= objdump
STRIP      ?= strip
HOSTCC     ?= cc
QEMU       ?= qemu-system-mips64
CPUS       ?= 1

.CURDIR_REL ?= .
DETFLAGS    = -ffile-prefix-map=$(CURDIR)=$(.CURDIR_REL)


CFLAGS     ?= -Wall -Werror -Wno-unknown-attributes -O -fno-omit-frame-pointer -ggdb -gdwarf-2
CFLAGS     += $(DETFLAGS) \
              -std=gnu99 -MD -ffreestanding \
              -fno-common -nostdlib -fno-delete-null-pointer-checks \
              -fno-builtin-strncpy -fno-builtin-strncmp -fno-builtin-strlen -fno-builtin-memset \
              -fno-builtin-memmove -fno-builtin-memcmp -fno-builtin-log -fno-builtin-bzero \
              -fno-builtin-strchr -fno-builtin-exit -fno-builtin-malloc -fno-builtin-putc \
              -fno-builtin-free -fno-builtin-memcpy -Wno-main \
              -fno-builtin-printf -fno-builtin-fprintf -fno-builtin-vprintf \
              -include $(H)/sys/opt_config.h -I$(H) \
              -I. -Iarch

LDFLAGS    ?=
