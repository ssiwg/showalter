TOOLPREFIX?=    riscv64-linux-gnu-
CC?=            ${TOOLPREFIX}gcc
LD?=            ${TOOLPREFIX}ld

OBJCOPY?=       ${TOOLPREFIX}objcopy
OBJDUMP?=       ${TOOLPREFIX}objdump

STRIP?=         ${TOOLPREFIX}strip


CFLAGS+=        -fno-stack-protector
SUB_CFLAGS+=    -fno-stack-protector
