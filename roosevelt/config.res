/* configuration for roosevelt */

declare {
    STRICT_C89 = "-std=c89 -pedantic -Wall -Wno-old-style-definition";
    GEN_CFLAGS = "-std=c89 -w";
    !cc = `cc`;
    !bison = `bison -Wno-yacc`;
    !yacc = `bison -Wno-yacc -y`;
    !lex = `flex`;
};
