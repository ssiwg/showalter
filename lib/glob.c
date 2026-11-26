#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <glob.h>
#include <stdlib.h>
#include <string.h>

static int glob_use_escape(int flags)
{
	if(flags & GLOB_NOESCAPE)
		return 0;
	return 1;
}

static int glob_match_bracket(const char **pp, unsigned char ch, int escape)
{
	const char *p = *pp;
	int negate = 0;
	int matched = 0;
	int first = 1;

	if(*p == '!' || *p == '^') {
		negate = 1;
		p++;
	}

	while(*p != '\0') {
		if(*p == ']' && !first) {
			*pp = p + 1;
			return negate ? !matched : matched;
		}
		first = 0;

		unsigned char c1;
		if(*p == '\\' && escape && p[1] != '\0') {
			p++;
			c1 = (unsigned char) *p++;
		} else {
			c1 = (unsigned char) *p++;
		}

		if(*p == '-' && p[1] != '\0' && p[1] != ']') {
			p++;
			unsigned char c2;
			if(*p == '\\' && escape && p[1] != '\0') {
				p++;
				c2 = (unsigned char) *p++;
			} else {
				c2 = (unsigned char) *p++;
			}
			if(c1 <= c2) {
				if(ch >= c1 && ch <= c2)
					matched = 1;
			} else {
				if(ch >= c2 && ch <= c1)
					matched = 1;
			}
		} else {
			if(ch == c1)
				matched = 1;
		}
	}

	*pp = *pp;
	return ch == (unsigned char) '[';
}

static int glob_fnmatch(const char *pat, const char *str, int flags)
{
	int escape = glob_use_escape(flags);
	const char *s = str;
	const char *p = pat;
	const char *star_p = 0;
	const char *star_s = 0;

	if(*s == '.') {
		if(*p == '\\' && escape && p[1] == '.') {
			p += 2;
			s += 1;
		} else if(*p == '.') {
			p += 1;
			s += 1;
		} else {
			return 0;
		}
	}

	while(*s != '\0') {
		if(*p == '\\' && escape) {
			if(p[1] == '\0')
				return 0;
			if(*s == p[1]) {
				p += 2;
				s++;
				continue;
			}
		} else if(*p == '?') {
			p++;
			s++;
			continue;
		} else if(*p == '*') {
			while(*p == '*')
				p++;
			star_p = p;
			star_s = s;
			continue;
		} else if(*p == '[') {
			const char *after = p + 1;
			const char *scan = after;
			int closed = 0;
			if(*scan == '!' || *scan == '^')
				scan++;
			while(*scan != '\0') {
				if(*scan == ']' && scan != after &&
				   !(*scan == ']' && (scan == after + 1)
				     && (*after == '!' || *after == '^'))) {
					closed = 1;
					break;
				}
				if(*scan == '\\' && escape && scan[1] != '\0')
					scan++;
				scan++;
			}
			if(closed) {
				const char *bp = p + 1;
				if(glob_match_bracket
				   (&bp, (unsigned char) *s, escape)) {
					p = scan + 1;
					s++;
					continue;
				}
			} else if(*s == '[') {
				p++;
				s++;
				continue;
			}
		} else if(*p == *s) {
			p++;
			s++;
			continue;
		}

		if(star_p != 0) {
			p = star_p;
			s = ++star_s;
			continue;
		}
		return 0;
	}

	while(*p == '*')
		p++;
	return *p == '\0';
}

static int glob_has_meta(const char *p, int escape)
{
	for(; *p != '\0'; p++) {
		if(*p == '\\' && escape) {
			if(p[1] != '\0')
				p++;
			continue;
		}
		if(*p == '*' || *p == '?' || *p == '[')
			return 1;
	}
	return 0;
}

