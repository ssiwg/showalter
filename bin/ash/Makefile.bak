PROG=           sh
BINDIR?=        /bin
DFLAGS=         -DSHELL -DREJECT_NULS 
CFLAGS+=        -I${.CURDIR} -I${.CURDIR}/bltin -I. ${DFLAGS} -MD

SHSRCS=         alias.c arith_token.c arithmetic.c cd.c error.c \
                eval.c exec.c expand.c histedit.c input.c jobs.c mail.c \
               main.c memalloc.c miscbltin.c mystring.c options.c parser.c \
                redir.c show.c trap.c output.c var.c syntax.c bltins.c

GENSRCS=        builtins.c init.c nodes.c
GENHDRS=        builtins.h nodes.h token.h nodenames.h optinit.h
SRCS=           ${SHSRCS} ${GENSRCS}

OBJS=           ${SRCS:.c=.o}
DEPS=           ${SRCS:.c=.d}
CLEANFILES+=    ${PROG} _${PROG} ${OBJS} ${DEPS} ${GENSRCS} ${GENHDRS} trace.*

.PATH:          ${.CURDIR} ${.CURDIR}/bltin

SCRIPT_ENV=     AWK=${AWK:Uawk} MKTEMP=${MKTEMP:Umktemp} SED=${SED:Used}
HOST_SH?=       sh

all:            _${PROG}

${OBJS}:        ${GENHDRS}

token.h:        mktokens
	${SCRIPT_ENV} ${HOST_SH} ${.CURDIR}/mktokens

.ORDER: builtins.h builtins.c
builtins.h builtins.c: mkbuiltins shell.h builtins.def
	${SCRIPT_ENV} ${HOST_SH} ${.CURDIR}/mkbuiltins ${.CURDIR}/shell.h ${.CURDIR}/builtins.def .
	[ -f builtins.h ]

init.c:         mkinit.sh ${SHSRCS}
	${SCRIPT_ENV} ${HOST_SH} ${.CURDIR}/mkinit.sh ${SHSRCS:S/^/${.CURDIR}\//}

.ORDER: nodes.h nodes.c
nodes.c nodes.h: mknodes.sh nodetypes nodes.c.pat
	${SCRIPT_ENV} ${HOST_SH} ${.CURDIR}/mknodes.sh ${.CURDIR}/nodetypes ${.CURDIR}/nodes.c.pat .
	[ -f nodes.h ]

nodenames.h:    mknodenames.sh nodes.h
	${SCRIPT_ENV} ${HOST_SH} ${.CURDIR}/mknodenames.sh nodes.h > ${.TARGET}

optinit.h:      mkoptions.sh option.list
	${SCRIPT_ENV} ${HOST_SH} ${.CURDIR}/mkoptions.sh ${.CURDIR}/option.list ${.TARGET} .

.c.o:
	${CC} ${CFLAGS} -MF ${.TARGET:.o=.d} -MT ${.TARGET} -c ${.IMPSRC} -o ${.TARGET}

_${PROG}:       ${OBJS} ${ULIB} ${USER_LD}
	${LD} ${LDFLAGS} -T ${USER_LD} -o ${.TARGET} ${OBJS} ${ULIB}
	cp -p ${.TARGET} ${PROG}

install:        _${PROG}
	mkdir -p ${DESTDIR}${BINDIR}
	cp -p ${PROG} ${DESTDIR}${BINDIR}/${PROG}

clean cleandir:
	rm -f ${CLEANFILES}

.for d in ${DEPS}
.-include "${d}"
.endfor
