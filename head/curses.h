#ifndef _CURSES_H_
#define _CURSES_H_

#include <stdarg.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <term.h>

#ifndef OK
#define OK 0
#endif
#ifndef ERR
#define ERR (-1)
#endif

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef unsigned int chtype;
typedef unsigned int attr_t;

/* Character & attribute bit layout inside chtype */
#define A_CHARTEXT      0x000000ffU
#define A_COLOR         0x0000ff00U
#define A_ATTRIBUTES    0xffff0000U

#define A_NORMAL        0x00000000U
#define A_STANDOUT      0x00010000U
#define A_UNDERLINE     0x00020000U
#define A_REVERSE       0x00040000U
#define A_BLINK         0x00080000U
#define A_DIM           0x00100000U
#define A_BOLD          0x00200000U
#define A_PROTECT       0x00400000U
#define A_INVIS         0x00800000U
#define A_ALTCHARSET    0x01000000U

#define COLOR_PAIR(n)   (((chtype)(n) << 8) & A_COLOR)
#define PAIR_NUMBER(a)  (((chtype)(a) & A_COLOR) >> 8)

/* Standard colors */
#define COLOR_BLACK     0
#define COLOR_RED       1
#define COLOR_GREEN     2
#define COLOR_YELLOW    3
#define COLOR_BLUE      4
#define COLOR_MAGENTA   5
#define COLOR_CYAN      6
#define COLOR_WHITE     7

/* Key codes */
#define KEY_CODE_YES    0400
#define KEY_MIN         0401
#define KEY_BREAK       0401
#define KEY_DOWN        0402
#define KEY_UP          0403
#define KEY_LEFT        0404
#define KEY_RIGHT       0405
#define KEY_HOME        0406
#define KEY_BACKSPACE   0407
#define KEY_DC          0512
#define KEY_IC          0513
#define KEY_NPAGE       0522
#define KEY_PPAGE       0523
#define KEY_END         0550
#define KEY_MAX         0777

/* ACS fallback symbols */
#define ACS_ULCORNER    '+'
#define ACS_URCORNER    '+'
#define ACS_LLCORNER    '+'
#define ACS_LRCORNER    '+'
#define ACS_LTEE        '+'
#define ACS_RTEE        '+'
#define ACS_BTEE        '+'
#define ACS_TTEE        '+'
#define ACS_HLINE       '-'
#define ACS_VLINE       '|'
#define ACS_PLUS        '+'
#define ACS_S1          '-'
#define ACS_S9          '_'
#define ACS_DIAMOND     '*'
#define ACS_CKBOARD     ':'
#define ACS_DEGREE      '\''
#define ACS_PLMINUS     '#'
#define ACS_BULLET      'o'
#define ACS_LARROW      '<'
#define ACS_RARROW      '>'
#define ACS_DARROW      'v'
#define ACS_UARROW      '^'
#define ACS_BOARD       '#'
#define ACS_LANTERN     '#'
#define ACS_BLOCK       '#'

/* Window flags */
#define _WIN_SCROLLOK   0x01
#define _WIN_CLEAROK    0x02
#define _WIN_LEAVEOK    0x04
#define _WIN_KEYPAD     0x08
#define _WIN_NODELAY    0x10
#define _WIN_SUBWIN     0x20
#define _WIN_PAD        0x40

typedef struct _win_st {
	int _cury;
	int _curx;
	int _maxy;		/* height */
	int _maxx;		/* width */
	int _begy;
	int _begx;
	int _regtop;
	int _regbottom;
	unsigned int _flags;
	attr_t _attrs;
	chtype _bkgd;
	chtype **_y;		/* row pointers */
	int *_firstch;		/* first changed col per row, or -1 */
	int *_lastch;		/* last changed col per row */
	struct _win_st *_parent;
	int _pary;
	int _parx;
} WINDOW;

typedef struct {
	short fg;
	short bg;
} _curses_pair_t;

extern WINDOW *stdscr;
extern WINDOW *curscr;
extern WINDOW *newscr;
extern int COLS;
extern int LINES;
extern int COLOR_PAIRS;
extern int COLORS;
extern int TABSIZE;

/* Lifecycle & terminal modes */
WINDOW *initscr(void);
int endwin(void);
bool isendwin(void);
int cbreak(void);
int nocbreak(void);
int raw(void);
int noraw(void);
int echo(void);
int noecho(void);
int nl(void);
int nonl(void);
int intrflush(WINDOW * win, bool bf);
int keypad(WINDOW * win, bool bf);
int nodelay(WINDOW * win, bool bf);
int notimeout(WINDOW * win, bool bf);
void timeout(int delay);
void wtimeout(WINDOW * win, int delay);
int typeahead(int fd);

/* Windows, subwindows & pads */
WINDOW *newwin(int nlines, int ncols, int begin_y, int begin_x);
WINDOW *subwin(WINDOW * orig, int nlines, int ncols, int begin_y, int begin_x);
WINDOW *derwin(WINDOW * orig, int nlines, int ncols, int begin_y, int begin_x);
WINDOW *newpad(int nlines, int ncols);
int delwin(WINDOW * win);
int mvwin(WINDOW * win, int y, int x);
int mvderwin(WINDOW * win, int pary, int parx);
int wresize(WINDOW * win, int lines, int columns);