static int glob_add_path(glob_t *pglob, const char *path, int flags)
{
	size_t offs = (flags & GLOB_DOOFFS) ? pglob->gl_offs : 0;
	size_t total_slots = offs + pglob->gl_pathc + 1 + 1;
	char **newv;
	char *copy;
	size_t len;

	len = strlen(path);
	copy = (char *) malloc(len + 1);
	if(!copy)
		return GLOB_NOSPACE;
	strcpy(copy, path);

	newv = (char **) malloc(total_slots * sizeof(char *));
	if(!newv) {
		free(copy);
		return GLOB_NOSPACE;
	}

	for(size_t i = 0; i < offs; i++)
		newv[i] = (pglob->gl_pathv
			   && pglob->gl_pathv[i]) ? pglob->gl_pathv[i] : 0;

	for(size_t i = 0; i < pglob->gl_pathc; i++)
		newv[offs + i] = pglob->gl_pathv[offs + i];

	newv[offs + pglob->gl_pathc] = copy;
	newv[offs + pglob->gl_pathc + 1] = 0;

	free(pglob->gl_pathv);
	pglob->gl_pathv = newv;
	pglob->gl_pathc++;
	pglob->gl_matchc++;
	return 0;
}

static void glob_sort_range(char **arr, size_t n)
{
	for(size_t i = 1; i < n; i++) {
		char *key = arr[i];
		size_t j = i;
		while(j > 0 && strcmp(arr[j - 1], key) > 0) {
			arr[j] = arr[j - 1];
			j--;
		}
		arr[j] = key;
	}
}

static char *glob_expand_tilde(const char *pattern)
{
	const char *home;
	const char *rest;
	char *out;
	size_t hlen, rlen;

	if(pattern[0] != '~')
		return 0;
	if(pattern[1] != '\0' && pattern[1] != '/')
		return 0;

	home = getenv("HOME");
	if(!home || *home == '\0')
		return 0;

	rest = (pattern[1] == '/') ? (pattern + 1) : "";
	hlen = strlen(home);
	while(hlen > 1 && home[hlen - 1] == '/')
		hlen--;
	rlen = strlen(rest);

	out = (char *) malloc(hlen + rlen + 1);
	if(!out)
		return 0;
	memcpy(out, home, hlen);
	strcpy(out + hlen, rest);
	return out;
}

static int
glob_expand_dir(const char *dir_prefix, const char *comp_pat,
		const char *tail_pat, int flags,
		int (*errfunc)(const char *, int), glob_t *pglob)
{
	int escape = glob_use_escape(flags);
	const char *open_dir = (*dir_prefix != '\0') ? dir_prefix : ".";
	DIR *dir = opendir(open_dir);
	if(!dir) {
		int err = errno;
		if(errfunc && errfunc(open_dir, err) != 0)
			return GLOB_ABORTED;
		if(flags & GLOB_ERR)
			return GLOB_ABORTED;
		return 0;
	}

	struct dirent *de;
	while((de = readdir(dir)) != 0) {
		if(!glob_fnmatch(comp_pat, de->d_name, flags))
			continue;

		size_t dlen = strlen(dir_prefix);
		size_t nlen = strlen(de->d_name);
		int need_slash = (dlen > 0 && dir_prefix[dlen - 1] != '/');
		char *cand =
		    (char *) malloc(dlen + (need_slash ? 1 : 0) + nlen + 1);
		if(!cand) {
			closedir(dir);
			return GLOB_NOSPACE;
		}
		strcpy(cand, dir_prefix);
		if(need_slash)
			strcat(cand, "/");
		strcat(cand, de->d_name);

		if(*tail_pat != '\0') {
			struct stat st;
			if(stat(cand, &st) == 0 && S_ISDIR(st.st_mode)) {
				size_t clen = strlen(cand);
				size_t tlen = strlen(tail_pat);
				char *next_pat =
				    (char *) malloc(clen + 1 + tlen + 1);
				if(!next_pat) {
					free(cand);
					closedir(dir);
					return GLOB_NOSPACE;
				}
				strcpy(next_pat, cand);
				strcat(next_pat, "/");
				strcat(next_pat, tail_pat);

				int rc = 0;
				const char *p = next_pat;
				const char *slash = strchr(p, '/');
				if(!slash) {
					if(!glob_has_meta(p, escape)) {
						struct stat st2;
						if(stat(p, &st2) == 0) {
							if((flags & GLOB_MARK)
							   && S_ISDIR(st2.
								      st_mode))
							{
								size_t pl =
								    strlen(p);
								char *m =
								    (char *)
								    malloc(pl +
									   2);
								if(!m)
									rc = GLOB_NOSPACE;
								else {
									strcpy
									    (m,
									     p);
									m[pl] =
									    '/';
									m[pl +
									  1] =
								       '\0';
									rc = glob_add_path(pglob, m, flags);
									free(m);
								}
							} else {
								rc = glob_add_path(pglob, p, flags);
							}
						}
					} else {
						rc = glob_expand_dir("", p, "",
								     flags,
								     errfunc,
								     pglob);
					}
				} else {
					size_t pre_len = (size_t) (slash - p);
					char *seg =
					    (char *) malloc(pre_len + 1);
					if(!seg) {
						rc = GLOB_NOSPACE;
					} else {
						memcpy(seg, p, pre_len);
						seg[pre_len] = '\0';
						if(!glob_has_meta(seg, escape)) {
							char *sub_pre =
							    (char *)
							    malloc(pre_len + 2);
							if(!sub_pre) {
								rc = GLOB_NOSPACE;
							} else {
								strcpy(sub_pre,
								       seg);
								strcat(sub_pre,
								       "/");
								rc = glob_expand_dir(sub_pre, slash + 1, "", flags, errfunc, pglob);
								free(sub_pre);
							}
						} else {
							rc = glob_expand_dir("",
									     seg,
									     slash
									     +
									     1,
									     flags,
									     errfunc,
									     pglob);
						}
						free(seg);
					}
				}
				free(next_pat);
				free(cand);
				if(rc != 0) {
					closedir(dir);
					return rc;
				}
			} else {
				free(cand);
			}
		} else {
			struct stat st;
			if((flags & GLOB_MARK) && stat(cand, &st) == 0
			   && S_ISDIR(st.st_mode)) {
				size_t clen = strlen(cand);
				char *marked = (char *) malloc(clen + 2);
				if(!marked) {
					free(cand);
					closedir(dir);
					return GLOB_NOSPACE;
				}
				strcpy(marked, cand);
				marked[clen] = '/';
				marked[clen + 1] = '\0';
				int rc = glob_add_path(pglob, marked, flags);
				free(marked);
				free(cand);
				if(rc != 0) {
					closedir(dir);
					return rc;
				}
			} else {
				int rc = glob_add_path(pglob, cand, flags);
				free(cand);
				if(rc != 0) {
					closedir(dir);
					return rc;
				}
			}
		}
	}

	closedir(dir);
	return 0;
}

