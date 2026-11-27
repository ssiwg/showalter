/* build.res importing config.res under namespace cfg */
import cfg "config.res";

fun comp_strict {
    invoke !cfg.cc $(cfg.STRICT_C89) -c $(inputs) -o $(inputs:-.c).o;
};


fun comp_gen {
    invoke !cfg.cc $(cfg.GEN_CFLAGS) -c $(inputs) -o $(inputs:-.c).o;

};

rule gen_oplist : oplist.y oplist.l {
    print "generating oplist parser and scanner";
    invoke !cfg.bison -d -o oplist.tab.c oplist.y;
    invoke !cfg.lex -o oplist.lex.c -Prv_ oplist.l;
};

rule gen_res : res.y res.l {
    printf "generating %s parser and scanner\n", "res";
    invoke !cfg.yacc -d -p rv_res_ -o res.tab.c res.y;
    invoke !cfg.lex -o res.lex.c -Prv_res_ res.l;
};


for mod in ( "oplist.c", "depends.c", "ros.c", "res.c", "main.c" ) {
    inputs = $(mod);
    comp_strict;
};


for gen in ( "oplist.tab.c", "oplist.lex.c", "res.tab.c", "res.lex.c" ) {
    inputs = $(gen);
    comp_gen;
};

rule roosevelt : oplist.o depends.o ros.o res.o main.o oplist.tab.o oplist.lex.o res.tab.o res.lex.o {
    invoke !cfg.cc -o roosevelt oplist.o depends.o ros.o res.o main.o oplist.tab.o oplist.lex.o res.tab.o res.lex.o;
    print U8"roosevelt built";
};

print "build complete";
done;
