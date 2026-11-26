#!/usr/bin/perl


$perl_bin      = $ENV{'PERL'} || '/usr/bin/perl';
$m4_bin        = $ENV{'M4'} || 'm4';
$make_bin      = $ENV{'MAKE'} || 'bmake';
$fixtab_script = $ENV{'FIXTAB'} || './fixtab';
$config_pl     = './config.pl';
$cfg_file      = $ENV{'SHW_CONFIG'} || 'sys/conf/GENERIC';
$makefile_m4   = $ENV{'MAKEFILE_M4'} || 'Makefile.m4';
$out_dir       = $ENV{'OBJDIR'} || '.';
$arch          = $ENV{'ARCH'} || '';
$kernconf      = $ENV{'KERNCONF'} || '';
$sysname       = $ENV{'SHW_SYSNAME'} || '';
$quiet         = 0;
@make_args     = ();

while ($#ARGV >= 0) {
    $arg = shift(@ARGV);
    if ($arg eq '--') {
        push(@make_args, @ARGV);
        @ARGV = ();
    } elsif ($arg eq '-c') {
        $cfg_file = shift(@ARGV);
        die "make.pl: -c requires an argument\n" if (!defined($cfg_file));
    } elsif ($arg eq '-f') {
        $makefile_m4 = shift(@ARGV);
        die "make.pl: -f requires an argument\n" if (!defined($makefile_m4));
    } elsif ($arg eq '-o') {

        $out_dir = shift(@ARGV);
        die "make.pl: -o requires an argument\n" if (!defined($out_dir));
    } elsif ($arg eq '-m') {
        $arch = shift(@ARGV);
        die "make.pl: -m requires an argument\n" if (!defined($arch));

    } elsif ($arg eq '-k') {
        $kernconf = shift(@ARGV);
        die "make.pl: -k requires an argument\n" if (!defined($kernconf));
    } elsif ($arg eq '-s') {
        $sysname = shift(@ARGV);
        die "make.pl: -s requires an argument\n" if (!defined($sysname));
    } elsif ($arg eq '-q') {
        $quiet = 1;
    } else {
        push(@make_args, $arg);
    }
}

&mkpath($out_dir) || die "make.pl: cannot create $out_dir: $!\n" if (! -d $out_dir);

@cfg_cmd = ($perl_bin, $config_pl, '-o', $out_dir);
push(@cfg_cmd, '-c', $cfg_file) if ($cfg_file ne '');
push(@cfg_cmd, '-m', $arch)     if ($arch ne '');
push(@cfg_cmd, '-k', $kernconf) if ($kernconf ne '');
push(@cfg_cmd, '-s', $sysname)  if ($sysname ne '');
push(@cfg_cmd, '-q')            if ($quiet);

$rc = system(@cfg_cmd);
die "make.pl: config.pl failed (exit " . ($rc >> 8) . ")\n" if ($rc != 0);

$conf_m4 = "$out_dir/conf.m4";

$gen_mk  = "$out_dir/Makefile";

die "make.pl: missing $conf_m4\n" if (! -f $conf_m4);
die "make.pl: missing $makefile_m4\n" if (! -f $makefile_m4);


$q_conf = &shquote($conf_m4);
$q_tmpl = &shquote($makefile_m4);
$q_out  = &shquote($gen_mk);
$q_m4   = &shquote($m4_bin);

$m4_cmd = "$q_m4 $q_conf $q_tmpl > $q_out";
print STDOUT "make.pl: generating $gen_mk from $makefile_m4\n" if (!$quiet);
$rc = system($m4_cmd);
if ($rc != 0) {
    unlink($gen_mk);
    die "make.pl: m4 failed (exit " . ($rc >> 8) . ")\n";
}

@fix_cmd = ($fixtab_script, $gen_mk);
print STDOUT "make.pl: running $fixtab_script $gen_mk\n" if (!$quiet);
$rc = system(@fix_cmd);

if ($rc == -1) {
    die "make.pl: failed to execute $fixtab_script: $!\n";
} elsif ($rc != 0) {
    die "make.pl: $fixtab_script failed (exit " . ($rc >> 8) . ")\n";
}

@run_cmd = ($make_bin, '-f', $gen_mk, @make_args, "all");
print STDOUT "make.pl: running $make_bin -f $gen_mk " . join(' ', @make_args) . "\n" if (!$quiet);
$rc = system(@run_cmd);
exit($rc >> 8) if ($rc != 0);
exit 0;

sub shquote {

    local($s) = @_;
    $s =~ s/'/'\\''/g;
    return "'" . $s . "'";
}


sub mkpath {

    local($dir) = @_;
    local(@parts, $cur, $part);
    return 1 if (-d $dir);
    @parts = split('/', $dir);
    $cur = '';
    if ($dir =~ /^\//) {
        $cur = '/';
    }
    foreach $part (@parts) {
        next if ($part eq '' || $part eq '.');
        $cur = ($cur eq '' || $cur eq '/') ? ($cur . $part) : ($cur . '/' . $part);
        if (! -d $cur) {
            mkdir($cur, 0755) || return 0;

        }
    }
    return 1;
}
