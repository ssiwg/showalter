#
# Kernel object and source lists.
#
KERN_ASM=       ${ARCH_DIR}/locore.o ${ARCH_DIR}/swtch.o ${ARCH_DIR}/trampoline.o \
                ${ARCH_DIR}/kernelvec.o ${ARCH_DIR}/helpr.o

KERN_C_OBJS=    $S/kern/machdep.o $S/dev/cons.o $S/kern/subr_prf.o \
                ${ARCH_DIR}/hal.o ${ARCH_DIR}/dev/uart.o ${ARCH_DIR}/bootargs.o \
                ${ARCH_DIR}/vm/vm_page.o $S/kern/kern_lock.o $S/kern/subr_string.o \
                $S/kern/init_main.o $S/kern/init_main_boothowto.o ${ARCH_DIR}/vm/vm_map.o \
                ${ARCH_DIR}/machdep.o $S/kern/kern_sig.o $S/kern/trap.o \
                $S/kern/syscalls.o $S/kern/kern_proc.o $S/kern/vfs_bio.o \
                $S/ufs/ffs/ffs_alloc.o $S/kern/vfs_syscalls.o $S/ufs/ffs/ffs_vfsops.o \
                ${ARCH_DIR}/kern/trap.o $S/ufs/ffs/ffs_log.o $S/kern/kern_lockmgr.o \
                $S/kern/kern_descrip.o $S/miscfs/fifofs/fifo_vnops.o $S/kern/kern_exec.o \
                $S/kern/sys_generic.o $S/kern/kern_time.o $S/dev/plic.o \
                $S/dev/virtio_disk.o $S/kern/kern_sysctl.o $S/kern/imgact_elf.o \
                $S/kern/imgact_bang.o $S/_stack_chk.o

KERN_OBJS=      ${KERN_ASM} ${KERN_C_OBJS} vers.o
