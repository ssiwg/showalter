BEGIN {
	in_recipe = 0
}

function ltrim_spaces(s,    out) {
	out = s
	sub(/^[[:space:]]+/, "", out)
	return out
}

function is_target_line(line,    trimmed, head, colon_pos) {
	if (line ~ /^[[:space:]]/)
		return 0
	trimmed = ltrim_spaces(line)
	if (trimmed == "" || trimmed ~ /^#/ || trimmed ~ /^\./)
		return 0
	colon_pos = index(trimmed, ":")
	if (colon_pos == 0)
		return 0
	head = substr(trimmed, 1, colon_pos - 1)
	if (head ~ /=/)
		return 0
	return 1
}

{
	if (is_target_line($0)) {
		in_recipe = 1
		print $0
		next
	}

	if ($0 ~ /^[[:space:]]*$/) {
		in_recipe = 0
		print $0
		next
	}

	if (in_recipe && $0 ~ /^  /) {
		sub(/^ +/, "\t", $0)
		print $0
		next
	}

	if ($0 !~ /^[[:space:]]/ && $0 !~ /^\\/) {
		in_recipe = 0
	}

	print $0
}
