LIB=		I77

WARNS=0
NOGCCERROR=yes
WERROR=
NOERROR=
CFLAGS+=        -Wno-error

SRCS=		backspace.c dfe.c due.c iio.c inquire.c lib.c rewind.c \
		rsfe.c rdfmt.c sue.c uio.c wsfe.c sfe.c fmt.c lio.c \
		lread.c open.c close.c util.c endfile.c wrtfmt.c err.c \
		fmtlib.c

CFLAGS+=	-O -Wall -Wstrict-prototypes -Wmissing-prototypes

NOPROFILE=	yes
NOPIC=		yes

.include <bsd.lib.mk>
