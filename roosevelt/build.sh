#!/bin/sh
set -e

CD_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
cd "$CD_DIR"

LEX="${LEX:-flex}"
YACC="${YACC:-bison -Wno-yacc}"
CC="${CC:-cc}"

STRICT_C89="-std=c89 -pedantic -Wall -Wno-old-style-definition"

rm -f oplist.tab.tab.c oplist.tab.tab.h res.tab.tab.c res.tab.tab.h


run_yacc() {
    base="$1"
    prefix="$2"
    src="$3"

    if [ -n "$prefix" ]; then
        $YACC -d -p "$prefix" -o "${base}.c" "$src"
    else
        $YACC -d -o "${base}.c" "$src"
    fi
    if [ -f "${base}.h" ]; then
        :
    elif [ -f "${base}.tab.h" ]; then
        mv -f "${base}.tab.h" "${base}.h"
    fi
}


echo "==> Generating oplist parser & scanner"

run_yacc "oplist.tab" "" "oplist.y"
$LEX -o oplist.lex.c -Prv_ oplist.l

echo "==> Generating res parser & scanner"
run_yacc "res.tab" "rv_res_" "res.y"
$LEX -o res.lex.c -Prv_res_ res.l

echo "==> Compiling C89 modules"
for mod in oplist depends ros res main; do
    $CC $STRICT_C89 -c -o "${mod}.o" "${mod}.c"
done


echo "==> Compiling generated lexer/parser units"
for gen in oplist.tab oplist.lex res.tab res.lex; do
    $CC -std=c89 -w -c -o "${gen}.o" "${gen}.c"
done


echo "==> Linking roosevelt"
OBJS="oplist.o depends.o ros.o res.o main.o oplist.tab.o oplist.lex.o res.tab.o res.lex.o"
for obj in $OBJS; do
    if [ ! -f "$obj" ]; then

        echo "error: missing object $obj" >&2
        exit 1
    fi

done
$CC -o roosevelt $OBJS


echo "==> Built $CD_DIR/roosevelt"
