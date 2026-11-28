#!/usr/bin/perl
#
# oplist.pl -- property list compiler and query tool for Perl 4
#
# usage: oplist.pl [--format=make|sh|json] [--prefix=STR] [--query=PATH]
#                  file1.oplist [file2.oplist ...]
#
# syntax:
#   dictionaries    { key = value; ... }

#   arrays          ( item1, item2, ... )
#   concatenation   adjacent tokens join directly (e.g. _gnu _prefix"gcc")
#   variables       scalars (e.g. _gnu, _prefix, optionsOplist.shell) via
#                   $var, $(var), or bare name
#   backticks       `cmd` runs cmd via configured shell (default /bin/sh, or
#                   optionsOplist.shell e.g. "/bin/csh") and substitutes output
#   booleans        True / False (also YES / NO)

#   comments        /* block */ and // line comments
#   includes        #include "other.oplist" (relative path, cycle-checked)
#
# options:
#   --format=FMT    output format: make, sh, or json (default: make)

#   --prefix=STR    prepend STR to emitted keys (default: OPLIST_)
#   --query=PATH    extract value at dot-separated path (e.g. GNUcompile.cc)
#

$format = 'make';
$prefix = 'OPLIST_';
$query  = '';
@files  = ();

while ($#ARGV >= 0) {
    $arg = shift(@ARGV);
    if ($arg =~ /^--format=(.+)$/) {

        $format = $1;
    } elsif ($arg =~ /^--prefix=(.*)$/) {
        $prefix = $1;
    } elsif ($arg =~ /^--query=(.+)$/) {
        $query = $1;
    } elsif ($arg eq '--') {
        push(@files, @ARGV);
        @ARGV = ();
        last;
    } elsif ($arg =~ /^-/) {

        die "oplist.pl: unknown option '$arg'\n";

    } else {
        push(@files, $arg);
    }
}

