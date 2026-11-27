import cfg "config.res";

fun comp_kern {
    invoke !cfg.cc $(cfg.KERN_CFLAGS) -c $(inputs) -o $(inputs:-.c).o;
};

fun comp_stand {
    invoke !cfg.cc $(cfg.STAND_CFLAGS) -c $(inputs) -o $(inputs:-.c).o;
};

autorule %.o : %.c {
    invoke !cfg.cc $(cfg.KERN_CFLAGS) -c $(target:-.o).c -o $(target);
};

rule objdir : {
    print "creating pmax build directories";
    invoke `mkdir -p sys/conf arch/pmax/stand head/sys etc`;
};

rule np_headers : objdir {
    printf "preparing nonportable headers in %s\n", "..nonportable.include";
    invoke `rm -rf ..nonportable.include ..makefs.include && mkdir -p ..nonportable.include ..makefs.include/sys`;
    invoke `find head -type f -name '*.h' | while IFS= read -r hdr; do rel=${hdr#head/}; sub=${rel%/*}; [ "$sub" != "$rel" ] && mkdir -p "..nonportable.include/$sub"; sed -e 's/#[[:space:]]*incl__np\([[:space:]]\|<\|"\|\$\)/#include_next\1/g' -e 's/#[[:space:]]*include__np\([[:space:]]\|<\|"\|\$\)/#include_next\1/g' -e 's/#[[:space:]]*incl\([[:space:]]\|<\|"\|\$\)/#include\1/g' "$hdr" > "..nonportable.include/$rel"; done`;

};

rule vmunix : objdir np_headers {
    invoke `/bin/sh -c 'set -e; objs=""; for c in sys/*.c; do [ -f "$c" ] || continue; o="${c%.c}.o"; mips-linux-gnu-gcc $(cfg.KERN_CFLAGS) -c "$c" -o "$o"; objs="$objs $o"; done; mips-linux-gnu-ld -melf64btsmip -T arch/pmax/kernel.ld -o sys/vmunix $objs arch/pmax/hal.o'`;
};

rule sash_gen : arch/pmax/stand/sash.y arch/pmax/stand/sash.l {
    print "generating sash parser and scanner";
    invoke !cfg.yacc -d -b arch/pmax/stand/sash.tab -p sash_yy -o arch/pmax/stand/sash.tab.c arch/pmax/stand/sash.y;
    invoke !cfg.lex -o arch/pmax/stand/sash.lex.c -Psash_yy arch/pmax/stand/sash.l;
};

rule stand : np_headers sash_gen {
    invoke !cfg.cc $(cfg.STAND_CFLAGS) -c -o arch/pmax/stand/stand_start.o arch/pmax/stand/stand_start.S;
    for ssrc in ( "arch/pmax/stand/stand_libc.c", "arch/pmax/stand/prom_io.c", "arch/pmax/stand/elf64_load.c", "arch/pmax/stand/env.c", "arch/pmax/stand/bfs_io.c", "arch/pmax/stand/boot.c", "arch/pmax/stand/sash.c" ) {
        inputs = $(ssrc);
        comp_stand;
    };
    invoke !cfg.cc $(cfg.STAND_CFLAGS) -w -c -o arch/pmax/stand/sash.tab.o arch/pmax/stand/sash.tab.c;
    invoke !cfg.cc $(cfg.STAND_CFLAGS) -w -c -o arch/pmax/stand/sash.lex.o arch/pmax/stand/sash.lex.c;
    invoke !cfg.ld -melf64btsmip -T arch/pmax/stand/stand.ld -o arch/pmax/stand/sash.elf arch/pmax/stand/stand_start.o arch/pmax/stand/stand_libc.o arch/pmax/stand/prom_io.o arch/pmax/stand/elf64_load.o arch/pmax/stand/env.o arch/pmax/stand/bfs_io.o arch/pmax/stand/boot.o arch/pmax/stand/sash.o arch/pmax/stand/sash.lex.o arch/pmax/stand/sash.tab.o arch/pmax/hal.o;
    invoke `mips-linux-gnu-objdump -S arch/pmax/stand/sash.elf > arch/pmax/stand/sash.asm`;
};

rule newfs_bfs : np_headers mkfs/newfs_bfs.c arch/pmax/stand/bfs.h {
    invoke !cfg.hostcc -O2 -Wall -o mkfs/newfs_bfs mkfs/newfs_bfs.c;
};

rule bfs : np_headers vmunix stand newfs_bfs {
    invoke `mkfs/newfs_bfs -s 4096 -f sys/vmunix:vmunix -f arch/pmax/stand/sash.elf:sash.elf ./bfs.img`;
};


rule fs_img : mkfs/newfs COPYING {
    invoke `mkfs/newfs -n 2048 -s 32768 fs.img COPYING`;
};

rule installvmunix : vmunix {
    invoke `mkdir -p ./stage/boot/kernel && cp -p sys/vmunix ./stage/boot/kernel/vmunix`;
};

rule clean : {
    putc "#";
    print " cleaning pmax build artifacts";
    invoke `rm -f sys/*.o sys/*.d sys/vmunix arch/pmax/stand/sash.elf arch/pmax/stand/stand_start.o arch/pmax/stand/stand_libc.o arch/pmax/stand/sash.asm mkfs/newfs mkfs/newfs_bfs fs.img ./bfs.img`;
};


rule all : objdir np_headers vmunix stand bfs {

    print U8"pmax targets ready";
};


all;
print "build.res finished";
done;
