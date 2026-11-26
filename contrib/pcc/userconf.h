#ifndef _USERCONF_H_
#define _USERCONF_H_

#define __STR(x)                #x
#define __XSTR(x)               __STR(x)

/* Bug reporting. */
#define PACKAGE_BUGREPORT       "support@showalteriwg.net"

/* Define to the full name of this package. */
#define PACKAGE_NAME            "Showalter RiSC5pro"

/* Major version no */
#define PCC_MAJOR               1

/* Minor version no */
#define PCC_MINOR               2

/* Minor minor version no */
#define PCC_MINORMINOR          0

/* Define to the full name and version of this package. */
#define PACKAGE_VERSION                         \
        __XSTR(PCC_MAJOR) "."                   \
        __XSTR(PCC_MINOR) "."                   \
        __XSTR(PCC_MINORMINOR) ".SHOWLTR"

#define PACKAGE_STRING                          \
        "Showalter RiSC5pro `"                  \
        PACKAGE_VERSION "'"

#define VERSSTR                                 \
        "Showalter RiSC5pro `"                  \
        PACKAGE_VERSION "'\n"                   \
        "Copyright (C) 2026 Stephen Showalter " \
        "Ivan Walters-Garlitz et al.\n"         \
        "This is unencumbered software; see "   \
        "the source for copying conditions.  "  \
        "There is NO\nwarranty; not even for "  \
        "MERCHANTABILITY or FITNESS FOR A "     \
        "PARTICULAR PURPOSE.\n"

/* Define to the one symbol short name of this package. */
#define PACKAGE_TARNAME         "risc5pro"

/* Define to the home page for this package. */
#define PACKAGE_URL             "http://risc5pro.showalteriwg.net/"

/* Enable DWARF or STABS debugging output */
/* #define DWARF 1 */
#define STABS                   1

/* Enable thread-local storage (TLS) or libvmf */
/* #define TLS 1 */
/* #define LIBVMF 1 */

/* Alternate toolchain paths and directories */
/* #define PREPROCESSOR "/usr/libexec/cpp" */
/* #define COMPILER "/usr/libexec/ccom" */
/* #define CC2 "/usr/libexec/cc2" */
/* #define ASSEMBLER "/usr/bin/as" */
/* #define LINKER "/usr/bin/ld" */
/* #define STDINC "/usr/include" */
/* #define LIBDIR "/usr/lib" */
/* #define MULTIARCH_PATH "" */
/* #define SYSROOT "" */

/* Stack growth direction if overriding runtime detection (>0 up, <0 down, 0 unknown) */
/* #define STACK_DIRECTION 0 */

/* Build flags */
/* #define AC_APPLE_UNIVERSAL_BUILD 1 */
/* #define CROSS_COMPILING 1 */

#endif /* !_USERCONF_H_ */
