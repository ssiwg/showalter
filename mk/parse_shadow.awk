BEGIN {
  print "#-- do not edit";
  print "";
}

/^[[:space:]]*#/ || /^[[:space:]]*$/ { next }

{
  line = $0;
  sub(/#.*$/, "", line);
  colon = index(line, ":");
  if (colon == 0) next;

  target = substr(line, 1, colon - 1);
  rest = substr(line, colon + 1);

  gsub(/^[[:space:]]+|[[:space:]]+$/, "", target);
  gsub(/^[[:space:]]+|[[:space:]]+$/, "", rest);

  key = target;
  gsub(/[^A-Za-z0-9_]/, "_", key);

  noshadow = 0;
  hostonly = 0;
  noopt = 0;

  n = split(rest, flags, /[[:space:]]+/);
  for (i = 1; i <= n; i++) {
    if (flags[i] == "noshadow") noshadow = 1;
    else if (flags[i] == "hostonly") hostonly = 1;
    else if (flags[i] == "noopt") noopt = 1;
  }

  printf "SHADOW_NOSHADOW_%s=\t%d\n", key, noshadow;
  printf "SHADOW_HOSTONLY_%s=\t%d\n", key, hostonly;
  printf "SHADOW_NOOPT_%s=\t%d\n", key, noopt;
}
