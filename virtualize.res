/* Virtualization and staging rules for roosevelt (mips64eb / malta only) */
import cfg "config.res";

QEMU_BIN = "qemu-system-mips64";
QEMU_MACHINE = "malta";
QEMU_MEM = "128M";
GDBPORT = "26000";
DIRLIST = "etc/dirlist";
NOTICE_SRC = "./NOTICE.src";
NP_NOTICE_BLOCK = "./.np_notice_comment.txt";

MKFS_INC_DIR = "./.mkfs_inc";

rule checkvm : {
    invoke `/bin/sh -c 'command -v qemu-system-mips64 >/dev/null 2>&1 || { echo "ERROR: qemu-system-mips64 not found in PATH" >&2; exit 1; }'`;
};

rule stage_dirlist : {
    invoke `/bin/sh -c 'set -e; mkdir -p "./stage/bin" "./stage/etc" "./stage/usr" "./stage/boot/kernel"; if [ -f "etc/dirlist" ]; then while IFS= read -r line || [ -n "$line" ]; do clean=$(printf "%s\n" "$line" | sed "s/#.*//; s/^[[:space:]]*//; s/[[:space:]]*$//"); [ -n "$clean" ] || continue; dst=$(printf "%s\n" "$clean" | awk "{print \$1}"); src=$(printf "%s\n" "$clean" | awk "{print \$2}"); [ -n "$dst" ] && [ -n "$src" ] || continue; dst_rel=$(printf "%s\n" "$dst" | sed "s|^//*||"); src_rel=$(printf "%s\n" "$src" | sed "s|^//*||"); src_path="$PWD/$src_rel"; dst_path="./stage/$dst_rel"; mkdir -p "$dst_path"; if [ -d "$src_path" ]; then for f in "$src_path"/*; do [ -f "$f" ] || continue; base=$(basename "$f"); case "$base" in *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) continue ;; esac; cp "$f" "$dst_path/$base"; done; elif [ -f "$src_path" ]; then base=$(basename "$src_path"); case "$base" in *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) ;; *) cp "$src_path" "$dst_path/" ;; esac; fi; done < "etc/dirlist"; fi; if [ -f "sys/vmunix" ]; then cp -p "sys/vmunix" "./stage/vmunix"; cp -p "sys/vmunix" "./stage/boot/kernel/vmunix"; fi; if [ -f "arch/pmax/stand/sash.elf" ]; then cp -p "arch/pmax/stand/sash.elf" "./stage/boot/sash.elf"; fi'`;
};

rule gdbport : {
    invoke `/bin/sh -c 'echo 26000'`;
};

rule debugvm : checkvm stage_dirlist {

    invoke `/bin/sh -c 'set -e; if [ -f "arch/pmax/stand/sash.elf" ]; then img="arch/pmax/stand/sash.elf"; elif [ -f "sys/vmunix" ]; then img="sys/vmunix"; else echo "no kernel or sash.elf image built yet" >&2; exit 1; fi; echo "*** Starting qemu-system-mips64 (malta, big-endian) with GDB stub on tcp::26000 (-S)" >&2; exec qemu-system-mips64 -machine malta -m 128M -nographic -S -gdb tcp::26000 -kernel "$img"'`;
};

rule virtualize : checkvm stage_dirlist {
    invoke `/bin/sh -c 'set -e; if [ -f "arch/pmax/stand/sash.elf" ]; then exec qemu-system-mips64 -machine malta -m 128M -nographic -kernel arch/pmax/stand/sash.elf; elif [ -f "sys/vmunix" ]; then exec qemu-system-mips64 -machine malta -m 128M -nographic -kernel sys/vmunix; else echo "no kernel or sash.elf image built yet" >&2; exit 1; fi'`;
};

rule clean_virt : {
    invoke `rm -rf ./.simh-vax.ini ./.gdbport.sh ./.np_inc ./.mkfs_inc ./.np_notice_comment.txt ./stage`;
};

print "virtualize.res loaded (mips64eb / malta)";
done;
