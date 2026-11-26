#include <stdlib.h>
#include <locale.h>
#include <string.h>

#define	LOCALE_NAME_MAX	32

static char cats[_LC_LAST][LOCALE_NAME_MAX] = {
	[LC_ALL] = "C",
	[LC_COLLATE] = "C",
	[LC_CTYPE] = "C",
	[LC_MONETARY] = "C",
	[LC_NUMERIC] = "C",
	[LC_TIME] = "C",
	[LC_MESSAGES] = "C",
};

static char all_buf[LOCALE_NAME_MAX * _LC_LAST];

/* Mutable buffers backing struct lconv fields */
static char num_dec[8] = ".";
static char num_thou[8] = "";
static char num_grp[8] = "";

static char mon_int_curr[8] = "";
static char mon_curr[16] = "";
static char mon_dec[8] = "";
static char mon_thou[8] = "";
static char mon_grp[8] = "";
static char mon_pos_sign[8] = "";
static char mon_neg_sign[8] = "";

static struct lconv current_lconv;

static int str_eq(const char *a, const char *b)
{
	if(!a || !b)
		return 0;
	while(*a && *b) {
		if(*a != *b)
			return 0;
		a++;
		b++;
	}
	return *a == *b;
}

static int str_has_prefix(const char *s, const char *prefix)
{
	if(!s || !prefix)
		return 0;
	while(*prefix) {
		if(*s != *prefix)
			return 0;
		s++;
		prefix++;
	}
	return 1;
}

static void copy_name(char *dst, const char *src)
{
	int i = 0;
	while(src[i] && i < LOCALE_NAME_MAX - 1) {
		dst[i] = src[i];
		i++;
	}
	dst[i] = '\0';
}

static int is_supported_locale(const char *name)
{
	if(!name || name[0] == '\0')
		return 0;
	if(str_eq(name, "C") || str_eq(name, "POSIX") ||
	   str_eq(name, "C.UTF-8") || str_eq(name, "C.utf8") ||
	   str_eq(name, "UTF-8") || str_eq(name, "en_US.UTF-8") ||
	   str_eq(name, "en_US.ISO8859-1") || str_eq(name, "en_US") ||
	   str_eq(name, "de_DE.UTF-8") || str_eq(name, "de_DE") ||
	   str_eq(name, "fr_FR.UTF-8") || str_eq(name, "fr_FR"))
		return 1;
	return 0;
}

static const char *resolve_env_locale(int category)
{
	const char *val = 0;
	const char *cat_env = 0;

	val = getenv("LC_ALL");
	if(val && val[0] != '\0')
		return val;

	switch (category) {
	case LC_COLLATE:
		cat_env = "LC_COLLATE";
		break;
	case LC_CTYPE:
		cat_env = "LC_CTYPE";
		break;
	case LC_MONETARY:
		cat_env = "LC_MONETARY";
		break;
	case LC_NUMERIC:
		cat_env = "LC_NUMERIC";
		break;
	case LC_TIME:
		cat_env = "LC_TIME";
		break;
	case LC_MESSAGES:
		cat_env = "LC_MESSAGES";
		break;
	default:
		cat_env = 0;
		break;
	}

	if(cat_env) {
		val = getenv(cat_env);
		if(val && val[0] != '\0')
			return val;
	}

	val = getenv("LANG");
	if(val && val[0] != '\0')
		return val;

	return "C";
}