int
glob(const char *__restrict pattern, int flags,
     int (*errfunc)(const char *, int), glob_t *__restrict pglob)
{
	char *tilde_exp = 0;
	const char *pat = pattern;
	int escape = glob_use_escape(flags);
	size_t start_count;
	int rc = 0;

	if(!pattern || !pglob)
		return GLOB_NOMATCH;

	if(!(flags & GLOB_APPEND)) {
		pglob->gl_pathc = 0;
		pglob->gl_matchc = 0;
		pglob->gl_pathv = 0;
		if(!(flags & GLOB_DOOFFS))
			pglob->gl_offs = 0;
	}
	pglob->gl_flags = flags;
	pglob->gl_errfunc = errfunc;
	start_count = pglob->gl_pathc;

	if(flags & GLOB_TILDE) {
		tilde_exp = glob_expand_tilde(pat);
		if(tilde_exp)
			pat = tilde_exp;
	}

	if(glob_has_meta(pat, escape))
		pglob->gl_flags |= GLOB_MAGCHAR;

	if((flags & GLOB_NOMAGIC) && !glob_has_meta(pat, escape)) {
		rc = glob_add_path(pglob, pat, flags);
		free(tilde_exp);
		return rc;
	}

	if(!glob_has_meta(pat, escape)) {
		struct stat st;
		if(stat(pat, &st) == 0) {
			if((flags & GLOB_MARK) && S_ISDIR(st.st_mode)) {
				size_t plen = strlen(pat);
				char *m = (char *) malloc(plen + 2);
				if(!m) {
					free(tilde_exp);
					return GLOB_NOSPACE;
				}
				strcpy(m, pat);
				m[plen] = '/';
				m[plen + 1] = '\0';
				rc = glob_add_path(pglob, m, flags);
				free(m);
			} else {
				rc = glob_add_path(pglob, pat, flags);
			}
		}
	} else {
		const char *cur = pat;
		char *prefix = (char *) malloc(1);
		if(!prefix) {
			free(tilde_exp);
			return GLOB_NOSPACE;
		}
		prefix[0] = '\0';

		while(*cur != '\0') {
			while(*cur == '/') {
				size_t plen = strlen(prefix);
				char *np = (char *) realloc(prefix, plen + 2);
				if(!np) {
					free(prefix);
					free(tilde_exp);
					return GLOB_NOSPACE;
				}
				prefix = np;
				prefix[plen] = '/';
				prefix[plen + 1] = '\0';
				cur++;
			}
			if(*cur == '\0')
				break;

			const char *slash = strchr(cur, '/');
			size_t slen =
			    slash ? (size_t) (slash - cur) : strlen(cur);
			char *seg = (char *) malloc(slen + 1);
			if(!seg) {
				free(prefix);
				free(tilde_exp);
				return GLOB_NOSPACE;
			}
			memcpy(seg, cur, slen);
			seg[slen] = '\0';

			if(!glob_has_meta(seg, escape)) {
				size_t plen = strlen(prefix);
				char *np = (char *) malloc(plen + slen + 1);
				if(!np) {
					free(seg);
					free(prefix);
					free(tilde_exp);
					return GLOB_NOSPACE;
				}
				strcpy(np, prefix);
				strcat(np, seg);
				free(prefix);
				prefix = np;
				free(seg);
				cur = slash ? slash : (cur + slen);
			} else {
				const char *rest = slash ? slash : "";
				size_t plen = strlen(prefix);
				char *base = (char *) malloc(plen + 1);
				if(!base) {
					free(seg);
					free(prefix);
					free(tilde_exp);
					return GLOB_NOSPACE;
				}
				strcpy(base, prefix);

				glob_t sub;
				memset(&sub, 0, sizeof(sub));
				rc = glob_expand_dir(base, seg, "",
						     flags & ~GLOB_APPEND,
						     errfunc, &sub);
				free(base);
				free(seg);
				free(prefix);
				free(tilde_exp);

				if(rc != 0) {
					globfree(&sub);
					return rc;
				}

				if(*rest == '\0') {
					if(!(flags & GLOB_NOSORT)
					   && sub.gl_pathc > 1)
						glob_sort_range(sub.gl_pathv,
								sub.gl_pathc);
					for(size_t i = 0; i < sub.gl_pathc; i++) {
						rc = glob_add_path(pglob,
								   sub.
								   gl_pathv[i],
								   flags);
						if(rc != 0) {
							globfree(&sub);
							return rc;
						}
					}
				} else {
					for(size_t i = 0; i < sub.gl_pathc; i++) {
						size_t mlen =
						    strlen(sub.gl_pathv[i]);
						size_t rlen = strlen(rest);
						char *comb =
						    (char *) malloc(mlen +
								    rlen + 1);
						if(!comb) {
							globfree(&sub);
							return GLOB_NOSPACE;
						}
						strcpy(comb, sub.gl_pathv[i]);
						strcat(comb, rest);
						rc = glob(comb,
							  flags | GLOB_APPEND,
							  errfunc, pglob);
						free(comb);
						if(rc != 0
						   && rc != GLOB_NOMATCH) {
							globfree(&sub);
							return rc;
						}
					}
				}
				globfree(&sub);
				if(pglob->gl_pathc == start_count
				   && (flags & GLOB_NOCHECK))
					return glob_add_path(pglob, pattern,
							     flags);
				return (pglob->gl_pathc >
					start_count) ? 0 : GLOB_NOMATCH;
			}
		}

		free(prefix);
	}

	free(tilde_exp);

	if(pglob->gl_pathc == start_count) {
		if(flags & GLOB_NOCHECK)
			return glob_add_path(pglob, pattern, flags);
		return GLOB_NOMATCH;
	}

	if(!(flags & GLOB_NOSORT) && pglob->gl_pathc > start_count + 1) {
		size_t offs = (flags & GLOB_DOOFFS) ? pglob->gl_offs : 0;
		glob_sort_range(pglob->gl_pathv + offs + start_count,
				pglob->gl_pathc - start_count);
	}

	return 0;
}

void globfree(glob_t *pglob)
{
	size_t offs;

	if(!pglob || !pglob->gl_pathv)
		return;

	offs = (pglob->gl_flags & GLOB_DOOFFS) ? pglob->gl_offs : 0;
	for(size_t i = 0; i < pglob->gl_pathc; i++)
		free(pglob->gl_pathv[offs + i]);
	free(pglob->gl_pathv);
	pglob->gl_pathv = 0;
	pglob->gl_pathc = 0;
	pglob->gl_matchc = 0;
}
