LIB_DIR?=       lib
BIN_DIR?=       bin
HEAD_DIR?=      head
ETC_DIR?=       etc
ARCH_DIR?=      arch/${MACHINE}
OBJDIR?=        .
STAGING_BIN_DIR?= ${OBJDIR}/bin
STAGING_ETC_DIR?= ${OBJDIR}/etc

.if exists(${ARCH_DIR}/helpr.S)
_ARCH_HELPR_OBJ= ${ARCH_DIR}/helpr.o
.else
_ARCH_HELPR_OBJ=
.endif

_BASE_ULIB=     ${LIB_DIR}/libc.o ${LIB_DIR}/usys.o ${_ARCH_HELPR_OBJ} ${LIB_DIR}/malloc.o \
                ${LIB_DIR}/getopt.o ${LIB_DIR}/stdlib.o ${ARCH_DIR}/setjmp.o \
                ${LIB_DIR}/fnmatch.o ${LIB_DIR}/environ.o ${LIB_DIR}/isatty.o \
                ${LIB_DIR}/string.o ${LIB_DIR}/crypt.o ${LIB_DIR}/passwd.o \
                ${LIB_DIR}/dir.o ${LIB_DIR}/stdio.o ${LIB_DIR}/access.o \
                ${LIB_DIR}/ctype.o ${LIB_DIR}/errno.o ${LIB_DIR}/glob.o \
                ${LIB_DIR}/resource.o ${LIB_DIR}/signal.o ${LIB_DIR}/time.o ${LIB_DIR}/times.o ${LIB_DIR}/strsignal.o \
                ${LIB_DIR}/vis.o ${LIB_DIR}/wait.o ${LIB_DIR}/getwd.o ${LIB_DIR}/wctype.o ${LIB_DIR}/wchar.o ${LIB_DIR}/setmode.o \
                ${LIB_DIR}/strtoimax.o ${LIB_DIR}/strspn.o ${LIB_DIR}/strcoll.o \
                ${LIB_DIR}/procname.o ${LIB_DIR}/locale.o ${LIB_DIR}/sysconf.o \
                ${LIB_DIR}/fcntl.o $S/_stack_chk.o

.if defined(EXTRA_ULIB) && !empty(EXTRA_ULIB)
ULIB=           ${_BASE_ULIB} ${EXTRA_ULIB}
.else
ULIB=           ${_BASE_ULIB}
.endif

USER_LD=        ${ARCH_DIR}/user.ld

_FALLBACK_PROGS= \
                ${BIN_DIR}/_cat ${BIN_DIR}/_echo ${BIN_DIR}/_grep \
                ${BIN_DIR}/_init ${BIN_DIR}/_kill ${BIN_DIR}/_ln \
                ${BIN_DIR}/_ls ${BIN_DIR}/_mkdir ${BIN_DIR}/_rm \
                ${BIN_DIR}/_sh ${BIN_DIR}/_grind ${BIN_DIR}/_wc \
                ${BIN_DIR}/_sync ${BIN_DIR}/_uname

_LIB_SRCS=      ulib.c printf.c umalloc.c
_SKIP_PROGS=    usertests.c stressfs.c forktest.c logstress.c zombie.c forphan.c dorphan.c

_AUTO_PROGS!=   sh -c ' \
        b="$$1"; shift; out=""; \
        for f in "$$b"/*.c; do \
                [ -f "$$f" ] || continue; \
                base=`basename "$$f"`; skip=0; \
                for item in "$$@"; do \
                        [ "$$base" = "$$item" ] && skip=1 && break; \
                done; \
                [ "$$skip" -eq 0 ] && out="$$out $$b/_`basename "$$base" .c`"; \
        done; \
        echo "$$out"' _ "${BIN_DIR}" ${_LIB_SRCS} ${_SKIP_PROGS}

.if !empty(_AUTO_PROGS)
_DETECTED_PROGS= ${_AUTO_PROGS}
.else
_DETECTED_PROGS= ${_FALLBACK_PROGS}
.endif

.if defined(EXTRA_UPROGS) && !empty(EXTRA_UPROGS)
UPROGS=         ${_DETECTED_PROGS} ${EXTRA_UPROGS}
.else
UPROGS=         ${_DETECTED_PROGS}
.endif

