#	$Id: Makefile,v 1.4 2026/11/24 15:29:00 giw Exp $

CC?=		cc
CFLAGS?=	-O2 -Wall -Wextra -ansi -pedantic -Wmissing-prototypes -Wstrict-prototypes
CPPFLAGS+=	
LDADD?=

.if defined(USE_LIBBSD) && !empty(USE_LIBBSD) && ${USE_LIBBSD} != "no" && ${USE_LIBBSD} != "false"
CPPFLAGS+=	-DUSE_LIBBSD
LDADD+=		-lbsd -lbsd-ctor
.endif

PROG=		resolvd
SRCS=		main.c conf.c wire.c
OBJS=		${SRCS:.c=.o}

all: ${PROG}

${PROG}: ${OBJS}
	${CC} ${CFLAGS} -o ${PROG} ${OBJS} ${LDADD}

main.o: main.c resolvd.h
	${CC} ${CFLAGS} ${CPPFLAGS} -c main.c -o main.o

conf.o: conf.c resolvd.h
	${CC} ${CFLAGS} ${CPPFLAGS} -c conf.c -o conf.o

wire.o: wire.c resolvd.h
	${CC} ${CFLAGS} ${CPPFLAGS} -c wire.c -o wire.o

clean:
	rm -f ${PROG} ${OBJS}

.PHONY: all clean
