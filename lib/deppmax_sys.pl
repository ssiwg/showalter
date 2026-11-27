#!/usr/bin/perl -w


# Generate big-endian MIPS64 (-mabi=64 -EB) syscall stubs for arch/pmax.


use strict;
use warnings;

die "usage: $0 name:sysname ...\n" unless @ARGV;

print "/* Generated syscall stubs for pmax (mips64, -mabi=64, -EB) */\n";
print "\t.text\n";

print "\t.set noreorder\n";

print "\t.set noat\n\n";

my $sysno = 1;
for my $spec (@ARGV) {
    my ($func, $call) = split(/:/, $spec, 2);
    die "invalid syscall spec '$spec'\n" unless defined $func && defined $call && $call ne "";

    print "\t.globl $func\n";
    print "\t.ent $func\n";

    print "${func}:\n";

    print "\tli\t\$v0, $sysno\t\t/* SYS_$call */\n";
    print "\tsyscall\n";
    print "\tjr\t\$ra\n";
    print "\tnop\n";
    print "\t.end $func\n\n";

    $sysno++;

}
