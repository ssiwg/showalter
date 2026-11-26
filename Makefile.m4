define(`SHW_ARCH', `ifdef(`CFG_ARCH', `CFG_ARCH', `vax-virt')')dnl
define(`SHW_S', `ifdef(`CFG_S', `CFG_S', `sys')')dnl
define(`SHW_H', `ifdef(`CFG_H', `CFG_H', `head')')dnl
define(`SHW_L', `ifdef(`CFG_L', `CFG_L', `lib')')dnl
define(`SHW_B', `ifdef(`CFG_B', `CFG_B', `bin')')dnl
define(`SHW_E', `ifdef(`CFG_E', `CFG_E', `etc')')dnl
define(`SHW_U_DIR', `ifdef(`CFG_U_DIR', `CFG_U_DIR', `user')')dnl


define(`SHW_KERNCONF', `ifdef(`CFG_KERNCONF', `CFG_KERNCONF', `GENERIC')')dnl
define(`SHW_MEM', `ifdef(`CFG_VAX_MEM_MB', `CFG_VAX_MEM_MB', `256')')dnl
define(`SHW_CPUS', `ifdef(`CFG_CPUS', `CFG_CPUS', `1')')dnl
define(`SHW_VIRT', `ifdef(`CFG_VIRT_BACKEND', `CFG_VIRT_BACKEND', `ifelse(substr(SHW_ARCH, 0, 3), `vax', `simh', `qemu')')')dnl


S=              SHW_S
H=              SHW_H
L=              SHW_L
B=              SHW_B
E=              SHW_E
U_DIR=          SHW_U_DIR

DIRLIST?=       ifdef(`CFG_DIRLIST', `CFG_DIRLIST', `${E}/dirlist')

NOTICE_SRC?=    ifdef(`CFG_NOTICE_SRC', `CFG_NOTICE_SRC', `${.CURDIR}/NOTICE.src')


MACHINE=        SHW_ARCH
MACHINE_ARCH=   ifdef(`CFG_MACHINE_ARCH', `CFG_MACHINE_ARCH', `SHW_ARCH')
ARCH=           SHW_ARCH
ARCH_DIR=       arch/SHW_ARCH
KERNCONF=       SHW_KERNCONF

ifdef(`CFG_SYSNAME', `SHW_SYSNAME=    CFG_SYSNAME')
ifdef(`CFG_DEVICES', `SHW_DEVICES=    CFG_DEVICES')
VIRT_BACKEND=   SHW_VIRT

U?=             ifdef(`CFG_U', `CFG_U', `0')
C?=
O?=
A?=

.if !empty(O) && (${O:M/*} || {}${O:M.*})
.if ${U} == "1"
OBJDIR?=        ${O}${.CURDIR}

.else

OBJDIR?=        ${O}
.endif
.else
OBJDIR?=        ifdef(`CFG_OBJDIR', `CFG_OBJDIR', `.')
.endif

STAGING_DIR?=   ifdef(`CFG_STAGING_DIR', `CFG_STAGING_DIR', `${OBJDIR}/stage')
DESTDIR?=       ifdef(`CFG_DESTDIR', `CFG_DESTDIR', `${STAGING_DIR}')
BOOTARGS?=      ifdef(`CFG_BOOTARGS', `CFG_BOOTARGS', `')


SHELL?=         ifdef(`CFG_SHELL', `CFG_SHELL', `/bin/sh')
SHLDIR?=        ifdef(`CFG_SHLDIR', `CFG_SHLDIR', `')
SHLDIR_SUBDIR?= ifdef(`CFG_SHLDIR_SUBDIR', `CFG_SHLDIR_SUBDIR', `0')


.include "mk/config.mk"
.include "mk/toolchain.mk"
.include "mk/kernel.obj.mk"

.if ${CC:M*-gcc}
STRIP?=         ${CC:C/-gcc$/-strip/}
OBJCOPY?=       ${CC:C/-gcc$/-objcopy/}
.else
STRIP?=         strip
OBJCOPY?=       objcopy
.endif


GCC_INC!=       ${CC} -print-file-name=include
BASE_WARN=      -Wno-unused-variable -Wno-unused-but-set-variable \
                -Wno-implicit-function-declaration -Wno-parentheses \
                -Wno-char-subscripts -Wno-sign-compare \
                -Wno-bool-operation -Wno-int-in-bool-context -Wno-pointer-compare


CFLAGS:=        ${CFLAGS:N-Werror:N-pedantic:N-Wpedantic:N-Wno-unknown-attributes}

CFLAGS+=        -D__NP_NOHOST -DBSD -DSMALL ${BASE_WARN} \
                -Iarch/SHW_ARCH/include -Iarch/SHW_ARCH \
                -Iarch -I. -I${OBJDIR} -nostdinc -isystem ${GCC_INC}
ifdef(`CFG_SYSNAME', `CFLAGS+=        -DSHW_SYSNAME=\"CFG_SYSNAME\"')
ifdef(`CFG_KERNCONF', `CFLAGS+=        -DSHW_KERNCONF=\"CFG_KERNCONF\"')

ifelse(substr(SHW_ARCH, 0, 4), `rv64',

`KERN_ASM_FLAGS= -march=rv64gc',
`KERN_ASM_FLAGS=')


.if ${C} == "OPTIMIZE" && (${O} == "CC" || empty(O))
CFLAGS+=        ${A:U-O2}

.elif ${C} == "CFLAGS" && !empty(A)

CFLAGS+=        ${A}
.elif ${C} == "LDFLAGS" && !empty(A)
LDFLAGS+=       ${A}
.elif ${C} == "CC" && !empty(A)
CC=             ${A}
.endif


KERN_CFLAGS=    ${CFLAGS} -D_KERNEL -DKERNEL
UNPRIVILEGED=   ${U:M1:S/1/1/}:U0

.include "mk/user.mk"

SUB_CFLAGS=     -std=gnu99 -Wno-old-style-definition \

                -D__NP_NOHOST -DBSD -DSMALL -MMD ${BASE_WARN} \
                -I${.CURDIR}/arch/SHW_ARCH/include -I${.CURDIR}/arch/SHW_ARCH \
                -I${.CURDIR}/arch -I${.CURDIR} \
                -I${.CURDIR}/SHW_H -I${OBJDIR} -nostdinc -isystem${GCC_INC} \
                -include ${.CURDIR}/SHW_H/sys/opt_config.h

ifdef(`CFG_SYSNAME', `SUB_CFLAGS+=    -DSHW_SYSNAME=\"CFG_SYSNAME\"')
ifdef(`CFG_KERNCONF', `SUB_CFLAGS+=    -DSHW_KERNCONF=\"CFG_KERNCONF\"')

SUB_ULIB=       ${ULIB:S|^|${.CURDIR}/|}
SUB_USER_LD=    ${.CURDIR}/${USER_LD}


NP_INC_DIR=      ${OBJDIR}/.np_inc
MKFS_INC_DIR=    ${OBJDIR}/.mkfs_inc
NP_NOTICE_BLOCK= ${OBJDIR}/.np_notice_comment.txt
NOTICE_AWK=      BEGIN { block = ""; while ((getline line < nfile) > 0) block = block line "\n"; close(nfile); sub(/\n$$/, "", block); }
STAGE_SKIP_EXT=  *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~

.PHONY: all build clobber objdir subdirs vmunix world installworld installvmunix \
        install depend cleandir clean cleanworld cleanvmunix lint fmt \
        virtualize debugvm gdbport checkvm stage_dirlist \
        np_headers np_notice_block disthead lint_headers etc_glob shell_prog

all: objdir np_headers vmunix world fs.img
build: all
clobber: cleandir

objdir:
        @if [ "${OBJDIR}" != "." ]; then \
                mkdir -p "${OBJDIR}/SHW_S/conf" \
                    "${OBJDIR}/arch/SHW_ARCH" \
                    "${OBJDIR}/SHW_H/sys" \

                    "${OBJDIR}/SHW_L" \
                    "${OBJDIR}/SHW_B" \
                    "${OBJDIR}/SHW_E" \
                    "${OBJDIR}/mkfs"; \
        else \
                mkdir -p "SHW_S/conf" \
                    "SHW_H/sys" \

                    "SHW_E"; \

        fi


np_notice_block:
        @set -e; \
        mkdir -p "${OBJDIR}"; \
        if [ -f "${NOTICE_SRC}" ]; then \
                awk 'BEGIN { print "/*" } { print " * " $$0 } END { print " */" }' \
                    "${NOTICE_SRC}" > "${NP_NOTICE_BLOCK}"; \

        else \
                printf '/*\n * Copyright (c) project contributors. All rights reserved.\n */\n' \
                    > "${NP_NOTICE_BLOCK}"; \
        fi

np_headers: np_notice_block
        @set -e; \
        rm -rf "${NP_INC_DIR}" "${MKFS_INC_DIR}"; \
        mkdir -p "${NP_INC_DIR}" "${MKFS_INC_DIR}/sys"; \
        find "SHW_H" -type f -name '*.h' | while IFS= read -r hdr; do \
                rel="$${hdr#SHW_H/}"; \
                mkdir -p "${NP_INC_DIR}/$$(dirname "$$rel")"; \

                awk -v nfile="${NP_NOTICE_BLOCK}" '${NOTICE_AWK} \
                { \
                        gsub(/\/\*-[[:space:]]*(copyrights|notice|license)[[:space:]]*;[[:space:]]*\*\//, block); \
                        gsub(/#[[:space:]]*incl__np([[:space:]]|<|"|$$)/, "#include_next\\1"); \
                        gsub(/#[[:space:]]*include__np\b/, "#include_next"); \
                        gsub(/#[[:space:]]*incl([[:space:]]|<|"|$$)/, "#include\\1"); \
                        print; \
                }' "$$hdr" > "${NP_INC_DIR}/$$rel"; \
        done; \
        for sh in fs.h param.h spinlock.h sleeplock.h; do \
                if [ -f "${NP_INC_DIR}/sys/$$sh" ]; then \
                        cp -p "${NP_INC_DIR}/sys/$$sh" "${MKFS_INC_DIR}/sys/$$sh"; \
                fi; \
        done

disthead: np_notice_block
        @set -e; \
        echo "==> Expanding devel header placeholders from ${NOTICE_SRC}"; \
        find "SHW_S" "SHW_H" "SHW_L" "SHW_B" mkfs -type f \
            \( -name '*.c' -o -name '*.h' -o -name '*.S' -o -name '*.s' \) 2>/dev/null | \
        while IFS= read -r src; do \
                tmp="$${src}.disthead.tmp"; \
                awk -v nfile="${NP_NOTICE_BLOCK}" '${NOTICE_AWK} \
                { \
                        gsub(/\/\*-[[:space:]]*(copyrights|notice|license|devel|todo-hdr)[[:space:]]*;[[:space:]]*\*\//, block); \

                        print; \
                }' "$$src" > "$$tmp"; \
                mv "$$tmp" "$$src"; \
        done; \
        ${MAKE} lint_headers


lint_headers:
        @set -e; \
        echo "==> Linting headers and source notices"; \
        bad=0; \
        for f in $$(find "SHW_S" "SHW_H" "SHW_L" "SHW_B" mkfs -type f \
            \( -name '*.c' -o -name '*.h' -o -name '*.S' -o -name '*.s' \) 2>/dev/null); do \
                if grep -nE '/\*-[[:space:]]*(copyrights|notice|license|devel|todo-hdr)[[:space:]]*;[[:space:]]*\*/' \
                    "$$f" >/dev/null 2>&1; then \
                        echo "lint: unexpanded placeholder in $$f" >&2; \

                        bad=1; \
                fi; \
                case "$$f" in \
                "SHW_H"/*.h|"SHW_H"/sys/*.h) \
                        guard=$$(basename "$$f" | tr '[:lower:]./' '[:upper:]__'); \
                        if ! grep -qE "^#ifndef[[:space:]]+_?[A-Z0-9_]+_H_?" "$$f"; then \
                                echo "lint: missing include guard in $$f" >&2; \

                                bad=1; \
                        fi; \
                        ;; \
                esac; \
        done; \
        if [ "$$bad" -ne 0 ]; then \
                exit 1; \
        fi; \
        echo "==> Header lint passed"

subdirs: objdir np_headers ulib

        @for base in SHW_L SHW_B; do \
                [ -d "$$base" ] || continue; \
                for d in "$$base"/*; do \
                        [ -d "$$d" ] && [ -f "$$d/Makefile" ] || continue; \

                        echo "==> $$d"; \
                        case "${STAGING_DIR}" in \
                        /*) abs_stage="${STAGING_DIR}" ;; \
                        *) abs_stage="${.CURDIR}/${STAGING_DIR}" ;; \
                        esac; \
                        stage_dest="$${DESTDIR#$${abs_stage}}"; \
                        stage_dest="$${stage_dest#/}"; \
                        if [ -n "$$stage_dest" ]; then \
                                sub_destdir="$${abs_stage}/$$stage_dest"; \
                        else \
                                sub_destdir="${STAGING_DIR}"; \
                        fi; \
                        ${MAKE} -C "$$d" TOP="${.CURDIR}" CC="${CC}" LD="${LD}" \
                            OBJDUMP="${OBJDUMP}" CFLAGS="${SUB_CFLAGS}" \
                            LDFLAGS="${LDFLAGS}" ULIB="${SUB_ULIB}" \
                            USER_LD="${SUB_USER_LD}" DESTDIR="$$sub_destdir" \
                            install || exit 1; \
                done; \
        done


etc_glob: objdir np_headers ulib SHW_E/glob.c
        @if [ -f "SHW_E/glob.c" ]; then \
                echo "==> SHW_E/glob"; \
                ${CC} ${CFLAGS} -o ${OBJDIR}/SHW_E/glob.o -c SHW_E/glob.c; \
                ${LD} ${LDFLAGS} -T ${USER_LD} -o ${OBJDIR}/SHW_E/glob \
                    ${OBJDIR}/SHW_E/glob.o ${ULIB}; \
        fi

shell_prog: objdir np_headers ulib
        @if [ -n "${SHLDIR}" ]; then \
                sh_rel=$$(printf '%s\n' "${SHLDIR}" | sed 's|^//*||'); \
                case "$$sh_rel" in \
                *.c) \

                        sh_src="${.CURDIR}/$$sh_rel"; \
                        sh_out="${OBJDIR}/$${sh_rel%.c}"; \
                        if [ -f "$$sh_src" ]; then \
                                echo "==> $$sh_rel"; \
                                mkdir -p "$$(dirname "$$sh_out")"; \
                                ${CC} ${CFLAGS} -o "$${sh_out}.o" -c "$$sh_src"; \
                                ${LD} ${LDFLAGS} -T ${USER_LD} -o "$$sh_out" \
                                    "$${sh_out}.o" ${ULIB}; \
                        fi; \
                        ;; \
                */Makefile) \
                        sh_dir="${.CURDIR}/$$(dirname "$$sh_rel")"; \
                        if [ -d "$$sh_dir" ]; then \
                                echo "==> ${MAKE} -C $$sh_dir"; \

                                ${MAKE} -C "$$sh_dir" TOP="${.CURDIR}" \
                                    SHELL="${SHELL}" CC="${CC}" LD="${LD}" \
                                    OBJDUMP="${OBJDUMP}" CFLAGS="${SUB_CFLAGS}" \
                                    LDFLAGS="${LDFLAGS}" ULIB="${SUB_ULIB}" \
                                    USER_LD="${SUB_USER_LD}" \
                                    DESTDIR="${STAGING_DIR}" install || exit 1; \
                        fi; \
                        ;; \
                *) \
                        if [ "${SHLDIR_SUBDIR}" = "1" ] && \
                            [ -d "${.CURDIR}/$$sh_rel" ] && \

                            [ -f "${.CURDIR}/$$sh_rel/Makefile" ]; then \
                                echo "==> ${MAKE} -C ${.CURDIR}/$$sh_rel"; \
                                ${MAKE} -C "${.CURDIR}/$$sh_rel" \
                                    TOP="${.CURDIR}" SHELL="${SHELL}" \
                                    CC="${CC}" LD="${LD}" OBJDUMP="${OBJDUMP}" \
                                    CFLAGS="${SUB_CFLAGS}" LDFLAGS="${LDFLAGS}" \
                                    ULIB="${SUB_ULIB}" USER_LD="${SUB_USER_LD}" \
                                    DESTDIR="${STAGING_DIR}" install || exit 1; \

                        fi; \

                        ;; \
                esac; \
        fi

vmunix: objdir np_headers SHW_S/vmunix

world: objdir np_headers subdirs ${UPROGS} etc_glob shell_prog mkfs/newfs


installvmunix: vmunix
        @mkdir -p "${DESTDIR}/boot/kernel"
        cp -p SHW_S/vmunix "${DESTDIR}/boot/kernel/vmunix"
        @if [ -f SHW_S/vmunix.sym ]; then \
                cp -p SHW_S/vmunix.sym "${DESTDIR}/boot/kernel/vmunix.sym"; \
        fi

installworld: world stage_dirlist
        @mkdir -p "${DESTDIR}/bin" "${DESTDIR}/etc" "${DESTDIR}/usr"

        @if [ -d "${STAGING_DIR}/bin" ]; then \
                for f in "${STAGING_DIR}/bin"/*; do \
                        [ -f "$$f" ] || continue; \

                        case "$$f" in \
                        *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) \
                                continue ;; \
                        esac; \
                        cp -p "$$f" "${DESTDIR}/bin/"; \
                done; \
        fi
        @if [ -d "${STAGING_DIR}/etc" ]; then \
                for f in "${STAGING_DIR}/etc"/*; do \
                        [ -f "$$f" ] || continue; \
                        case "$$f" in \
                        *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) \
                                continue ;; \
                        esac; \

                        cp -p "$$f" "${DESTDIR}/etc/"; \
                done; \
        fi
        @if [ -d "${STAGING_DIR}/usr" ]; then \
                find "${STAGING_DIR}/usr" -type f \
                    ! -name '*.c' ! -name '*.h' ! -name '*.S' ! -name '*.s' \
                    ! -name '*.o' ! -name '*.d' ! -name '*.asm' ! -name '*.sym' \

                    ! -name '*.mk' ! -name '*.bak' ! -name '*~' | \
                while IFS= read -r f; do \
                        rel="$${f#${STAGING_DIR}/}"; \
                        mkdir -p "${DESTDIR}/$$(dirname "$$rel")"; \
                        cp -p "$$f" "${DESTDIR}/$$rel"; \
                done; \
        fi

install: installvmunix installworld

depend: objdir np_headers
        @for f in ${KERN_C_OBJS:R:S/$/.c/} ${UPROGS:R:S/$/.c/}; do \

                if [ -f "$$f" ]; then \
                        ${CC} ${KERN_CFLAGS} -MM -MT "$${f%.c}.o" \
                            -MF "$${f%.c}.d" "$$f"; \
                fi; \
        done

.for kobj in ${KERN_C_OBJS}
${kobj}: ${kobj:R}.c
        @mkdir -p ${.TARGET:H}
        ${CC} ${KERN_CFLAGS} -c -o ${.TARGET} ${.IMPSRC}
.endfor

.for kasm in ${KERN_ASM}
${kasm}: ${kasm:R}.S
        @mkdir -p ${.TARGET:H}
        ${CC} ${KERN_ASM_FLAGS} -g ${DETFLAGS} -D_KERNEL -DKERNEL \
            -include SHW_H/sys/opt_config.h -I`SHW_H' -I${ARCH_DIR}/include \
            -I${ARCH_DIR} -Iarch -I. -c -o ${.TARGET} ${.IMPSRC}
.endfor

.if !empty(OSRELEASE)
_MK_RFLAG=      -r "${OSRELEASE}"

.else
_MK_RFLAG=
.endif

SHW_H/sys/ver.h: SHW_S/conf/newvers.sh
        @mkdir -p ${.TARGET:H} sys
        sh SHW_S/conf/newvers.sh -m ${MACHINE} -i ${KERNCONF} ${_MK_RFLAG}
        @: > ${.TARGET}


vers.c: objdir SHW_S/conf/newvers.sh
        @mkdir -p "${OBJDIR}" "SHW_H/sys"
        sh SHW_S/conf/newvers.sh -m ${MACHINE} -i ${KERNCONF} ${_MK_RFLAG}
        @if [ "${OBJDIR}" != "." ] && [ -f vers.c ]; then \
                mv vers.c "${OBJDIR}/vers.c"; \
        fi

vers.o: objdir vers.c
        @mkdir -p ${.TARGET:H}
        ${CC} ${KERN_CFLAGS} -c -o ${.TARGET} ${.IMPSRC}

ifelse(substr(SHW_ARCH, 0, 3), `vax',
`SHW_S/vmunix: ${KERN_OBJS} ${ARCH_DIR}/kernel.ld
        ${LD} ${LDFLAGS} -T ${ARCH_DIR}/kernel.ld -o SHW_S/vmunix.elf \
            ${KERN_OBJS:N${ARCH_DIR}/kernel.ld}

        ${OBJDUMP} -S SHW_S/vmunix.elf > SHW_S/vmunix.asm
        ${OBJDUMP} -t SHW_S/vmunix.elf | \
            sed '\''1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d'\'' > SHW_S/vmunix.sym
        cp -p SHW_S/vmunix.elf SHW_S/vmunix.stripped
        ${STRIP} SHW_S/vmunix.stripped
        ${OBJCOPY} -O binary SHW_S/vmunix.stripped ${.TARGET}',

`SHW_S/vmunix: ${KERN_OBJS} ${ARCH_DIR}/kernel.ld
        ${LD} ${LDFLAGS} -T ${ARCH_DIR}/kernel.ld -o ${.TARGET} \
            ${KERN_OBJS:N${ARCH_DIR}/kernel.ld}
        ${OBJDUMP} -S ${.TARGET} > SHW_S/vmunix.asm
        ${OBJDUMP} -t ${.TARGET} | \
            sed '\''1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d'\'' > SHW_S/vmunix.sym')

MKFS_INCFLAGS=  -I${MKFS_INC_DIR}


.if defined(SHADOW_HOSTONLY_mkfs) && ${SHADOW_HOSTONLY_mkfs} == "1"
MKFS_CC=        ${HOSTCC}
.else
MKFS_CC=        ${CC}
.endif

mkfs/newfs: np_headers mkfs/mkfs.c SHW_H/sys/fs.h SHW_H/sys/param.h
        @mkdir -p ${.TARGET:H}
        ${MKFS_CC} ${MKFS_INCFLAGS} -o ${.TARGET} mkfs/mkfs.c


stage_dirlist: stage_user vmunix etc_glob shell_prog
        @set -e; \
        rm -rf "${STAGING_DIR}"; \
        mkdir -p "${STAGING_DIR}/bin" "${STAGING_DIR}/etc"; \
        if [ -f "${DIRLIST}" ]; then \
                while IFS= read -r line || [ -n "$$line" ]; do \

                        clean=$$(printf '\''%s\n'\'' "$$line" | \
                            sed '\''s/#.*//; s/^[[:space:]]*//; s/[[:space:]]*$$//'\''); \
                        [ -n "$$clean" ] || continue; \
                        dst=$$(printf '\''%s\n'\'' "$$clean" | awk '\''{print $$1}'\''); \
                        src=$$(printf '\''%s\n'\'' "$$clean" | awk '\''{print $$2}'\''); \
                        [ -n "$$dst" ] && [ -n "$$src" ] || continue; \
                        dst_rel=$$(printf '\''%s\n'\'' "$$dst" | sed '\''s|^//*||'\''); \
                        src_rel=$$(printf '\''%s\n'\'' "$$src" | sed '\''s|^//*||'\''); \
                        src_path="$$PWD/$$src_rel"; \
                        dst_path="${STAGING_DIR}/$$dst_rel"; \
                        mkdir -p "$$dst_path"; \
                        if [ -d "$$src_path" ]; then \

                                for f in "$$src_path"/*; do \
                                        [ -f "$$f" ] || continue; \
                                        base=$$(basename "$$f"); \
                                        case "$$base" in \

                                        *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) \
                                                continue ;; \
                                        esac; \
                                        if [ "$$src_rel" = "bin" ] && \
                                            [ -f "${STAGING_BIN_DIR}/$$base" ]; then \
                                                cp "${STAGING_BIN_DIR}/$$base" \
                                                    "$$dst_path/$$base"; \

                                        else \
                                                cp "$$f" "$$dst_path/$$base"; \
                                        fi; \
                                done; \

                        elif [ -f "$$src_path" ]; then \

                                base=$$(basename "$$src_path"); \
                                case "$$base" in \
                                *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) \
                                        ;; \
                                *) \
                                        cp "$$src_path" "$$dst_path/"; \
                                        ;; \
                                esac; \
                        fi; \
                done < "${DIRLIST}"; \
        fi; \
        if [ -d "${STAGING_BIN_DIR}" ]; then \
                mkdir -p "${STAGING_DIR}/bin"; \
                for f in "${STAGING_BIN_DIR}"/*; do \
                        [ -f "$$f" ] || continue; \
                        base=$$(basename "$$f"); \
                        case "$$base" in \

                        *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) \
                                continue ;; \
                        esac; \
                        cp "$$f" "${STAGING_DIR}/bin/"; \
                done; \
        fi; \
        for base in SHW_L SHW_B; do \
                [ -d "$$base" ] || continue; \
                for d in "$$base"/*; do \
                        [ -d "$$d" ] || continue; \
                        subname=$$(basename "$$d"); \
                        if [ -d "$$d/stage" ]; then \
                                find "$$d/stage" -type f \
                                    ! -name '\''*.c'\'' ! -name '\''*.h'\'' \
                                    ! -name '\''*.S'\'' ! -name '\''*.s'\'' \
                                    ! -name '\''*.o'\'' ! -name '\''*.d'\'' \
                                    ! -name '\''*.asm'\'' ! -name '\''*.sym'\'' \
                                    ! -name '\''*.mk'\'' ! -name '\''*.bak'\'' \
                                    ! -name '\''*~'\'' | \
                                while IFS= read -r sf; do \
                                        srel="$${sf#$$d/stage/}"; \
                                        mkdir -p "${STAGING_DIR}/$$(dirname "$$srel")"; \
                                        cp -p "$$sf" "${STAGING_DIR}/$$srel"; \
                                done; \
                        fi; \
                        if [ "$$base" = "SHW_B" ]; then \

                                if [ -f "$$d/$$subname" ]; then \
                                        cp -p "$$d/$$subname" \
                                            "${STAGING_DIR}/bin/$$subname"; \
                                elif [ -f "$$d/_$$subname" ]; then \
                                        cp -p "$$d/_$$subname" \
                                            "${STAGING_DIR}/bin/$$subname"; \
                                fi; \
                        fi; \
                done; \

        done; \
        if [ -n "${SHLDIR}" ]; then \
                sh_rel=$$(printf '\''%s\n'\'' "${SHLDIR}" | sed '\''s|^//*||'\''); \
                sh_prog_path="${SHELL}"; \
                [ -n "$$sh_prog_path" ] || sh_prog_path="/bin/sh"; \
                sh_dst_name=$$(basename "$$sh_prog_path"); \
                [ -n "$$sh_dst_name" ] || sh_dst_name="sh"; \
                case "$$sh_rel" in \
                *.c) \
                        sh_out="${OBJDIR}/$${sh_rel%.c}"; \
                        if [ -f "$$sh_out" ]; then \
                                mkdir -p "${STAGING_DIR}/bin"; \
                                cp -p "$$sh_out" \
                                    "${STAGING_DIR}/bin/$$sh_dst_name"; \
                        fi; \
                        ;; \
                */Makefile) \
                        sh_dir="${.CURDIR}/$$(dirname "$$sh_rel")"; \
                        for cand in "$$sh_dir/$$sh_dst_name" \
                            "$$sh_dir/sh" \
                            "$$sh_dir/stage/bin/$$sh_dst_name" \
                            "$$sh_dir/stage/bin/sh"; do \
                                if [ -f "$$cand" ]; then \

                                        mkdir -p "${STAGING_DIR}/bin"; \
                                        cp -p "$$cand" \
                                            "${STAGING_DIR}/bin/$$sh_dst_name"; \
                                        break; \
                                fi; \
                        done; \
                        ;; \
                *) \
                        if [ -d "${.CURDIR}/$$sh_rel" ]; then \
                                for cand in "${.CURDIR}/$$sh_rel/$$sh_dst_name" \
                                    "${.CURDIR}/$$sh_rel/sh" \
                                    "${.CURDIR}/$$sh_rel/stage/bin/$$sh_dst_name" \
                                    "${.CURDIR}/$$sh_rel/stage/bin/sh"; do \
                                        if [ -f "$$cand" ]; then \
                                                mkdir -p "${STAGING_DIR}/bin"; \
                                                cp -p "$$cand" \
                                                    "${STAGING_DIR}/bin/$$sh_dst_name"; \
                                                break; \
                                        fi; \
                                done; \
                        fi; \
                        ;; \

                esac; \
        fi; \
        if [ -f "${OBJDIR}/SHW_E/glob" ]; then \
                mkdir -p "${STAGING_DIR}/etc"; \

                cp -p "${OBJDIR}/SHW_E/glob" "${STAGING_DIR}/etc/glob"; \
        fi; \
        if [ -d "${STAGING_ETC_DIR}" ]; then \
                mkdir -p "${STAGING_DIR}/etc"; \
                for f in "${STAGING_ETC_DIR}"/*; do \
                        [ -f "$$f" ] || continue; \
                        base=$$(basename "$$f"); \
                        case "$$base" in \
                        *.c|*.h|*.S|*.s|*.o|*.d|*.asm|*.sym|*.mk|*.bak|*~) \
                                continue ;; \
                        esac; \
                        cp "$$f" "${STAGING_DIR}/etc/"; \
                done; \
        fi; \
        if [ -f "SHW_S/vmunix" ]; then \

                cp -p "SHW_S/vmunix" "${STAGING_DIR}/vmunix"; \
        fi

SHW_S/ver.h: SHW_H/sys/ver.h
        @mkdir -p ${.TARGET:H}

        cp -p SHW_H/sys/ver.h ${.TARGET}

fs.img: mkfs/newfs COPYING stage_dirlist

        @set -e; \
        bytes=$$(wc -c < COPYING); \
        if [ -d "${STAGING_DIR}" ]; then \
                for f in $$(find "${STAGING_DIR}" -type f); do \
                        b=$$(wc -c < "$$f"); \
                        bytes=$$((bytes + b)); \
                done; \
        fi; \
        data_blks=$$(((bytes + 1023) / 1024)); \

        ind_blks=$$((data_blks / 64 + 64)); \
        meta_pad=1536; \
        total_blks=$$((data_blks + ind_blks + meta_pad)); \
        if [ "$$total_blks" -lt 32768 ]; then \
                total_blks=32768; \
        fi; \
        inodes=$$((total_blks / 4)); \
        if [ "$$inodes" -lt 2048 ]; then \
                inodes=2048; \
        fi; \
        if [ "$$inodes" -gt 8192 ]; then \
                inodes=8192; \
        fi; \
        extra_args=""; \
        [ -d "${STAGING_DIR}/bin" ] && \
            extra_args="$$extra_args -b ${STAGING_DIR}/bin"; \
        [ -d "${STAGING_DIR}/etc" ] && \
            extra_args="$$extra_args -e ${STAGING_DIR}/etc"; \
        [ -d "${STAGING_DIR}/usr" ] && \

            extra_args="$$extra_args -u ${STAGING_DIR}/usr"; \
        mkfs/newfs -n "$$inodes" -s "$$total_blks" $$extra_args fs.img COPYING

.for dfile in ${KERN_OBJS:R:S/$/.d/} ${UPROGS:R:S/$/.d/}
.-include "${dfile}"
.endfor

GDBPORT!=       expr `id -u` % 5000 + 25000
SIMH_VAX?=      vax
QEMU_VAX?=      qemu-system-vax
VAX_MEM_MB?=    SHW_MEM
CPUS?=          SHW_CPUS
SIMH_INI=       ${OBJDIR}/.simh-vax.ini


.if ${VIRT_BACKEND} == "qemu"
ifelse(substr(SHW_ARCH, 0, 3), `vax',
`QEMU_BIN=       ${QEMU_VAX}
QEMUOPTS=       -machine virt -bios none -kernel SHW_S/vmunix -m ${VAX_MEM_MB}M \
                -smp ${CPUS} -nographic
QEMUOPTS+=      -drive file=fs.img,if=none,format=raw,id=x0

QEMUOPTS+=      -device virtio-blk-device,drive=x0',

`QEMU_BIN=       ${QEMU}
QEMUOPTS=       -machine virt -bios none -kernel SHW_S/vmunix -m 128M \
                -smp ${CPUS} -nographic
QEMUOPTS+=      -global virtio-mmio.force-legacy=false
QEMUOPTS+=      -drive file=fs.img,if=none,format=raw,id=x0
QEMUOPTS+=      -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0')
.if !empty(BOOTARGS)
QEMUOPTS+=      -append ${BOOTARGS:Q}
.endif
QEMUGDB!=       sh -c '\''if ${QEMU_BIN} -help 2>/dev/null | grep -q -- "-gdb"; then echo "-gdb tcp::${GDBPORT}"; else echo "-s -p ${GDBPORT}"; fi'\''
.endif

${SIMH_INI}: vmunix fs.img
        @set -e; \
        mkdir -p "${OBJDIR}"; \
        { \
                printf '\''set cpu %sM\n'\'' "${VAX_MEM_MB}"; \

                printf '\''attach -r rq0 fs.img\n'\''; \
                printf '\''load %s -o 0\n'\'' "SHW_S/vmunix"; \
                printf '\''deposit pc 0\n'\''; \

                printf '\''go\n'\''; \
        } > "${SIMH_INI}"

.gdbinit: .gdbinit.tmpl-riscv

        sed "s/:1234/:${GDBPORT}/" < ${.ALLSRC} > ${.TARGET}

checkvm:

        @if [ "${VIRT_BACKEND}" = "simh" ]; then \
                command -v "${SIMH_VAX}" >/dev/null 2>&1 || { \
                        echo "ERROR: SIMH VAX binary '\''${SIMH_VAX}'\'' not found in PATH" >&2; \
                        exit 1; \
                }; \
        elif [ "${VIRT_BACKEND}" = "qemu" ]; then \

                command -v "${QEMU_BIN}" >/dev/null 2>&1 || { \
                        echo "ERROR: QEMU binary '\''${QEMU_BIN}'\'' not found in PATH" >&2; \
                        exit 1; \
                }; \
                if [ -n "${MIN_QEMU_VERSION}" ]; then \
                        ver=$$("${QEMU_BIN}" --version | head -n 1 | \
                            sed -E "s/^QEMU emulator version ([0-9]+\.[0-9]+)\..*/\1/"); \
                        if [ "$$(echo "$$ver >= ${MIN_QEMU_VERSION}" | bc)" -eq 0 ]; then \
                                echo "ERROR: Need qemu version >= ${MIN_QEMU_VERSION}" 1>&2; \
                                exit 1; \
                        fi; \
                fi; \
        else \
                echo "ERROR: Unknown VIRT_BACKEND='\''${VIRT_BACKEND}'\'' (expected '\''simh'\'' or '\''qemu'\'')" >&2; \
                exit 1; \
        fi

virtualize: checkvm all ${SIMH_INI}

        @if [ "${VIRT_BACKEND}" = "simh" ]; then \
                "${SIMH_VAX}" "${SIMH_INI}"; \
        else \
                "${QEMU_BIN}" ${QEMUOPTS}; \
        fi

debugvm: checkvm vmunix fs.img .gdbinit
        @if [ "${VIRT_BACKEND}" = "simh" ]; then \

                printf '\''set cpu %sM\nattach -r rq0 fs.img\nload -o 0 %s\ndeposit pc 0\n'\'' \
                    "${VAX_MEM_MB}" "SHW_S/vmunix" > "${SIMH_INI}"; \
                echo "*** Starting SIMH (${SIMH_VAX}) at PC=0; use '\''step'\''/'\''cont'\''/'\''examine'\'' in SIMH console." 1>&2; \
                "${SIMH_VAX}" "${SIMH_INI}"; \
        else \
                echo "*** Now run '\''gdb'\'' in another window." 1>&2; \
                "${QEMU_BIN}" ${QEMUOPTS} -S ${QEMUGDB}; \
        fi

gdbport:
        @echo ${GDBPORT}

cleanvmunix:
        rm -f SHW_S/*.o SHW_S/*.d SHW_S/*.asm SHW_S/*.sym SHW_S/vmunix SHW_S/vmunix.elf \
            SHW_S/vmunix.stripped ${ARCH_DIR}/*.o ${ARCH_DIR}/*.d \
            vers.c vers.o version .version SHW_H/sys/ver.h SHW_H/sys/opt_config.h

cleanworld:
        @for base in SHW_L SHW_B; do \
                [ -d "$$base" ] || continue; \
                for d in "$$base"/*; do \
                        [ -d "$$d" ] && [ -f "$$d/Makefile" ] || continue; \
                        echo "==> clean $$d"; \

                        ${MAKE} -C "$$d" clean || exit 1; \
                done; \
        done
        rm -f SHW_L/*.o SHW_L/*.d SHW_L/usys.S SHW_B/*.o SHW_B/*.d SHW_E/glob.o SHW_E/glob \
            mkfs/*.o mkfs/*.d mkfs/newfs fs.img ${UPROGS} ${GEN_MK} ${SHADOW_GEN}
        rm -rf "${STAGING_DIR}" "${NP_INC_DIR}" "${MKFS_INC_DIR}" \
            "${NP_NOTICE_BLOCK}"

clean: cleanvmunix cleanworld
        rm -f *.tex *.dvi *.idx *.aux *.log *.ind *.ilg .gdbinit ${SIMH_INI}

cleandir: clean

lint: lint_headers
        @echo "Lint complete."


INDENT?=        indent
INDENT_PRO?=    ${.CURDIR}/.indent.pro
FMT_SRCS!=      sh -c '\''for p in "SHW_S"/*.c "SHW_H"/*.h "SHW_H"/sys/*.h "SHW_L"/*.c "SHW_B"/*.c mkfs/*.c; do [ -s "$$p" ] && printf "%s\n" "$$p"; done'\''

fmt:
        @set -e; \

        if [ -z "${FMT_SRCS}" ]; then \
                echo "fmt: no non-empty C source or header files found"; \

                exit 0; \
        fi; \
        prof_arg=""; \
        ${INDENT} $${prof_arg} ${FMT_SRCS}; \
        echo "Formatted ${FMT_SRCS}"
