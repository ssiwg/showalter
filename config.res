
/* pmax toolchain and directory configuration for roosevelt */

declare {

    /* Base paths & target derivation */

    S = "sys";

    H = "head";

    L = "lib";

    B = "bin";

    E = "etc";

    ARCH = "pmax";

    ARCH_DIR = "arch/pmax";

    STAND_DIR = "arch/pmax/stand";

    NP_INC_DIR = "..nonportable.include";

    OBJDIR = ".";

    STAGING_DIR = "./stage";

    DESTDIR = "./stage";

    BFS_IMG = "./bfs.img";



    /* Base toolchain & target flags */

    TOOLPREFIX = "mips-linux-gnu-";

    PMAX_FLAGS = "-march=mips64r2 -mabi=64 -EB -fno-pic -mno-abicalls";

    BASE_WARN = "-Wno-unused-variable -Wno-unused-but-set-variable -Wno-implicit-function-declaration -Wno-parentheses -Wno-char-subscripts -Wno-sign-compare -Wno-bool-operation -Wno-int-in-bool-context -Wno-pointer-compare";

    COMMON_DEFS = "-D__NP_NOHOST -DBSD -DSMALL";

    COMMON_INCS = "-Iarch/pmax/stand -Iarch/pmax/include -Iarch/pmax -Iarch -I. -I..nonportable.include -Ihead -isystem /usr/lib/gcc-cross/mips-linux-gnu/12/include -nostdinc";



    /* Derived compile flag sets */

    KERN_CFLAGS = "-march=mips64r2 -mabi=64 -EB -fno-pic -mno-abicalls -D__NP_NOHOST -DBSD -DSMALL -D_KERNEL -DKERNEL -Wno-unused-variable -Wno-unused-but-set-variable -Wno-implicit-function-declaration -Wno-parentheses -Wno-char-subscripts -Wno-sign-compare -Wno-bool-operation -Wno-int-in-bool-context -Wno-pointer-compare -Iarch/pmax/include -Iarch/pmax -Iarch -I. -I..nonportable.include -Ihead -isystem /usr/lib/gcc-cross/mips-linux-gnu/12/include -nostdinc";

    STAND_CFLAGS = "-march=mips64r2 -mabi=64 -EB -fno-pic -mno-abicalls -D__NP_NOHOST -DBSD -DSMALL -D_STAND -ffreestanding -fno-builtin -Wno-unused-variable -Wno-unused-but-set-variable -Wno-implicit-function-declaration -Wno-parentheses -Wno-char-subscripts -Wno-sign-compare -Wno-bool-operation -Wno-int-in-bool-context -Wno-pointer-compare -Iarch/pmax/stand -Iarch/pmax/include -Iarch/pmax -Iarch -I. -I..nonportable.include -Ihead -isystem /usr/lib/gcc-cross/mips-linux-gnu/12/include -nostdinc";

    SUB_CFLAGS = "-std=gnu99 -Wno-old-style-definition -march=mips64r2 -mabi=64 -EB -fno-pic -mno-abicalls -D__NP_NOHOST -DBSD -DSMALL -MMD -Wno-unused-variable -Wno-unused-but-set-variable -Wno-implicit-function-declaration -Wno-parentheses -Wno-char-subscripts -Wno-sign-compare -Wno-bool-operation -Wno-int-in-bool-context -Wno-pointer-compare -Iarch/pmax/include -Iarch/pmax -Iarch -I. -Ihead -isystem /usr/lib/gcc-cross/mips-linux-gnu/12/include -nostdinc";



    /* Tool commands */

    !hostcc = `cc`;

    !cc = `mips-linux-gnu-gcc`;

    !ld = `mips-linux-gnu-ld`;

    !objdump = `mips-linux-gnu-objdump`;

    !yacc = `bison -y`;

    !lex = `flex`;

    !sh = `/bin/sh`;

};