/* Refresh & output */
int refresh(void);
int wrefresh(WINDOW * win);
int doupdate(void);
int wnoutrefresh(WINDOW * win);
int redrawwin(WINDOW * win);
int wredrawln(WINDOW * win, int beg_line, int num_lines);
int clearok(WINDOW * win, bool bf);
int idlok(WINDOW * win, bool bf);
void idcok(WINDOW * win, bool bf);
int immedok(WINDOW * win, bool bf);
int leaveok(WINDOW * win, bool bf);
int scrollok(WINDOW * win, bool bf);
int setscrreg(int top, int bot);
int wsetscrreg(WINDOW * win, int top, int bot);
int scrl(int n);
int wscrl(WINDOW * win, int n);
int prefresh(WINDOW * pad, int pminrow, int pmincol,
	     int sminrow, int smincol, int smaxrow, int smaxcol);
int pnoutrefresh(WINDOW * pad, int pminrow, int pmincol,
		 int sminrow, int smincol, int smaxrow, int smaxcol);

/* Cursor & clearing */
int move(int y, int x);
int wmove(WINDOW * win, int y, int x);
int getyx(const WINDOW * win, int *y, int *x);
int getparyx(const WINDOW * win, int *y, int *x);
int getbegyx(const WINDOW * win, int *y, int *x);
int getmaxyx(const WINDOW * win, int *y, int *x);
int erase(void);
int werase(WINDOW * win);
int clear(void);
int wclear(WINDOW * win);
int clrtobot(void);
int wclrtobot(WINDOW * win);
int clrtoeol(void);
int wclrtoeol(WINDOW * win);

/* Character & string output */
int addch(const chtype ch);
int waddch(WINDOW * win, const chtype ch);
int mvaddch(int y, int x, const chtype ch);
int mvwaddch(WINDOW * win, int y, int x, const chtype ch);
int echochar(const chtype ch);
int wechochar(WINDOW * win, const chtype ch);

int addstr(const char *str);
int waddstr(WINDOW * win, const char *str);
int addnstr(const char *str, int n);
int waddnstr(WINDOW * win, const char *str, int n);
int mvaddstr(int y, int x, const char *str);
int mvwaddstr(WINDOW * win, int y, int x, const char *str);
int mvaddnstr(int y, int x, const char *str, int n);
int mvwaddnstr(WINDOW * win, int y, int x, const char *str, int n);

int insch(chtype ch);
int winsch(WINDOW * win, chtype ch);
int mvinsch(int y, int x, chtype ch);
int mvwinsch(WINDOW * win, int y, int x, chtype ch);
int insstr(const char *str);
int winsstr(WINDOW * win, const char *str);
int delch(void);
int wdelch(WINDOW * win);
int mvdelch(int y, int x);
int mvwdelch(WINDOW * win, int y, int x);
int deleteln(void);
int wdeleteln(WINDOW * win);
int insertln(void);
int winsertln(WINDOW * win);

int printw(const char *fmt, ...);
int wprintw(WINDOW * win, const char *fmt, ...);
int mvprintw(int y, int x, const char *fmt, ...);
int mvwprintw(WINDOW * win, int y, int x, const char *fmt, ...);
int vwprintw(WINDOW * win, const char *fmt, va_list ap);
int vw_printw(WINDOW * win, const char *fmt, va_list ap);

/* Attributes, background & color */
int attroff(attr_t attrs);
int wattroff(WINDOW * win, attr_t attrs);
int attron(attr_t attrs);
int wattron(WINDOW * win, attr_t attrs);
int attrset(attr_t attrs);
int wattrset(WINDOW * win, attr_t attrs);
attr_t getattrs(const WINDOW * win);
int standout(void);
int wstandout(WINDOW * win);
int standend(void);
int wstandend(WINDOW * win);
void bkgdset(chtype ch);
void wbkgdset(WINDOW * win, chtype ch);
int bkgd(chtype ch);
int wbkgd(WINDOW * win, chtype ch);
chtype getbkgd(const WINDOW * win);

bool has_colors(void);
bool can_change_color(void);
int start_color(void);
int init_pair(short pair, short fg, short bg);
int pair_content(short pair, short *fg, short *bg);
int init_color(short color, short r, short g, short b);
int color_content(short color, short *r, short *g, short *b);

/* Borders & boxes */
int box(WINDOW * win, chtype verch, chtype horch);
int wborder(WINDOW * win, chtype ls, chtype rs, chtype ts, chtype bs,
	    chtype tl, chtype tr, chtype bl, chtype br);
int border(chtype ls, chtype rs, chtype ts, chtype bs,
	   chtype tl, chtype tr, chtype bl, chtype br);
int hline(chtype ch, int n);
int whline(WINDOW * win, chtype ch, int n);
int mvhline(int y, int x, chtype ch, int n);
int mvwhline(WINDOW * win, int y, int x, chtype ch, int n);
int vline(chtype ch, int n);
int wvline(WINDOW * win, chtype ch, int n);
int mvvline(int y, int x, chtype ch, int n);
int mvwvline(WINDOW * win, int y, int x, chtype ch, int n);

/* Input & misc */
int getch(void);
int wgetch(WINDOW * win);
int mvgetch(int y, int x);
int mvwgetch(WINDOW * win, int y, int x);
int ungetch(int ch);
int getstr(char *str);
int wgetstr(WINDOW * win, char *str);
int wgetnstr(WINDOW * win, char *str, int n);
int mvgetstr(int y, int x, char *str);
int mvwgetstr(WINDOW * win, int y, int x, char *str);
int beep(void);
int flash(void);
int napms(int ms);
char *keyname(int c);
int erasechar(void);
int killchar(void);
void use_env(bool f);

#endif				/* !_CURSES_H_ */