die "oplist.pl: no input files specified\n" if ($#files < 0);

%root_dict = ();
%seen_files = ();
%vars = ();

for ($f = 0; $f <= $#files; $f++) {
    $inc_dict = &load_file_recursive($files[$f], '.');
    if (defined($inc_dict) && ref($inc_dict) eq 'HASH') {
        &merge_dict(\%root_dict, $inc_dict);
    }
}

&collect_vars(\%root_dict, '', \%vars);
&expand_tree(\%root_dict, \%vars, 0);

if ($query ne '') {
    $val = &lookup_path(\%root_dict, $query);
    if (!defined($val)) {
        exit(1);
    }


    if (ref($val) eq '') {
        print "$val\n";
    } elsif (ref($val) eq 'ARRAY') {
        print join(' ', @$val) . "\n";
    } else {
        &print_json($val, 0);
        print "\n";
    }
    exit(0);
}

if ($format eq 'json') {
    &print_json(\%root_dict, 0);
    print "\n";
} elsif ($format eq 'sh') {
    &emit_flat(\%root_dict, $prefix, 'sh');
} elsif ($format eq 'make') {
    &emit_flat(\%root_dict, $prefix, 'make');
} else {
    die "oplist.pl: unsupported format '$format'\n";
}

exit(0);

# Recursive file loader with #include "..." and /* ... */ comment stripping
sub load_file_recursive {
    local($path, $base_dir) = @_;
    local($resolved) = &resolve_include_path($path, $base_dir);
    local($canon) = &canonical_path($resolved);
    local($dir) = &dirname_of($resolved);
    local($line, $body, $inc_path, $sub_dict);

    local(%merged) = ();


    if (defined($seen_files{$canon}) && $seen_files{$canon}) {
        return \%merged;
    }
    $seen_files{$canon} = 1;

    open(IN, "<$resolved") || die "oplist.pl: cannot open '$resolved': $!\n";
    $body = '';
    while (<IN>) {
        $line = $_;
        if ($line =~ /^[ \t]*#include[ \t]+"([^"]+)"[ \t]*(\r?\n)?$/) {
            $inc_path = $1;
            $sub_dict = &load_file_recursive($inc_path, $dir);
            if (defined($sub_dict) && ref($sub_dict) eq 'HASH') {
                &merge_dict(\%merged, $sub_dict);
            }
            $body .= "\n";
        } else {
            $body .= $line;
        }
    }
    close(IN);

    local($cleaned) = &strip_comments($body);
    local(@tokens) = &tokenize($cleaned);
    local($tok_idx) = 0;
    local($parsed) = &parse_top_level_tokens(\@tokens, \$tok_idx);
    if (defined($parsed) && ref($parsed) eq 'HASH') {
        &merge_dict(\%merged, $parsed);
    }


    return \%merged;

}


sub resolve_include_path {

    local($inc, $base_dir) = @_;
    if ($inc =~ /^\//) {
        return $inc;
    }
    if (defined($base_dir) && $base_dir ne '' && $base_dir ne '.') {
        local($cand) = "$base_dir/$inc";
        return $cand if (-e $cand);
    }

    return $inc;
}

sub dirname_of {
    local($p) = @_;
    return '.' if ($p !~ /\//);
    $p =~ s|/[^/]*$||;
    return ($p eq '') ? '/' : $p;
}

sub canonical_path {
    local($p) = @_;
    $p =~ s|//+|/|g;
    $p =~ s|^\./||;
    return $p;
}

# Comment stripping (handles /* ... */ and // ... outside quotes & backticks)
sub strip_comments {
    local($s) = @_;

    local($out) = '';
    local($len) = length($s);
    local($i) = 0;
    local($in_str) = 0;
    local($in_tick) = 0;
    local($esc) = 0;


    while ($i < $len) {
        $ch = substr($s, $i, 1);
        $nxt = ($i + 1 < $len) ? substr($s, $i + 1, 1) : '';


        if ($in_str) {
            $out .= $ch;
            if ($esc) {
                $esc = 0;
            } elsif ($ch eq '\\') {
                $esc = 1;
            } elsif ($ch eq '"') {
                $in_str = 0;
            }
            $i++;
        } elsif ($in_tick) {
            $out .= $ch;
            if ($esc) {
                $esc = 0;
            } elsif ($ch eq '\\') {
                $esc = 1;
            } elsif ($ch eq '`') {
                $in_tick = 0;
            }
            $i++;
        } else {
            if ($ch eq '"') {

                $in_str = 1;
                $out .= $ch;
                $i++;
            } elsif ($ch eq '`') {
                $in_tick = 1;
                $out .= $ch;
                $i++;
            } elsif ($ch eq '/' && $nxt eq '*') {
                $i += 2;
                while ($i < $len) {
                    if (substr($s, $i, 1) eq '*' &&
                        ($i + 1 < $len) && substr($s, $i + 1, 1) eq '/') {
                        $i += 2;
                        last;
                    }
                    $out .= "\n" if (substr($s, $i, 1) eq "\n");
                    $i++;

                }
                $out .= ' ';
            } elsif ($ch eq '/' && $nxt eq '/') {
                $i += 2;
                while ($i < $len && substr($s, $i, 1) ne "\n") {
                    $i++;
                }
            } else {
                $out .= $ch;
                $i++;

            }
        }
    }

    return $out;
}

# Lexer (strings "...", backticks `...`, punctuation, bare words)

sub tokenize {
    local($s) = @_;
    local(@toks) = ();
    local($len) = length($s);
    local($i) = 0;

    while ($i < $len) {
        $ch = substr($s, $i, 1);

        if ($ch =~ /[ \t\r\n]/) {

            $i++;
            next;
        }


        if ($ch eq '{' || $ch eq '}' || $ch eq '(' || $ch eq ')' ||
            $ch eq '=' || $ch eq ';' || $ch eq ',') {
            push(@toks, $ch);
            $i++;
            next;
        }

        if ($ch eq '"') {
            $val = '';
            $i++;
            while ($i < $len) {
                $c = substr($s, $i, 1);
                if ($c eq '\\' && ($i + 1 < $len)) {
                    $n = substr($s, $i + 1, 1);
                    if ($n eq 'n') { $val .= "\n"; }
                    elsif ($n eq 'r') { $val .= "\r"; }
                    elsif ($n eq 't') { $val .= "\t"; }
                    elsif ($n eq '\\') { $val .= "\\"; }
                    elsif ($n eq '"') { $val .= '"'; }
                    else { $val .= $n; }
                    $i += 2;
                } elsif ($c eq '"') {
                    $i++;
                    last;
                } else {
                    $val .= $c;
                    $i++;
                }
            }
            push(@toks, "Q\001" . $val);
            next;
        }

        if ($ch eq '`') {
            $cmd = '';
            $i++;
            while ($i < $len) {
                $c = substr($s, $i, 1);
                if ($c eq '\\' && ($i + 1 < $len)) {
                    $n = substr($s, $i + 1, 1);
                    if ($n eq '`') {

                        $cmd .= '`';

                        $i += 2;
                        next;
                    }
                }
                if ($c eq '`') {
                    $i++;
                    last;
                }
                $cmd .= $c;
                $i++;
            }
            push(@toks, "T\001" . $cmd);

            next;
        }

        $start = $i;
        while ($i < $len) {
            $c = substr($s, $i, 1);
            last if ($c =~ /[ \t\r\n\{\}\(\)=;,]/);
            $i++;
        }
        $word = substr($s, $start, $i - $start);

        push(@toks, "B\001" . $word) if ($word ne '');
    }

    return @toks;
}

# Recursive-descent parser (token-array state passed explicitly)
sub peek_t {
    local($tref, $iref) = @_;
    return undef if ($$iref > $#$tref);
    return $tref->[$$iref];
}

sub next_t {
    local($tref, $iref) = @_;
    return undef if ($$iref > $#$tref);
    return $tref->[$$iref++];
}

sub parse_top_level_tokens {

    local($tref, $iref) = @_;
    local(%top) = ();
    local($t);

    while (defined($t = &peek_t($tref, $iref))) {
        if ($t eq '{') {
            local($d) = &parse_dict_tokens($tref, $iref);

            &merge_dict(\%top, $d) if (defined($d) && ref($d) eq 'HASH');

            next;
        }
        last if ($t eq '}');
        $k = &parse_key_token($tref, $iref);
        last if (!defined($k));
        $eq = &peek_t($tref, $iref);
        if (defined($eq) && $eq eq '=') {
            &next_t($tref, $iref);
            $v = &parse_value_tokens($tref, $iref);
            $semi = &peek_t($tref, $iref);
            &next_t($tref, $iref) if (defined($semi) && $semi eq ';');
            $top{$k} = $v;
        } else {
            $semi = &peek_t($tref, $iref);
            &next_t($tref, $iref) if (defined($semi) && $semi eq ';');
        }
    }

    return \%top;
}

sub parse_dict_tokens {
    local($tref, $iref) = @_;
    local(%d) = ();

    local($t) = &next_t($tref, $iref);
    return \%d if (!defined($t) || $t ne '{');

    while (defined($t = &peek_t($tref, $iref))) {
        if ($t eq '}') {
            &next_t($tref, $iref);
            last;

        }
        if ($t eq ';') {
            &next_t($tref, $iref);
            next;
        }

        $key = &parse_key_token($tref, $iref);
        last if (!defined($key));

        $eq = &peek_t($tref, $iref);
        if (defined($eq) && $eq eq '=') {
            &next_t($tref, $iref);
            $val = &parse_value_tokens($tref, $iref);
            $semi = &peek_t($tref, $iref);

            &next_t($tref, $iref) if (defined($semi) && $semi eq ';');
            $d{$key} = $val;
        } else {

            $semi = &peek_t($tref, $iref);
            &next_t($tref, $iref) if (defined($semi) && $semi eq ';');
        }

    }
    return \%d;
}

sub parse_array_tokens {
    local($tref, $iref) = @_;

    local(@arr) = ();
    local($t) = &next_t($tref, $iref);
    return \@arr if (!defined($t) || $t ne '(');


    while (defined($t = &peek_t($tref, $iref))) {

        if ($t eq ')') {

            &next_t($tref, $iref);
            last;
        }
        if ($t eq ',') {
            &next_t($tref, $iref);
            next;
        }
        $item = &parse_value_tokens($tref, $iref);
        push(@arr, $item) if (defined($item));
    }
    return \@arr;
}

sub parse_value_tokens {
    local($tref, $iref) = @_;

    local($t) = &peek_t($tref, $iref);
    return '' if (!defined($t));

    if ($t eq '{') {
        return &parse_dict_tokens($tref, $iref);
    }


    if ($t eq '(') {
        return &parse_array_tokens($tref, $iref);
    }


    local($acc) = '';
    local($has_part) = 0;
    while (defined($t = &peek_t($tref, $iref))) {
        last if ($t eq ';' || $t eq ',' || $t eq ')' || $t eq '}' || $t eq '{' || $t eq '(' || $t eq '=');
        $part = &parse_scalar_atom($tref, $iref);

        if (defined($part)) {
            $acc .= $part;
            $has_part = 1;
        }
    }
    return $has_part ? $acc : '';
}


sub parse_key_token {
    local($tref, $iref) = @_;
    local($t) = &next_t($tref, $iref);
    return undef if (!defined($t));
    if ($t =~ /^Q\001(.*)$/) { return $1; }
    if ($t =~ /^B\001(.*)$/) { return $1; }

    return $t;
}

sub parse_scalar_atom {
    local($tref, $iref) = @_;
    local($t) = &next_t($tref, $iref);
    return undef if (!defined($t));

    if ($t =~ /^Q\001(.*)$/) {
        return $1;

    }
    if ($t =~ /^T\001(.*)$/) {
        return "\003" . $1 . "\003";
    }
    if ($t =~ /^B\001(.*)$/) {
        local($w) = $1;
        return '1' if ($w eq 'True' || $w eq 'YES');
        return '0' if ($w eq 'False' || $w eq 'NO');
        if ($w =~ /^[A-Za-z_][A-Za-z0-9_]*(\.[A-Za-z_][A-Za-z0-9_]*)*$/) {
            return "\002$w\002";

        }
        return $w;
    }
    return $t;
}

# Variable collection, backtick shell execution & expansion
sub collect_vars {
    local($node, $path_prefix, $vref) = @_;
    return if (!defined($node));


    if (ref($node) eq 'HASH') {
        local($k, $v, $full_k);
        foreach $k (keys %$node) {
            $v = $node->{$k};
            $full_k = ($path_prefix ne '') ? ($path_prefix . '.' . $k) : $k;
            if (ref($v) eq '') {
                $vref->{$full_k} = $v;
                if ($path_prefix eq '') {
                    $vref->{$k} = $v;
                } elsif (!exists($vref->{$k})) {
                    $vref->{$k} = $v;
                }
            } elsif (ref($v) eq 'HASH') {
                &collect_vars($v, $full_k, $vref);

            }
        }
    }
}

sub configured_shell {
    local($vref) = @_;

    local($sh) = '';

    if (defined($vref)) {
        if (exists($vref->{'optionsOplist.shell'}) && $vref->{'optionsOplist.shell'} ne '') {

            $sh = $vref->{'optionsOplist.shell'};
        } elsif (exists($vref->{'options_oplist.shell'}) && $vref->{'options_oplist.shell'} ne '') {
            $sh = $vref->{'options_oplist.shell'};
        } elsif (exists($vref->{'shell'}) && $vref->{'shell'} ne '') {
            $sh = $vref->{'shell'};
        }
    }


    if ($sh eq '') {
        $sh = '/bin/sh';
    }
    return $sh;
}

sub run_backtick_cmd {
    local($raw_cmd, $vref, $depth) = @_;
    local($cmd) = &expand_scalar($raw_cmd, $vref, $depth + 1);
    local($shell) = &configured_shell($vref);
    local($out) = '';


    $pid = open(CMD, "-|");
    if (!defined($pid)) {
        die "oplist.pl: fork failed for backtick command: $!\n";
    }
    if ($pid == 0) {
        exec($shell, '-c', $cmd);
        exit(127);
    }
    while (<CMD>) {
        $out .= $_;
    }
    close(CMD);

    $out =~ s/[\r\n]+$//;
    return $out;
}

sub expand_tree {
    local($node, $vref, $depth) = @_;
    return if ($depth > 16 || !defined($node));

    if (ref($node) eq 'HASH') {
        local($k);
        foreach $k (keys %$node) {

            if (ref($node->{$k}) eq '') {
                $node->{$k} = &expand_scalar($node->{$k}, $vref, $depth + 1);
            } else {

                &expand_tree($node->{$k}, $vref, $depth + 1);
            }
        }
    } elsif (ref($node) eq 'ARRAY') {
        local($idx);

        for ($idx = 0; $idx <= $#$node; $idx++) {

            if (ref($node->[$idx]) eq '') {
                $node->[$idx] = &expand_scalar($node->[$idx], $vref, $depth + 1);
            } else {

                &expand_tree($node->[$idx], $vref, $depth + 1);
            }
        }
    }
}


sub lookup_var {

    local($name, $vref) = @_;
    if (defined($vref) && exists($vref->{$name})) {
        return $vref->{$name};
    }
    if (exists($ENV{$name})) {
        return $ENV{$name};
    }
    return undef;
}

sub expand_scalar {
    local($s, $vref, $depth) = @_;
    return '' if (!defined($s));
    return $s if ($depth > 16);


    local($out) = $s;
    local($guard) = 0;


    while ($guard < 16) {
        $guard++;
        $changed = 0;

        if ($out =~ /\002([A-Za-z_][A-Za-z0-9_.]*)\002/) {
            $vname = $1;
            $rval = &lookup_var($vname, $vref);

            if (defined($rval)) {
                $exp_rval = ($depth < 16) ? &expand_scalar($rval, $vref, $depth + 1) : $rval;
                $out =~ s/\002\Q$vname\E\002/$exp_rval/g;
            } else {
                $out =~ s/\002\Q$vname\E\002//g;
            }

            $changed = 1;
        }

        if ($out =~ /\$\(([A-Za-z_][A-Za-z0-9_.]*)\)/) {
            $vname = $1;
            $rval = &lookup_var($vname, $vref);
            $rep = defined($rval) ? $rval : '';

            $out =~ s/\$\(\Q$vname\E\)/$rep/g;
            $changed = 1;
        }

        if ($out =~ /\$([A-Za-z_][A-Za-z0-9_]*)(?![A-Za-z0-9_])/) {
            $vname = $1;

            $rval = &lookup_var($vname, $vref);
            $rep = defined($rval) ? $rval : '';
            $out =~ s/\$\Q$vname\E(?![A-Za-z0-9_])/$rep/g;
            $changed = 1;
        }

        if ($out =~ /\003([^\003]*)\003/) {
            $raw_bcmd = $1;
            $bval = &run_backtick_cmd($raw_bcmd, $vref, $depth);
            $out =~ s/\003\Q$raw_bcmd\E\003/$bval/g;
            $changed = 1;
        }

        last if (!$changed);
    }

    return $out;
}

# Helpers: merge, lookup, flatten, JSON output
sub merge_dict {
    local($dst, $src) = @_;
    local($k, $v);
    foreach $k (keys %$src) {
        $v = $src->{$k};
        if (ref($v) eq 'HASH' && defined($dst->{$k}) && ref($dst->{$k}) eq 'HASH') {
            &merge_dict($dst->{$k}, $v);
        } else {
            $dst->{$k} = $v;
        }
    }
}

sub lookup_path {

    local($node, $path) = @_;
    local(@parts) = split(/\./, $path);
    local($cur) = $node;
    local($p);

    foreach $p (@parts) {
        return undef if (!defined($cur) || ref($cur) ne 'HASH');
        return undef if (!exists($cur->{$p}));
        $cur = $cur->{$p};
    }
    return $cur;
}

sub sanitize_key {
    local($s) = @_;
    $s =~ s/[^A-Za-z0-9_]/_/g;
    return $s;
}

sub escape_dq {
    local($s) = @_;
    $s =~ s/\\/\\\\/g;

    $s =~ s/"/\\"/g;
    $s =~ s/\$/\$\$/g;
    return $s;
}


sub escape_sh {
    local($s) = @_;
    $s =~ s/'/'\\''/g;
    return $s;
}

sub emit_flat {
    local($node, $cur_prefix, $mode) = @_;

    local($k, $v, $sk, $next_p);

    foreach $k (sort keys %$node) {
        $v = $node->{$k};
        $sk = &sanitize_key(uc($k));
        $next_p = ($cur_prefix ne '') ? ($cur_prefix . $sk) : $sk;


        if (ref($v) eq 'HASH') {
            &emit_flat($v, $next_p . '_', $mode);
        } elsif (ref($v) eq 'ARRAY') {
            $joined = join(' ', @$v);
            if ($mode eq 'make') {
                $esc = &escape_dq($joined);
                print "$next_p := $esc\n";
            } else {
                $esc = &escape_sh($joined);
                print "$next_p='$esc'\n";
            }
        } else {

            $sv = defined($v) ? $v : '';
            if ($mode eq 'make') {
                $esc = &escape_dq($sv);
                print "$next_p := $esc\n";
            } else {
                $esc = &escape_sh($sv);
                print "$next_p='$esc'\n";

            }
        }
    }
}

sub print_json {
    local($v, $indent) = @_;
    local($pad) = '  ' x $indent;
    local($cpad) = '  ' x ($indent + 1);

    if (!defined($v)) {
        print 'null';
    } elsif (ref($v) eq 'HASH') {
        local(@ks) = sort keys %$v;
        print "{\n";
        for ($idx = 0; $idx <= $#ks; $idx++) {
            $key = $ks[$idx];
            $ek = &json_str($key);
            print "${cpad}${ek}: ";
            &print_json($v->{$key}, $indent + 1);
            print "," if ($idx < $#ks);
            print "\n";
        }
        print "${pad}}";
    } elsif (ref($v) eq 'ARRAY') {

        print "[\n";
        for ($idx = 0; $idx <= $#$v; $idx++) {
            print "${cpad}";
            &print_json($v->[$idx], $indent + 1);
            print "," if ($idx < $#$v);
            print "\n";
        }
        print "${pad}]";
    } else {
        print &json_str($v);

    }
}

sub json_str {
    local($s) = @_;
    $s = '' if (!defined($s));
    $s =~ s/\\/\\\\/g;
    $s =~ s/"/\\"/g;
    $s =~ s/\n/\\n/g;
    $s =~ s/\r/\\r/g;
    $s =~ s/\t/\\t/g;
    return "\"$s\"";
}