_STAGED_BINS=
.for _p in ${UPROGS}
_STAGED_BINS+=  ${STAGING_BIN_DIR}/${_p:T:S/^_//}
.endfor

_STAGED_ETC!=   sh -c ' \
        [ -d "$$1" ] || exit 0; out=""; \
        for f in "$$1"/*; do \
                [ -f "$$f" ] && out="$$out $$2/`basename "$$f"`"; \
        done; \
        echo "$$out"' _ "${ETC_DIR}" "${STAGING_ETC_DIR}"

ulib:           ${ULIB}
stage_user:     ${_STAGED_BINS} ${_STAGED_ETC}

${LIB_DIR}/usys.S: ${LIB_DIR}/sys.pl ${LIB_DIR}/depvax_sys.pl ${LIB_DIR}/deprv64gc_sys.pl
	@if [ -f "${LIB_DIR}/sys.pl" ]; then \
	ARCH="${ARCH}" MACHINE="${MACHINE}" perl "${LIB_DIR}/sys.pl" > "${.TARGET}"; \
	elif [ ! -f "${.TARGET}" ]; then \
	echo "error: ${LIB_DIR}/sys.pl missing" 1>&2; exit 1; \
	fi

${LIB_DIR}/usys.o: ${LIB_DIR}/usys.S
	${CC} ${CFLAGS} -c -o ${.TARGET} ${.IMPSRC}

.if exists(${ARCH_DIR}/helpr.S)
${ARCH_DIR}/helpr.o: ${ARCH_DIR}/helpr.S
	${CC} ${CFLAGS} -c -o ${.TARGET} ${.IMPSRC}
.endif

${ARCH_DIR}/setjmp.o: ${ARCH_DIR}/setjmp.S
	${CC} ${CFLAGS} -c -o ${.TARGET} ${.IMPSRC}

.for _uobj in ${ULIB:N${LIB_DIR}/usys.o:N${ARCH_DIR}/helpr.o:N${ARCH_DIR}/setjmp.o}
${_uobj}:       ${_uobj:R}.c
	${CC} ${CFLAGS} -c -o ${.TARGET} ${.IMPSRC}
.endfor

${BIN_DIR}/forktest.o: ${BIN_DIR}/forktest.c
	${CC} ${CFLAGS} -c -o ${.TARGET} ${.IMPSRC}

.if ${UPROGS:M${BIN_DIR}/_forktest}
${BIN_DIR}/_forktest: ${BIN_DIR}/forktest.o ${ULIB}
	${LD} ${LDFLAGS} -N -e main -Ttext 0 -o ${.TARGET} ${BIN_DIR}/forktest.o ${LIB_DIR}/ulib.o ${LIB_DIR}/usys.o
	${OBJDUMP} -S ${.TARGET} > ${BIN_DIR}/forktest.asm
	${OBJDUMP} -t ${.TARGET} | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > ${BIN_DIR}/forktest.sym
.endif

.for _prog in ${UPROGS:N${BIN_DIR}/_forktest}
${_prog:S/^${BIN_DIR}\/_/${BIN_DIR}\//}.o: ${_prog:S/^${BIN_DIR}\/_/${BIN_DIR}\//}.c
	${CC} ${CFLAGS} -c -o ${.TARGET} ${.IMPSRC}

${_prog}:       ${_prog:S/^${BIN_DIR}\/_/${BIN_DIR}\//}.o ${ULIB} ${USER_LD}
	${LD} ${LDFLAGS} -T ${USER_LD} -o ${.TARGET} ${_prog:S/^${BIN_DIR}\/_/${BIN_DIR}\//}.o ${ULIB}
	${OBJDUMP} -S ${.TARGET} > ${.TARGET:R}.asm
	${OBJDUMP} -t ${.TARGET} | sed '1,/SYMBOL TABLE/d; s/ .* / /; /^$$/d' > ${.TARGET:R}.sym
.endfor

.for _prog in ${UPROGS}
${STAGING_BIN_DIR}/${_prog:T:S/^_//}: ${_prog}
	@mkdir -p ${STAGING_BIN_DIR}
	cp ${_prog} ${.TARGET}
.endfor

.if exists(${ETC_DIR})
${STAGING_ETC_DIR}/%: ${ETC_DIR}/%
	@mkdir -p ${STAGING_ETC_DIR}
	cp ${.IMPSRC} ${.TARGET}
.endif
