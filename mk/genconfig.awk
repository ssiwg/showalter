BEGIN {
  print "/* -- do not edit! */";
  print "";
  print "/* -- do not edit! */" > gen_mk;
  print "" > gen_mk;
}

function trim(s) {
  gsub(/^[[:space:]]+|[[:space:]]+$/, "", s);
  return s;
}

function unquote(s) {
  s = trim(s);
  if (length(s) >= 2 && substr(s, 1, 1) == "\"" && substr(s, length(s), 1) == "\"")
    return substr(s, 2, length(s) - 2);
  if (length(s) >= 2 && substr(s, 1, 1) == "'" && substr(s, length(s), 1) == "'")
    return substr(s, 2, length(s) - 2);
  return s;
}

function strip_comment(line,    out, i, c, q) {
  out = "";
  q = "";
  for (i = 1; i <= length(line); i++) {
    c = substr(line, i, 1);
    if (q != "") {
      out = out c;
      if (c == q) q = "";
    } else {
      if (c == "\"" || c == "'") {
        q = c;
        out = out c;
      } else if (c == "#") {
        break;
      } else {
        out = out c;
      }
    }
  }
  return trim(out);
}

function extract_parens(s,    p1, p2) {
  p1 = index(s, "(");
  if (p1 == 0) return "";
  s = substr(s, p1 + 1);
  p2 = length(s);
  while (p2 > 0 && substr(s, p2, 1) != ")")
    p2--;
  if (p2 == 0) return "";
  return trim(substr(s, 1, p2 - 1));
}

function emit_makeopt(pair,    eq, k, v, sub_eq, sub_k, sub_v) {
  pair = trim(pair);
  if (pair == "") return;
  eq = index(pair, "=");
  if (eq == 0) return;

  k = trim(substr(pair, 1, eq - 1));
  v = trim(substr(pair, eq + 1));

  # Handle SHLDIR=SUBDIR="/bin/sh/Makefile" or SUBDIR="..."
  if (k == "SHLDIR" && match(v, /^SUBDIR[[:space:]]*=/)) {
    sub_eq = index(v, "=");
    sub_v = unquote(substr(v, sub_eq + 1));
    if (sub_v != "") {
      printf "SHLDIR=\t\t%s\n", sub_v > gen_mk;
      printf "SHLDIR_SUBDIR=\t1\n" > gen_mk;
    }
    return;
  }

  sub_eq = index(k, "=");
  if (sub_eq > 0) {
    sub_k = trim(substr(k, 1, sub_eq - 1));
    if (sub_k == "SUBDIR") {
      k = "SHLDIR_SUBDIR";
      v = "1";
      printf "%s=\t\t%s\n", k, v > gen_mk;
      return;
    }
    k = trim(substr(k, sub_eq + 1));
  }

  v = unquote(v);
  if (k != "")
    printf "%s=\t\t%s\n", k, v > gen_mk;
}

function emit_option(name,    opt) {
  opt = toupper(unquote(name));
  gsub(/[^A-Z0-9_]/, "_", opt);
  if (opt != "") {
    printf "#define XV6_OPT_%s 1\n", opt;
    printf "XV6_OPT_%s=\t1\n", opt > gen_mk;
  }
}

{
  line = strip_comment($0);
  if (line == "") next;

  if (!match(line, /^(machine|ident|makeoptions|options|ulib_obj|prog)[[:space:]]*(=[[:space:]]*)?\(/))
    next;

  kw = line;
  sub(/[[:space:]]*(=[[:space:]]*)?\(.*/, "", kw);
  kw = trim(kw);

  inner = extract_parens(line);
  if (inner == "") next;

  if (kw == "machine") {
    val = unquote(inner);
    if (val != "")
      printf "MACHINE=\t%s\n", val > gen_mk;
    next;
  }

  if (kw == "ident") {
    val = unquote(inner);
    if (val != "") {
      printf "IDENT=\t\t%s\n", val > gen_mk;
      printf "#define XV6_IDENT \"%s\"\n", val;
    }
    next;
  }

  if (kw == "makeoptions") {
    n = split(inner, items, ",");
    for (i = 1; i <= n; i++)
      emit_makeopt(items[i]);
    next;
  }

  if (kw == "options") {
    n = split(inner, items, ",");
    for (i = 1; i <= n; i++) {
      m = split(trim(items[i]), words, /[[:space:]]+/);
      for (j = 1; j <= m; j++) {
        if (words[j] != "")
          emit_option(words[j]);
      }
    }
    next;
  }

  if (kw == "ulib_obj") {
    n = split(inner, items, ",");
    for (i = 1; i <= n; i++) {
      obj = unquote(items[i]);
      if (obj != "")
        printf "EXTRA_ULIB+=\t%s\n", obj > gen_mk;
    }
    next;
  }

  if (kw == "prog") {
    n = split(inner, items, ",");
    for (i = 1; i <= n; i++) {
      p = unquote(items[i]);
      if (p != "") {
        if (substr(p, 1, 1) != "/") p = "user/" p;
        printf "EXTRA_UPROGS+=\t%s\n", p > gen_mk;
      }
    }
    next;
  }
}