static void rebuild_lconv(void)
{
	const char *num = cats[LC_NUMERIC];
	const char *mon = cats[LC_MONETARY];

	/* LC_NUMERIC formatting */
	if(str_has_prefix(num, "de_DE") || str_has_prefix(num, "fr_FR")) {
		copy_name(num_dec, ",");
		copy_name(num_thou, ".");
		num_grp[0] = 3;
		num_grp[1] = 0;
	} else if(str_has_prefix(num, "en_US")) {
		copy_name(num_dec, ".");
		copy_name(num_thou, ",");
		num_grp[0] = 3;
		num_grp[1] = 0;
	} else {
		/* C / POSIX */
		copy_name(num_dec, ".");
		num_thou[0] = '\0';
		num_grp[0] = '\0';
	}

	/* LC_MONETARY formatting */
	if(str_has_prefix(mon, "en_US")) {
		copy_name(mon_int_curr, "USD ");
		copy_name(mon_curr, "$");
		copy_name(mon_dec, ".");
		copy_name(mon_thou, ",");
		mon_grp[0] = 3;
		mon_grp[1] = 0;
		mon_pos_sign[0] = '\0';
		copy_name(mon_neg_sign, "-");
		current_lconv.frac_digits = 2;
		current_lconv.int_frac_digits = 2;
		current_lconv.p_cs_precedes = 1;
		current_lconv.n_cs_precedes = 1;
		current_lconv.p_sep_by_space = 0;
		current_lconv.n_sep_by_space = 0;
		current_lconv.p_sign_posn = 1;
		current_lconv.n_sign_posn = 1;
		current_lconv.int_p_cs_precedes = 1;
		current_lconv.int_n_cs_precedes = 1;
		current_lconv.int_p_sep_by_space = 1;
		current_lconv.int_n_sep_by_space = 1;
		current_lconv.int_p_sign_posn = 1;
		current_lconv.int_n_sign_posn = 1;
	} else if(str_has_prefix(mon, "de_DE") || str_has_prefix(mon, "fr_FR")) {
		copy_name(mon_int_curr, "EUR ");
		copy_name(mon_curr, "EUR");
		copy_name(mon_dec, ",");
		copy_name(mon_thou, ".");
		mon_grp[0] = 3;
		mon_grp[1] = 0;
		mon_pos_sign[0] = '\0';
		copy_name(mon_neg_sign, "-");
		current_lconv.frac_digits = 2;
		current_lconv.int_frac_digits = 2;
		current_lconv.p_cs_precedes = 0;
		current_lconv.n_cs_precedes = 0;
		current_lconv.p_sep_by_space = 1;
		current_lconv.n_sep_by_space = 1;
		current_lconv.p_sign_posn = 1;
		current_lconv.n_sign_posn = 1;
		current_lconv.int_p_cs_precedes = 0;
		current_lconv.int_n_cs_precedes = 0;
		current_lconv.int_p_sep_by_space = 1;
		current_lconv.int_n_sep_by_space = 1;
		current_lconv.int_p_sign_posn = 1;
		current_lconv.int_n_sign_posn = 1;
	} else {
		/* C / POSIX */
		mon_int_curr[0] = '\0';
		mon_curr[0] = '\0';
		mon_dec[0] = '\0';
		mon_thou[0] = '\0';
		mon_grp[0] = '\0';
		mon_pos_sign[0] = '\0';
		mon_neg_sign[0] = '\0';
		current_lconv.frac_digits = 127;
		current_lconv.int_frac_digits = 127;
		current_lconv.p_cs_precedes = 127;
		current_lconv.p_sep_by_space = 127;
		current_lconv.n_cs_precedes = 127;
		current_lconv.n_sep_by_space = 127;
		current_lconv.p_sign_posn = 127;
		current_lconv.n_sign_posn = 127;
		current_lconv.int_p_cs_precedes = 127;
		current_lconv.int_n_cs_precedes = 127;
		current_lconv.int_p_sep_by_space = 127;
		current_lconv.int_n_sep_by_space = 127;
		current_lconv.int_p_sign_posn = 127;
		current_lconv.int_n_sign_posn = 127;
	}

	current_lconv.decimal_point = num_dec;
	current_lconv.thousands_sep = num_thou;
	current_lconv.grouping = num_grp;
	current_lconv.int_curr_symbol = mon_int_curr;
	current_lconv.currency_symbol = mon_curr;
	current_lconv.mon_decimal_point = mon_dec;
	current_lconv.mon_thousands_sep = mon_thou;
	current_lconv.mon_grouping = mon_grp;
	current_lconv.positive_sign = mon_pos_sign;
	current_lconv.negative_sign = mon_neg_sign;
}

static const char *format_all_locale(void)
{
	int c, uniform = 1;
	int pos = 0;

	for(c = LC_COLLATE; c < _LC_LAST; c++) {
		if(!str_eq(cats[c], cats[LC_COLLATE])) {
			uniform = 0;
			break;
		}
	}

	if(uniform) {
		copy_name(cats[LC_ALL], cats[LC_COLLATE]);
		return cats[LC_ALL];
	}

	for(c = LC_COLLATE; c < _LC_LAST; c++) {
		const char *s = cats[c];
		if(c > LC_COLLATE && pos < (int) sizeof(all_buf) - 1)
			all_buf[pos++] = '/';
		while(*s && pos < (int) sizeof(all_buf) - 1)
			all_buf[pos++] = *s++;
	}
	all_buf[pos] = '\0';
	copy_name(cats[LC_ALL], all_buf);
	return cats[LC_ALL];
}

char *setlocale(int category, const char *locale)
{
	const char *target;
	int c;

	if(category < LC_ALL || category >= _LC_LAST)
		return 0;

	/* Query current setting without mutating state */
	if(locale == 0) {
		if(category == LC_ALL)
			return format_all_locale();
		return cats[category];
	}

	target = (locale[0] == '\0') ? resolve_env_locale(category) : locale;
	if(!is_supported_locale(target))
		return 0;

	if(category == LC_ALL) {
		for(c = LC_COLLATE; c < _LC_LAST; c++)
			copy_name(cats[c], target);
		copy_name(cats[LC_ALL], target);
	} else {
		copy_name(cats[category], target);
		format_all_locale();
	}

	rebuild_lconv();
	if(category == LC_ALL)
		return cats[LC_ALL];
	return cats[category];
}

struct lconv *localeconv(void)
{
	rebuild_lconv();
	return &current_lconv;
}
