#!/usr/bin/perl
die "usage: fixtab.pl <file>\n" if $#ARGV != 0;
$file = $ARGV[0];

open(IN, "<$file") || die "fixtab.pl: cannot open $file: $!\n";
@lines = <IN>;
close(IN);

$in_recipe = 0;
$cont = 0;
@out = ();

for $raw (@lines) {
    ($line = $raw) =~ s/\r?\n$//;

    if ($line =~ /^[ \t]*$/) {
        push(@out, "\n");
        next;
    }

    ($trim = $line) =~ s/^[ \t]+//;
    $ends_cont = ($trim =~ /\\$/) ? 1 : 0;

    if ($trim =~ /^\.(for|endfor|if|else|elif|endif|include|undef|export|info|warning|error)\b/ || $trim =~ /^\.-include\b/) {

        $in_recipe = 0;
        $cont = 0;
        push(@out, "$trim\n");
        next;
    }

    if (!$cont && $trim =~ /^[A-Za-z0-9_]+[ \t]*(\?=|\+=|:=|!=|=)/) {
        $in_recipe = 0;
        $cont = $ends_cont;
        push(@out, "$trim\n");
        next;
    }

    if (!$cont && $trim !~ /^#/ && $trim =~ /^[^:=]+:([^=]|$)/) {
        $in_recipe = 1;

        $cont = $ends_cont;
        push(@out, "$trim\n");

        next;

    }

    if ($in_recipe || $cont) {
        push(@out, "\t$trim\n");
        $cont = $ends_cont;
        next;
    }


    push(@out, "$trim\n");
}

open(OUT, ">$file") || die "fixtab.pl: cannot write $file: $!\n";
print OUT @out;
close(OUT);
