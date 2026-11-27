#!/usr/bin/perl -w

# Dispatch syscall stub generation to the architecture-specific generator.

use strict;
use warnings;
use File::Basename qw(dirname);

my $dir = dirname(__FILE__);
my $arch = $ENV{ARCH} || $ENV{MACHINE} || "";

my @entries = (
    ["fork",        "fork"],
    ["exit",        "exit"],
    ["wait",        "wait"],
    ["pipe",        "pipe"],
    ["read",        "read"],
    ["write",       "write"],
    ["close",       "close"],
    ["kill",        "kill"],
    ["exec",        "exec"],
    ["open",        "open"],
    ["mknod",       "mknod"],
    ["unlink",      "unlink"],
    ["fstat",       "fstat"],
    ["link",        "link"],
    ["mkdir",       "mkdir"],
    ["chdir",       "chdir"],
    ["dup",         "dup"],
    ["getpid",      "getpid"],
    ["sys_sbrk",    "sbrk"],
    ["pause",       "pause"],
    ["uptime",      "uptime"],
    ["sync",        "sync"],
    ["uname",       "uname"],
    ["getuid",      "getuid"],
    ["getgid",      "getgid"],
    ["setuid",      "setuid"],
    ["setgid",      "setgid"],
    ["rmdir",       "rmdir"],
    ["ioctl",       "ioctl"],
    ["lseek",       "lseek"],
    ["geteuid",     "geteuid"],
    ["getegid",     "getegid"],
    ["execve",      "execve"],
    ["umask",       "umask"],
    ["dup2",        "dup2"],
    ["getpgrp",     "getpgrp"],
    ["setpgid",     "setpgid"],
    ["setpriority", "setpriority"],
    ["lstat",       "lstat"],
    ["readlink",    "readlink"],
    ["tcgetattr",   "tcgetattr"],
    ["tcgetpgrp",   "tcgetpgrp"],
    ["tcsetpgrp",   "tcsetpgrp"],
    ["wait4",       "wait4"],
    ["sysctl",      "sysctl"],
    ["ps",          "ps"],
    ["_sigaction",  "sigaction"],
    ["_sigprocmask","sigprocmask"],
    ["_sigreturn",  "sigreturn"],
    ["_sigsuspend", "sigsuspend"],
);

my @args = map { "$_->[0]:$_->[1]" } @entries;

if ($arch =~ /^vax/) {
    exec $^X, "$dir/depvax_sys.pl", @args or die "exec depvax_sys.pl: $!\n";
} elsif ($arch =~ /^(riscv|rv64)/) {
    exec $^X, "$dir/deprv64gc_sys.pl", @args or die "exec deprv64gc_sys.pl: $!\n";
} elsif ($arch =~ /^(pmax|mips)/) {
    exec $^X, "$dir/deppmax_sys.pl", @args or die "exec deppmax_sys.pl: $!\n";

} else {
    die "Unsupported architecture '$arch' (set ARCH or MACHINE to vax-*, riscv64, or pmax)\n";

}
