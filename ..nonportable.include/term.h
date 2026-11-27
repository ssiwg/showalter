#ifndef _TERM_H_
#define _TERM_H_

typedef struct term TERMINAL;

extern TERMINAL *cur_term;
extern char *clear_screen;
extern char *clr_eol;
extern char *cursor_address;
extern char *cursor_left;
extern char *cursor_right;
extern char *cursor_up;
extern char *cursor_down;

extern char *UP;
extern char *BC;
extern char PC;

int tgetent(char *bp, const char *name);
int tgetnum(const char *id);
int tgetflag(const char *id);
char *tgetstr(const char *id, char **area);
char *tgoto(const char *cap, int col, int row);
int tputs(const char *str, int affcnt, int (*outc)(int));

#endif				/* !_TERM_H_ */
