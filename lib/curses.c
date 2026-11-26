#include <ctype.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <curses.h>

#define MAX_COLOR_PAIRS 256
#define MAX_COLORS      16
#define UNGET_MAX       32

WINDOW *stdscr = NULL;
WINDOW *curscr = NULL;
WINDOW *newscr = NULL;

int COLS = 80;
int LINES = 24;
int COLOR_PAIRS = MAX_COLOR_PAIRS;
int COLORS = MAX_COLORS;
int TABSIZE = 8;

static bool _inited = FALSE;
static bool _ended = FALSE;
static bool _cbreak_mode = FALSE;
static bool _raw_mode = FALSE;
static bool _echo_mode = TRUE;
static bool _nl_mode = TRUE;
static bool _colors_started = FALSE;
static bool _use_env = TRUE;

static int _phys_y = -1;
static int _phys_x = -1;
static attr_t _phys_attrs = A_NORMAL;

static _curses_pair_t _pairs[MAX_COLOR_PAIRS];
static int _unget_buf[UNGET_MAX];
static int _unget_len = 0;

static void _emit_str(const char *s)
{
	if(s == NULL)
		return;
	while(*s != '\0') {
		putchar((unsigned char) *s);
		s++;
	}
}

static void _emit_num(int v)
{
	char buf[32];
	int i = 0;

	if(v < 0) {
		putchar('-');
		v = -v;
	}
	do {
		buf[i++] = (char) ('0' + (v % 10));
		v /= 10;
	} while(v > 0 && i < (int) sizeof(buf));
	while(i > 0)
		putchar(buf[--i]);
}

static void _mark_row_dirty(WINDOW *win, int y, int x)
{
	if(win == NULL || y < 0 || y >= win->_maxy || x < 0 || x >= win->_maxx)
		return;
	if(win->_firstch[y] < 0 || x < win->_firstch[y])
		win->_firstch[y] = x;
	if(win->_lastch[y] < 0 || x > win->_lastch[y])
		win->_lastch[y] = x;
}

static void _mark_all_dirty(WINDOW *win)
{
	int y;

	if(win == NULL)
		return;
	for(y = 0; y < win->_maxy; y++) {
		win->_firstch[y] = 0;
		win->_lastch[y] = win->_maxx - 1;
	}
}

static void _free_win_buffers(WINDOW *win)
{
	int y;

	if(win == NULL)
		return;
	if(!(win->_flags & _WIN_SUBWIN) && win->_y != NULL) {
		for(y = 0; y < win->_maxy; y++)
			free(win->_y[y]);
	}
	free(win->_y);
	free(win->_firstch);
	free(win->_lastch);
	win->_y = NULL;
	win->_firstch = NULL;
	win->_lastch = NULL;
}

static int _alloc_win_buffers(WINDOW *win, int nlines, int ncols)
{
	int y;

	win->_y = malloc(sizeof(chtype *) * (size_t) nlines);
	win->_firstch = malloc(sizeof(int) * (size_t) nlines);
	win->_lastch = malloc(sizeof(int) * (size_t) nlines);
	if(win->_y == NULL || win->_firstch == NULL || win->_lastch == NULL) {
		free(win->_y);
		free(win->_firstch);
		free(win->_lastch);
		win->_y = NULL;
		win->_firstch = NULL;
		win->_lastch = NULL;
		return ERR;
	}

	for(y = 0; y < nlines; y++) {
		win->_y[y] = NULL;
		win->_firstch[y] = -1;
		win->_lastch[y] = -1;
	}

	if(!(win->_flags & _WIN_SUBWIN)) {
		for(y = 0; y < nlines; y++) {
			int x;
			win->_y[y] = malloc(sizeof(chtype) * (size_t) ncols);
			if(win->_y[y] == NULL) {
				_free_win_buffers(win);
				return ERR;
			}
			for(x = 0; x < ncols; x++)
				win->_y[y][x] = win->_bkgd;
		}
	}
	return OK;
}

static void _sync_subwin_rows(WINDOW *win)
{
	int y;

	if(win == NULL || !(win->_flags & _WIN_SUBWIN) || win->_parent == NULL)
		return;
	for(y = 0; y < win->_maxy; y++) {
		int py = win->_pary + y;
		if(py >= 0 && py < win->_parent->_maxy &&
		   win->_parent->_y != NULL && win->_parent->_y[py] != NULL) {
			win->_y[y] = win->_parent->_y[py] + win->_parx;
		} else {
			win->_y[y] = NULL;
		}
	}
}

static void _query_screen_size(void)
{
	int cols = 80;
	int lines = 24;

	if(_use_env) {
		const char *s = getenv("COLUMNS");
		if(s != NULL && *s != '\0') {
			int v = atoi(s);
			if(v > 0)
				cols = v;
		}
		s = getenv("LINES");
		if(s != NULL && *s != '\0') {
			int v = atoi(s);
			if(v > 0)
				lines = v;
		}
	}
	COLS = cols;
	LINES = lines;
}

WINDOW *initscr(void)
{
	int i;

	if(_inited && !_ended)
		return stdscr;

	_query_screen_size();
	tgetent(NULL, getenv("TERM"));

	for(i = 0; i < MAX_COLOR_PAIRS; i++) {
		_pairs[i].fg = -1;
		_pairs[i].bg = -1;
	}

	if(stdscr == NULL)
		stdscr = newwin(LINES, COLS, 0, 0);
	if(curscr == NULL)
		curscr = newwin(LINES, COLS, 0, 0);
	if(newscr == NULL)
		newscr = newwin(LINES, COLS, 0, 0);

	if(stdscr == NULL || curscr == NULL || newscr == NULL)
		return NULL;

	_inited = TRUE;
	_ended = FALSE;
	_phys_y = -1;
	_phys_x = -1;
	_phys_attrs = A_NORMAL;
	clearok(stdscr, TRUE);
	return stdscr;
}

int endwin(void)
{
	_emit_str("\033[0m\033[?25h\r\n");
	fflush(stdout);
	_ended = TRUE;
	return OK;
}

bool isendwin(void)
{
	return _ended;
}

int cbreak(void)
{
	_cbreak_mode = TRUE;
	return OK;
}

int nocbreak(void)
{
	_cbreak_mode = FALSE;
	_raw_mode = FALSE;
	return OK;
}

int raw(void)
{
	_raw_mode = TRUE;
	_cbreak_mode = TRUE;
	return OK;
}

int noraw(void)
{
	_raw_mode = FALSE;
	return OK;
}

int echo(void)
{
	_echo_mode = TRUE;
	return OK;
}

int noecho(void)
{
	_echo_mode = FALSE;
	return OK;
}

int nl(void)
{
	_nl_mode = TRUE;
	return OK;
}

int nonl(void)
{
	_nl_mode = FALSE;
	return OK;
}

int intrflush(WINDOW *win, bool bf)
{
	(void) win;
	(void) bf;
	return OK;
}

int keypad(WINDOW *win, bool bf)
{
	if(win == NULL)
		return ERR;
	if(bf)
		win->_flags |= _WIN_KEYPAD;
	else
		win->_flags &= ~_WIN_KEYPAD;
	return OK;
}

int nodelay(WINDOW *win, bool bf)
{
	if(win == NULL)
		return ERR;
	if(bf)
		win->_flags |= _WIN_NODELAY;
	else
		win->_flags &= ~_WIN_NODELAY;
	return OK;
}

int notimeout(WINDOW *win, bool bf)
{
	(void) win;
	(void) bf;
	return OK;
}

void timeout(int delay)
{
	if(stdscr != NULL)
		wtimeout(stdscr, delay);
}

void wtimeout(WINDOW *win, int delay)
{
	if(win == NULL)
		return;
	if(delay == 0)
		win->_flags |= _WIN_NODELAY;
	else
		win->_flags &= ~_WIN_NODELAY;
}

int typeahead(int fd)
{
	(void) fd;
	return OK;
}

WINDOW *newwin(int nlines, int ncols, int begin_y, int begin_x)
{
	WINDOW *win;

	if(nlines <= 0)
		nlines = LINES - begin_y;
	if(ncols <= 0)
		ncols = COLS - begin_x;
	if(nlines <= 0 || ncols <= 0)
		return NULL;

	win = malloc(sizeof(WINDOW));
	if(win == NULL)
		return NULL;

	memset(win, 0, sizeof(WINDOW));
	win->_maxy = nlines;
	win->_maxx = ncols;
	win->_begy = begin_y;
	win->_begx = begin_x;
	win->_regtop = 0;
	win->_regbottom = nlines - 1;
	win->_attrs = A_NORMAL;
	win->_bkgd = ' ';

	if(_alloc_win_buffers(win, nlines, ncols) != OK) {
		free(win);
		return NULL;
	}
	return win;
}

WINDOW *subwin(WINDOW *orig, int nlines, int ncols, int begin_y, int begin_x)
{
	if(orig == NULL)
		return NULL;
	return derwin(orig, nlines, ncols, begin_y - orig->_begy,
		      begin_x - orig->_begx);
}

WINDOW *derwin(WINDOW *orig, int nlines, int ncols, int pary, int parx)
{
	WINDOW *win;

	if(orig == NULL || pary < 0 || parx < 0)
		return NULL;
	if(nlines <= 0)
		nlines = orig->_maxy - pary;
	if(ncols <= 0)
		ncols = orig->_maxx - parx;
	if(nlines <= 0 || ncols <= 0)
		return NULL;
	if(pary + nlines > orig->_maxy || parx + ncols > orig->_maxx)
		return NULL;

	win = malloc(sizeof(WINDOW));
	if(win == NULL)
		return NULL;

	memset(win, 0, sizeof(WINDOW));
	win->_maxy = nlines;
	win->_maxx = ncols;
	win->_begy = orig->_begy + pary;
	win->_begx = orig->_begx + parx;
	win->_pary = pary;
	win->_parx = parx;
	win->_parent = orig;
	win->_regtop = 0;
	win->_regbottom = nlines - 1;
	win->_flags = _WIN_SUBWIN;
	win->_attrs = orig->_attrs;
	win->_bkgd = orig->_bkgd;

	if(_alloc_win_buffers(win, nlines, ncols) != OK) {
		free(win);
		return NULL;
	}
	_sync_subwin_rows(win);
	return win;
}

WINDOW *newpad(int nlines, int ncols)
{
	WINDOW *pad = newwin(nlines, ncols, 0, 0);

	if(pad != NULL)
		pad->_flags |= _WIN_PAD;
	return pad;
}

int delwin(WINDOW *win)
{
	if(win == NULL)
		return ERR;
	_free_win_buffers(win);
	free(win);
	return OK;
}

int mvwin(WINDOW *win, int y, int x)
{
	if(win == NULL || y < 0 || x < 0)
		return ERR;
	win->_begy = y;
	win->_begx = x;
	_mark_all_dirty(win);
	return OK;
}

int mvderwin(WINDOW *win, int pary, int parx)
{
	if(win == NULL || win->_parent == NULL || pary < 0 || parx < 0)
		return ERR;
	if(pary + win->_maxy > win->_parent->_maxy ||
	   parx + win->_maxx > win->_parent->_maxx)
		return ERR;
	win->_pary = pary;
	win->_parx = parx;
	win->_begy = win->_parent->_begy + pary;
	win->_begx = win->_parent->_begx + parx;
	_sync_subwin_rows(win);
	_mark_all_dirty(win);
	return OK;
}

int wresize(WINDOW *win, int lines, int columns)
{
	int oldy, oldx, y, x;
	chtype **new_rows;
	int *new_first, *new_last;

	if(win == NULL || lines <= 0 || columns <= 0)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		return ERR;

	oldy = win->_maxy;
	oldx = win->_maxx;

	new_rows = malloc(sizeof(chtype *) * (size_t) lines);
	new_first = malloc(sizeof(int) * (size_t) lines);
	new_last = malloc(sizeof(int) * (size_t) lines);
	if(new_rows == NULL || new_first == NULL || new_last == NULL) {
		free(new_rows);
		free(new_first);
		free(new_last);
		return ERR;
	}

	for(y = 0; y < lines; y++) {
		new_rows[y] = malloc(sizeof(chtype) * (size_t) columns);
		if(new_rows[y] == NULL) {
			int k;
			for(k = 0; k < y; k++)
				free(new_rows[k]);
			free(new_rows);
			free(new_first);
			free(new_last);
			return ERR;
		}
		for(x = 0; x < columns; x++) {
			if(y < oldy && x < oldx && win->_y[y] != NULL)
				new_rows[y][x] = win->_y[y][x];
			else
				new_rows[y][x] = win->_bkgd;
		}
		new_first[y] = 0;
		new_last[y] = columns - 1;
	}

	_free_win_buffers(win);
	win->_y = new_rows;
	win->_firstch = new_first;
	win->_lastch = new_last;
	win->_maxy = lines;
	win->_maxx = columns;
	if(win->_cury >= lines)
		win->_cury = lines - 1;
	if(win->_curx >= columns)
		win->_curx = columns - 1;
	win->_regtop = 0;
	win->_regbottom = lines - 1;
	return OK;
}

static void _apply_attrs(attr_t attrs)
{
	short pair;

	attrs &= (A_ATTRIBUTES | A_COLOR);
	if(attrs == _phys_attrs)
		return;

	_emit_str("\033[0m");
	if(attrs & A_BOLD)
		_emit_str("\033[1m");
	if(attrs & A_DIM)
		_emit_str("\033[2m");
	if(attrs & A_UNDERLINE)
		_emit_str("\033[4m");
	if(attrs & A_BLINK)
		_emit_str("\033[5m");
	if(attrs & (A_REVERSE | A_STANDOUT))
		_emit_str("\033[7m");
	if(attrs & A_INVIS)
		_emit_str("\033[8m");

	pair = (short) PAIR_NUMBER(attrs);
	if(pair > 0 && pair < MAX_COLOR_PAIRS) {
		short fg = _pairs[pair].fg;
		short bg = _pairs[pair].bg;
		if(fg >= 0 && fg < 8) {
			_emit_str("\033[3");
			_emit_num(fg);
			_emit_str("m");
		}
		if(bg >= 0 && bg < 8) {
			_emit_str("\033[4");
			_emit_num(bg);
			_emit_str("m");
		}
	}
	_phys_attrs = attrs;
}

static void _phys_move(int y, int x)
{
	if(y == _phys_y && x == _phys_x)
		return;
	_emit_str("\033[");
	_emit_num(y + 1);
	_emit_str(";");
	_emit_num(x + 1);
	_emit_str("H");
	_phys_y = y;
	_phys_x = x;
}

int wnoutrefresh(WINDOW *win)
{
	int y, x;

	if(win == NULL)
		return ERR;
	if(newscr == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	if(win->_flags & _WIN_CLEAROK) {
		_emit_str("\033[H\033[J");
		_phys_y = 0;
		_phys_x = 0;
		_mark_all_dirty(win);
		win->_flags &= ~_WIN_CLEAROK;
	}

	for(y = 0; y < win->_maxy; y++) {
		int sy = win->_begy + y;
		int start_x, end_x;

		if(sy < 0 || sy >= newscr->_maxy || win->_y[y] == NULL)
			continue;
		if(win->_firstch[y] < 0)
			continue;

		start_x = win->_firstch[y];
		end_x = win->_lastch[y];
		if(start_x < 0)
			start_x = 0;
		if(end_x >= win->_maxx)
			end_x = win->_maxx - 1;

		for(x = start_x; x <= end_x; x++) {
			int sx = win->_begx + x;
			chtype cell;
			unsigned char ch;
			attr_t cattr;

			if(sx < 0 || sx >= newscr->_maxx)
				continue;
			cell = win->_y[y][x];
			if(newscr->_y[sy] != NULL)
				newscr->_y[sy][sx] = cell;
			if(curscr != NULL && curscr->_y[sy] != NULL &&
			   curscr->_y[sy][sx] == cell)
				continue;

			_phys_move(sy, sx);
			cattr = cell & (A_ATTRIBUTES | A_COLOR);
			_apply_attrs(cattr);
			ch = (unsigned char) (cell & A_CHARTEXT);
			if(ch < 0x20)
				ch = ' ';
			putchar(ch);
			_phys_x = sx + 1;
			if(_phys_x >= COLS) {
				_phys_x = COLS - 1;
			}
			if(curscr != NULL && curscr->_y[sy] != NULL)
				curscr->_y[sy][sx] = cell;
		}

		win->_firstch[y] = -1;
		win->_lastch[y] = -1;
	}

	if(!(win->_flags & _WIN_LEAVEOK)) {
		int cy = win->_begy + win->_cury;
		int cx = win->_begx + win->_curx;
		if(cy >= 0 && cy < LINES && cx >= 0 && cx < COLS) {
			if(newscr != NULL) {
				newscr->_cury = cy;
				newscr->_curx = cx;
			}
			_phys_move(cy, cx);
		}
	}
	return OK;
}

int doupdate(void)
{
	fflush(stdout);
	return OK;
}

int wrefresh(WINDOW *win)
{
	if(win == NULL)
		return ERR;
	if(_ended) {
		_ended = FALSE;
		clearok(win, TRUE);
	}
	if(wnoutrefresh(win) != OK)
		return ERR;
	return doupdate();
}

int refresh(void)
{
	if(stdscr == NULL && initscr() == NULL)
		return ERR;
	return wrefresh(stdscr);
}

int redrawwin(WINDOW *win)
{
	if(win == NULL)
		return ERR;
	return wredrawln(win, 0, win->_maxy);
}

int wredrawln(WINDOW *win, int beg_line, int num_lines)
{
	int y;

	if(win == NULL || beg_line < 0 || num_lines <= 0)
		return ERR;
	for(y = beg_line; y < beg_line + num_lines && y < win->_maxy; y++) {
		win->_firstch[y] = 0;
		win->_lastch[y] = win->_maxx - 1;
		if(curscr != NULL && (win->_begy + y) >= 0 &&
		   (win->_begy + y) < curscr->_maxy &&
		   curscr->_y[win->_begy + y] != NULL) {
			int x;
			for(x = 0; x < win->_maxx; x++) {
				int sx = win->_begx + x;
				if(sx >= 0 && sx < curscr->_maxx)
					curscr->_y[win->_begy + y][sx] = 0;
			}
		}
	}
	return OK;
}

int clearok(WINDOW *win, bool bf)
{
	if(win == NULL)
		return ERR;
	if(bf)
		win->_flags |= _WIN_CLEAROK;
	else
		win->_flags &= ~_WIN_CLEAROK;
	return OK;
}

int idlok(WINDOW *win, bool bf)
{
	(void) win;
	(void) bf;
	return OK;
}

void idcok(WINDOW *win, bool bf)
{
	(void) win;
	(void) bf;
}

int immedok(WINDOW *win, bool bf)
{
	(void) win;
	(void) bf;
	return OK;
}

int leaveok(WINDOW *win, bool bf)
{
	if(win == NULL)
		return ERR;
	if(bf)
		win->_flags |= _WIN_LEAVEOK;
	else
		win->_flags &= ~_WIN_LEAVEOK;
	return OK;
}

int scrollok(WINDOW *win, bool bf)
{
	if(win == NULL)
		return ERR;
	if(bf)
		win->_flags |= _WIN_SCROLLOK;
	else
		win->_flags &= ~_WIN_SCROLLOK;
	return OK;
}

int setscrreg(int top, int bot)
{
	if(stdscr == NULL)
		return ERR;
	return wsetscrreg(stdscr, top, bot);
}

int wsetscrreg(WINDOW *win, int top, int bot)
{
	if(win == NULL || top < 0 || bot >= win->_maxy || top > bot)
		return ERR;
	win->_regtop = top;
	win->_regbottom = bot;
	return OK;
}

int scrl(int n)
{
	if(stdscr == NULL)
		return ERR;
	return wscrl(stdscr, n);
}

int wscrl(WINDOW *win, int n)
{
	int y, x;

	if(win == NULL || !(win->_flags & _WIN_SCROLLOK))
		return ERR;
	if(n == 0)
		return OK;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	if(n > 0) {
		for(y = win->_regtop; y <= win->_regbottom; y++) {
			int src_y = y + n;
			if(win->_y[y] == NULL)
				continue;
			if(src_y <= win->_regbottom && win->_y[src_y] != NULL) {
				memcpy(win->_y[y], win->_y[src_y],
				       sizeof(chtype) * (size_t) win->_maxx);
			} else {
				for(x = 0; x < win->_maxx; x++)
					win->_y[y][x] = win->_bkgd;
			}
			win->_firstch[y] = 0;
			win->_lastch[y] = win->_maxx - 1;
		}
	} else {
		int step = -n;
		for(y = win->_regbottom; y >= win->_regtop; y--) {
			int src_y = y - step;
			if(win->_y[y] == NULL)
				continue;
			if(src_y >= win->_regtop && win->_y[src_y] != NULL) {
				memcpy(win->_y[y], win->_y[src_y],
				       sizeof(chtype) * (size_t) win->_maxx);
			} else {
				for(x = 0; x < win->_maxx; x++)
					win->_y[y][x] = win->_bkgd;
			}
			win->_firstch[y] = 0;
			win->_lastch[y] = win->_maxx - 1;
		}
	}
	return OK;
}

int
prefresh(WINDOW *pad, int pminrow, int pmincol,
	 int sminrow, int smincol, int smaxrow, int smaxcol)
{
	if(pnoutrefresh(pad, pminrow, pmincol,
			sminrow, smincol, smaxrow, smaxcol) != OK)
		return ERR;
	return doupdate();
}

int
pnoutrefresh(WINDOW *pad, int pminrow, int pmincol,
	     int sminrow, int smincol, int smaxrow, int smaxcol)
{
	int r, c, h, w;

	if(pad == NULL || newscr == NULL)
		return ERR;
	if(pminrow < 0)
		pminrow = 0;
	if(pmincol < 0)
		pmincol = 0;
	if(sminrow < 0)
		sminrow = 0;
	if(smincol < 0)
		smincol = 0;
	if(smaxrow >= newscr->_maxy)
		smaxrow = newscr->_maxy - 1;
	if(smaxcol >= newscr->_maxx)
		smaxcol = newscr->_maxx - 1;
	if(sminrow > smaxrow || smincol > smaxcol)
		return ERR;

	h = smaxrow - sminrow + 1;
	w = smaxcol - smincol + 1;

	for(r = 0; r < h; r++) {
		int py = pminrow + r;
		int sy = sminrow + r;
		if(py >= pad->_maxy || pad->_y[py] == NULL)
			continue;
		for(c = 0; c < w; c++) {
			int px = pmincol + c;
			int sx = smincol + c;
			chtype cell;
			unsigned char ch;

			if(px >= pad->_maxx)
				break;
			cell = pad->_y[py][px];
			if(newscr->_y[sy] != NULL)
				newscr->_y[sy][sx] = cell;
			if(curscr != NULL && curscr->_y[sy] != NULL &&
			   curscr->_y[sy][sx] == cell)
				continue;
			_phys_move(sy, sx);
			_apply_attrs(cell & (A_ATTRIBUTES | A_COLOR));
			ch = (unsigned char) (cell & A_CHARTEXT);
			if(ch < 0x20)
				ch = ' ';
			putchar(ch);
			_phys_x = sx + 1;
			if(curscr != NULL && curscr->_y[sy] != NULL)
				curscr->_y[sy][sx] = cell;
		}
	}
	return OK;
}

int move(int y, int x)
{
	if(stdscr == NULL)
		return ERR;
	return wmove(stdscr, y, x);
}

int wmove(WINDOW *win, int y, int x)
{
	if(win == NULL || y < 0 || y >= win->_maxy || x < 0 || x >= win->_maxx)
		return ERR;
	win->_cury = y;
	win->_curx = x;
	return OK;
}

int getyx(const WINDOW *win, int *y, int *x)
{
	if(win == NULL)
		return ERR;
	if(y)
		*y = win->_cury;
	if(x)
		*x = win->_curx;
	return OK;
}

int getparyx(const WINDOW *win, int *y, int *x)
{
	if(win == NULL)
		return ERR;
	if(y)
		*y = (win->_flags & _WIN_SUBWIN) ? win->_pary : -1;
	if(x)
		*x = (win->_flags & _WIN_SUBWIN) ? win->_parx : -1;
	return OK;
}

int getbegyx(const WINDOW *win, int *y, int *x)
{
	if(win == NULL)
		return ERR;
	if(y)
		*y = win->_begy;
	if(x)
		*x = win->_begx;
	return OK;
}

int getmaxyx(const WINDOW *win, int *y, int *x)
{
	if(win == NULL)
		return ERR;
	if(y)
		*y = win->_maxy;
	if(x)
		*x = win->_maxx;
	return OK;
}

int werase(WINDOW *win)
{
	int y, x;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	for(y = 0; y < win->_maxy; y++) {
		if(win->_y[y] == NULL)
			continue;
		for(x = 0; x < win->_maxx; x++)
			win->_y[y][x] = win->_bkgd;
		win->_firstch[y] = 0;
		win->_lastch[y] = win->_maxx - 1;
	}
	win->_cury = 0;
	win->_curx = 0;
	return OK;
}

int erase(void)
{
	if(stdscr == NULL)
		return ERR;
	return werase(stdscr);
}

int wclear(WINDOW *win)
{
	if(win == NULL)
		return ERR;
	if(werase(win) != OK)
		return ERR;
	clearok(win, TRUE);
	return OK;
}

int clear(void)
{
	if(stdscr == NULL)
		return ERR;
	return wclear(stdscr);
}

int wclrtoeol(WINDOW *win)
{
	int x;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);
	if(win->_y[win->_cury] == NULL)
		return ERR;

	for(x = win->_curx; x < win->_maxx; x++)
		win->_y[win->_cury][x] = win->_bkgd;
	_mark_row_dirty(win, win->_cury, win->_curx);
	_mark_row_dirty(win, win->_cury, win->_maxx - 1);
	return OK;
}

int clrtoeol(void)
{
	if(stdscr == NULL)
		return ERR;
	return wclrtoeol(stdscr);
}

int wclrtobot(WINDOW *win)
{
	int y, x;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	if(wclrtoeol(win) != OK)
		return ERR;
	for(y = win->_cury + 1; y < win->_maxy; y++) {
		if(win->_y[y] == NULL)
			continue;
		for(x = 0; x < win->_maxx; x++)
			win->_y[y][x] = win->_bkgd;
		win->_firstch[y] = 0;
		win->_lastch[y] = win->_maxx - 1;
	}
	return OK;
}

int clrtobot(void)
{
	if(stdscr == NULL)
		return ERR;
	return wclrtobot(stdscr);
}

static chtype _compose_cell(WINDOW *win, chtype ch)
{
	unsigned char c = (unsigned char) (ch & A_CHARTEXT);
	attr_t a =
	    (ch & (A_ATTRIBUTES | A_COLOR)) | win->_attrs | (win->
							     _bkgd &
							     (A_ATTRIBUTES |
							      A_COLOR));
	return ((chtype) c) | (a & (A_ATTRIBUTES | A_COLOR));
}

int waddch(WINDOW *win, const chtype ch)
{
	unsigned char c;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	c = (unsigned char) (ch & A_CHARTEXT);
	if(c == '\n') {
		wclrtoeol(win);
		win->_curx = 0;
		if(win->_cury >= win->_regbottom) {
			if(win->_flags & _WIN_SCROLLOK)
				wscrl(win, 1);
			else
				win->_cury = win->_regbottom;
		} else {
			win->_cury++;
		}
		return OK;
	}
	if(c == '\r') {
		win->_curx = 0;
		return OK;
	}
	if(c == '\b') {
		if(win->_curx > 0)
			win->_curx--;
		return OK;
	}
	if(c == '\t') {
		int next_tab = ((win->_curx / TABSIZE) + 1) * TABSIZE;
		while(win->_curx < next_tab && win->_curx < win->_maxx) {
			if(waddch
			   (win,
			    (chtype) ' ' | (ch & (A_ATTRIBUTES | A_COLOR))) !=
			   OK)
				return ERR;
		}
		return OK;
	}

	if(win->_cury >= 0 && win->_cury < win->_maxy &&
	   win->_curx >= 0 && win->_curx < win->_maxx &&
	   win->_y[win->_cury] != NULL) {
		win->_y[win->_cury][win->_curx] = _compose_cell(win, ch);
		_mark_row_dirty(win, win->_cury, win->_curx);
	}

	win->_curx++;
	if(win->_curx >= win->_maxx) {
		win->_curx = 0;
		if(win->_cury >= win->_regbottom) {
			if(win->_flags & _WIN_SCROLLOK)
				wscrl(win, 1);
			else
				win->_cury = win->_regbottom;
		} else {
			win->_cury++;
		}
	}
	return OK;
}

int addch(const chtype ch)
{
	if(stdscr == NULL)
		return ERR;
	return waddch(stdscr, ch);
}

int mvaddch(int y, int x, const chtype ch)
{
	if(move(y, x) != OK)
		return ERR;
	return addch(ch);
}

int mvwaddch(WINDOW *win, int y, int x, const chtype ch)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return waddch(win, ch);
}

int wechochar(WINDOW *win, const chtype ch)
{
	if(waddch(win, ch) != OK)
		return ERR;
	return wrefresh(win);
}

int echochar(const chtype ch)
{
	if(stdscr == NULL)
		return ERR;
	return wechochar(stdscr, ch);
}

int waddnstr(WINDOW *win, const char *str, int n)
{
	int i = 0;

	if(win == NULL || str == NULL)
		return ERR;
	while(*str != '\0' && (n < 0 || i < n)) {
		if(waddch(win, (unsigned char) *str) != OK)
			return ERR;
		str++;
		i++;
	}
	return OK;
}

int waddstr(WINDOW *win, const char *str)
{
	return waddnstr(win, str, -1);
}

int addstr(const char *str)
{
	if(stdscr == NULL)
		return ERR;
	return waddstr(stdscr, str);
}

int addnstr(const char *str, int n)
{
	if(stdscr == NULL)
		return ERR;
	return waddnstr(stdscr, str, n);
}

int mvaddstr(int y, int x, const char *str)
{
	if(move(y, x) != OK)
		return ERR;
	return addstr(str);
}

int mvwaddstr(WINDOW *win, int y, int x, const char *str)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return waddstr(win, str);
}

int mvaddnstr(int y, int x, const char *str, int n)
{
	if(move(y, x) != OK)
		return ERR;
	return addnstr(str, n);
}

int mvwaddnstr(WINDOW *win, int y, int x, const char *str, int n)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return waddnstr(win, str, n);
}

int winsch(WINDOW *win, chtype ch)
{
	int x;
	chtype *row;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);
	row = win->_y[win->_cury];
	if(row == NULL)
		return ERR;

	for(x = win->_maxx - 1; x > win->_curx; x--)
		row[x] = row[x - 1];
	row[win->_curx] = _compose_cell(win, ch);
	_mark_row_dirty(win, win->_cury, win->_curx);
	_mark_row_dirty(win, win->_cury, win->_maxx - 1);
	return OK;
}

int insch(chtype ch)
{
	if(stdscr == NULL)
		return ERR;
	return winsch(stdscr, ch);
}

int mvinsch(int y, int x, chtype ch)
{
	if(move(y, x) != OK)
		return ERR;
	return insch(ch);
}

int mvwinsch(WINDOW *win, int y, int x, chtype ch)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return winsch(win, ch);
}

int winsstr(WINDOW *win, const char *str)
{
	size_t len, i;

	if(win == NULL || str == NULL)
		return ERR;
	len = strlen(str);
	for(i = len; i > 0; i--) {
		if(winsch(win, (unsigned char) str[i - 1]) != OK)
			return ERR;
	}
	return OK;
}

int insstr(const char *str)
{
	if(stdscr == NULL)
		return ERR;
	return winsstr(stdscr, str);
}

int wdelch(WINDOW *win)
{
	int x;
	chtype *row;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);
	row = win->_y[win->_cury];
	if(row == NULL)
		return ERR;

	for(x = win->_curx; x < win->_maxx - 1; x++)
		row[x] = row[x + 1];
	row[win->_maxx - 1] = win->_bkgd;
	_mark_row_dirty(win, win->_cury, win->_curx);
	_mark_row_dirty(win, win->_cury, win->_maxx - 1);
	return OK;
}

int delch(void)
{
	if(stdscr == NULL)
		return ERR;
	return wdelch(stdscr);
}

int mvdelch(int y, int x)
{
	if(move(y, x) != OK)
		return ERR;
	return delch();
}

int mvwdelch(WINDOW *win, int y, int x)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return wdelch(win);
}

int winsertln(WINDOW *win)
{
	int y, x;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	for(y = win->_maxy - 1; y > win->_cury; y--) {
		if(win->_y[y] != NULL && win->_y[y - 1] != NULL) {
			memcpy(win->_y[y], win->_y[y - 1],
			       sizeof(chtype) * (size_t) win->_maxx);
			win->_firstch[y] = 0;
			win->_lastch[y] = win->_maxx - 1;
		}
	}
	if(win->_y[win->_cury] != NULL) {
		for(x = 0; x < win->_maxx; x++)
			win->_y[win->_cury][x] = win->_bkgd;
		win->_firstch[win->_cury] = 0;
		win->_lastch[win->_cury] = win->_maxx - 1;
	}
	return OK;
}

int insertln(void)
{
	if(stdscr == NULL)
		return ERR;
	return winsertln(stdscr);
}

int wdeleteln(WINDOW *win)
{
	int y, x;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	for(y = win->_cury; y < win->_maxy - 1; y++) {
		if(win->_y[y] != NULL && win->_y[y + 1] != NULL) {
			memcpy(win->_y[y], win->_y[y + 1],
			       sizeof(chtype) * (size_t) win->_maxx);
			win->_firstch[y] = 0;
			win->_lastch[y] = win->_maxx - 1;
		}
	}
	y = win->_maxy - 1;
	if(win->_y[y] != NULL) {
		for(x = 0; x < win->_maxx; x++)
			win->_y[y][x] = win->_bkgd;
		win->_firstch[y] = 0;
		win->_lastch[y] = win->_maxx - 1;
	}
	return OK;
}

int deleteln(void)
{
	if(stdscr == NULL)
		return ERR;
	return wdeleteln(stdscr);
}

int vw_printw(WINDOW *win, const char *fmt, va_list ap)
{
	char buf[1024];

	if(win == NULL || fmt == NULL)
		return ERR;
	vsnprintf(buf, sizeof(buf), fmt, ap);
	return waddstr(win, buf);
}

int vwprintw(WINDOW *win, const char *fmt, va_list ap)
{
	return vw_printw(win, fmt, ap);
}

int wprintw(WINDOW *win, const char *fmt, ...)
{
	va_list ap;
	int rc;

	va_start(ap, fmt);
	rc = vw_printw(win, fmt, ap);
	va_end(ap);
	return rc;
}

int printw(const char *fmt, ...)
{
	va_list ap;
	int rc;

	if(stdscr == NULL)
		return ERR;
	va_start(ap, fmt);
	rc = vw_printw(stdscr, fmt, ap);
	va_end(ap);
	return rc;
}

int mvprintw(int y, int x, const char *fmt, ...)
{
	va_list ap;
	int rc;

	if(move(y, x) != OK)
		return ERR;
	va_start(ap, fmt);
	rc = vw_printw(stdscr, fmt, ap);
	va_end(ap);
	return rc;
}

int mvwprintw(WINDOW *win, int y, int x, const char *fmt, ...)
{
	va_list ap;
	int rc;

	if(wmove(win, y, x) != OK)
		return ERR;
	va_start(ap, fmt);
	rc = vw_printw(win, fmt, ap);
	va_end(ap);
	return rc;
}

int wattroff(WINDOW *win, attr_t attrs)
{
	if(win == NULL)
		return ERR;
	win->_attrs &= ~(attrs & (A_ATTRIBUTES | A_COLOR));
	return OK;
}

int attroff(attr_t attrs)
{
	if(stdscr == NULL)
		return ERR;
	return wattroff(stdscr, attrs);
}

int wattron(WINDOW *win, attr_t attrs)
{
	if(win == NULL)
		return ERR;
	win->_attrs |= (attrs & (A_ATTRIBUTES | A_COLOR));
	return OK;
}

int attron(attr_t attrs)
{
	if(stdscr == NULL)
		return ERR;
	return wattron(stdscr, attrs);
}

int wattrset(WINDOW *win, attr_t attrs)
{
	if(win == NULL)
		return ERR;
	win->_attrs = attrs & (A_ATTRIBUTES | A_COLOR);
	return OK;
}

int attrset(attr_t attrs)
{
	if(stdscr == NULL)
		return ERR;
	return wattrset(stdscr, attrs);
}

attr_t getattrs(const WINDOW *win)
{
	if(win == NULL)
		return A_NORMAL;
	return win->_attrs;
}

int wstandout(WINDOW *win)
{
	return wattron(win, A_STANDOUT);
}

int standout(void)
{
	if(stdscr == NULL)
		return ERR;
	return wstandout(stdscr);
}

int wstandend(WINDOW *win)
{
	return wattrset(win, A_NORMAL);
}

int standend(void)
{
	if(stdscr == NULL)
		return ERR;
	return wstandend(stdscr);
}

void wbkgdset(WINDOW *win, chtype ch)
{
	if(win == NULL)
		return;
	if((ch & A_CHARTEXT) == 0)
		ch |= ' ';
	win->_bkgd = ch;
}

void bkgdset(chtype ch)
{
	if(stdscr != NULL)
		wbkgdset(stdscr, ch);
}

int wbkgd(WINDOW *win, chtype ch)
{
	int y, x;

	if(win == NULL)
		return ERR;
	wbkgdset(win, ch);
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	for(y = 0; y < win->_maxy; y++) {
		if(win->_y[y] == NULL)
			continue;
		for(x = 0; x < win->_maxx; x++) {
			unsigned char c =
			    (unsigned char) (win->_y[y][x] & A_CHARTEXT);
			if(c == ' ')
				c = (unsigned char) (win->_bkgd & A_CHARTEXT);
			win->_y[y][x] = (chtype) c |
			    (win->_bkgd & (A_ATTRIBUTES | A_COLOR));
		}
		win->_firstch[y] = 0;
		win->_lastch[y] = win->_maxx - 1;
	}
	return OK;
}

int bkgd(chtype ch)
{
	if(stdscr == NULL)
		return ERR;
	return wbkgd(stdscr, ch);
}

chtype getbkgd(const WINDOW *win)
{
	if(win == NULL)
		return ' ';
	return win->_bkgd;
}

bool has_colors(void)
{
	return TRUE;
}

bool can_change_color(void)
{
	return FALSE;
}

int start_color(void)
{
	_colors_started = TRUE;
	return OK;
}

int init_pair(short pair, short fg, short bg)
{
	if(!_colors_started || pair <= 0 || pair >= MAX_COLOR_PAIRS)
		return ERR;
	_pairs[pair].fg = fg;
	_pairs[pair].bg = bg;
	return OK;
}

int pair_content(short pair, short *fg, short *bg)
{
	if(pair < 0 || pair >= MAX_COLOR_PAIRS)
		return ERR;
	if(fg)
		*fg = _pairs[pair].fg;
	if(bg)
		*bg = _pairs[pair].bg;
	return OK;
}

int init_color(short color, short r, short g, short b)
{
	(void) color;
	(void) r;
	(void) g;
	(void) b;
	return ERR;
}

int color_content(short color, short *r, short *g, short *b)
{
	if(color < 0 || color >= MAX_COLORS)
		return ERR;
	if(r)
		*r = 0;
	if(g)
		*g = 0;
	if(b)
		*b = 0;
	return OK;
}

int
wborder(WINDOW *win, chtype ls, chtype rs, chtype ts, chtype bs,
	chtype tl, chtype tr, chtype bl, chtype br)
{
	int y, x, maxy, maxx;

	if(win == NULL)
		return ERR;
	if(win->_flags & _WIN_SUBWIN)
		_sync_subwin_rows(win);

	maxy = win->_maxy;
	maxx = win->_maxx;
	if(maxy < 2 || maxx < 2)
		return ERR;

	if(!ls)
		ls = ACS_VLINE;
	if(!rs)
		rs = ACS_VLINE;
	if(!ts)
		ts = ACS_HLINE;
	if(!bs)
		bs = ACS_HLINE;
	if(!tl)
		tl = ACS_ULCORNER;
	if(!tr)
		tr = ACS_URCORNER;
	if(!bl)
		bl = ACS_LLCORNER;
	if(!br)
		br = ACS_LRCORNER;

	for(x = 1; x < maxx - 1; x++) {
		mvwaddch(win, 0, x, ts);
		mvwaddch(win, maxy - 1, x, bs);
	}
	for(y = 1; y < maxy - 1; y++) {
		mvwaddch(win, y, 0, ls);
		mvwaddch(win, y, maxx - 1, rs);
	}
	mvwaddch(win, 0, 0, tl);
	mvwaddch(win, 0, maxx - 1, tr);
	mvwaddch(win, maxy - 1, 0, bl);
	mvwaddch(win, maxy - 1, maxx - 1, br);
	return OK;
}

int
border(chtype ls, chtype rs, chtype ts, chtype bs,
       chtype tl, chtype tr, chtype bl, chtype br)
{
	if(stdscr == NULL)
		return ERR;
	return wborder(stdscr, ls, rs, ts, bs, tl, tr, bl, br);
}

int box(WINDOW *win, chtype verch, chtype horch)
{
	return wborder(win, verch, verch, horch, horch, 0, 0, 0, 0);
}

int whline(WINDOW *win, chtype ch, int n)
{
	int i, sy, sx;

	if(win == NULL || n <= 0)
		return ERR;
	if(!ch)
		ch = ACS_HLINE;
	sy = win->_cury;
	sx = win->_curx;
	for(i = 0; i < n && (sx + i) < win->_maxx; i++)
		mvwaddch(win, sy, sx + i, ch);
	wmove(win, sy, sx);
	return OK;
}

int hline(chtype ch, int n)
{
	if(stdscr == NULL)
		return ERR;
	return whline(stdscr, ch, n);
}

int mvwhline(WINDOW *win, int y, int x, chtype ch, int n)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return whline(win, ch, n);
}

int mvhline(int y, int x, chtype ch, int n)
{
	if(stdscr == NULL)
		return ERR;
	return mvwhline(stdscr, y, x, ch, n);
}

int wvline(WINDOW *win, chtype ch, int n)
{
	int i, sy, sx;

	if(win == NULL || n <= 0)
		return ERR;
	if(!ch)
		ch = ACS_VLINE;
	sy = win->_cury;
	sx = win->_curx;
	for(i = 0; i < n && (sy + i) < win->_maxy; i++)
		mvwaddch(win, sy + i, sx, ch);
	wmove(win, sy, sx);
	return OK;
}

int vline(chtype ch, int n)
{
	if(stdscr == NULL)
		return ERR;
	return wvline(stdscr, ch, n);
}

int mvwvline(WINDOW *win, int y, int x, chtype ch, int n)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return wvline(win, ch, n);
}

int mvvline(int y, int x, chtype ch, int n)
{
	if(stdscr == NULL)
		return ERR;
	return mvwvline(stdscr, y, x, ch, n);
}

int ungetch(int ch)
{
	if(_unget_len >= UNGET_MAX)
		return ERR;
	_unget_buf[_unget_len++] = ch;
	return OK;
}

static int _read_byte(WINDOW *win)
{
	unsigned char c;
	ssize_t n;

	if(_unget_len > 0)
		return _unget_buf[--_unget_len];

	n = read(0, &c, 1);
	if(n <= 0)
		return ERR;
	if(c == '\r' && _nl_mode)
		c = '\n';
	return (int) c;
}

int wgetch(WINDOW *win)
{
	int c;

	if(win == NULL)
		return ERR;
	if(!(win->_flags & _WIN_LEAVEOK))
		_phys_move(win->_begy + win->_cury, win->_begx + win->_curx);
	fflush(stdout);

	c = _read_byte(win);
	if(c == ERR)
		return ERR;

	if(c == 033 && (win->_flags & _WIN_KEYPAD)) {
		int c1 = _read_byte(win);
		if(c1 == '[' || c1 == 'O') {
			int c2 = _read_byte(win);
			switch (c2) {
			case 'A':
				return KEY_UP;
			case 'B':
				return KEY_DOWN;
			case 'C':
				return KEY_RIGHT;
			case 'D':
				return KEY_LEFT;
			case 'H':
				return KEY_HOME;
			case 'F':
				return KEY_END;
			default:
				if(c2 != ERR)
					ungetch(c2);
				ungetch(c1);
				break;
			}
		} else if(c1 != ERR) {
			ungetch(c1);
		}
	}

	if(_echo_mode && c >= 0 && c < 256 &&
	   (isprint((unsigned char) c) || c == '\n' || c == '\r'
	    || c == '\b')) {
		waddch(win, (unsigned char) c);
		wrefresh(win);
	}
	return c;
}

int getch(void)
{
	if(stdscr == NULL && initscr() == NULL)
		return ERR;
	return wgetch(stdscr);
}

int mvgetch(int y, int x)
{
	if(move(y, x) != OK)
		return ERR;
	return getch();
}

int mvwgetch(WINDOW *win, int y, int x)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return wgetch(win);
}

int wgetnstr(WINDOW *win, char *str, int n)
{
	int i = 0;

	if(win == NULL || str == NULL)
		return ERR;
	while(n < 0 || i < n) {
		int c = wgetch(win);
		if(c == ERR)
			break;
		if(c == '\n' || c == '\r')
			break;
		if(c == '\b' || c == 127) {
			if(i > 0)
				i--;
			continue;
		}
		str[i++] = (char) c;
	}
	str[i] = '\0';
	return OK;
}

int wgetstr(WINDOW *win, char *str)
{
	return wgetnstr(win, str, -1);
}

int getstr(char *str)
{
	if(stdscr == NULL)
		return ERR;
	return wgetstr(stdscr, str);
}

int mvgetstr(int y, int x, char *str)
{
	if(move(y, x) != OK)
		return ERR;
	return getstr(str);
}

int mvwgetstr(WINDOW *win, int y, int x, char *str)
{
	if(wmove(win, y, x) != OK)
		return ERR;
	return wgetstr(win, str);
}

int beep(void)
{
	putchar('\a');
	fflush(stdout);
	return OK;
}

int flash(void)
{
	_emit_str("\033[?5h");
	fflush(stdout);
	_emit_str("\033[?5l");
	fflush(stdout);
	return OK;
}

int napms(int ms)
{
	volatile unsigned long i;
	if(ms <= 0)
		return OK;
	for(i = 0; i < (unsigned long) ms * 20000UL; i++);
	return OK;
}

char *keyname(int c)
{
	static char buf[16];

	switch (c) {
	case KEY_UP:
		return "KEY_UP";
	case KEY_DOWN:
		return "KEY_DOWN";
	case KEY_LEFT:
		return "KEY_LEFT";
	case KEY_RIGHT:
		return "KEY_RIGHT";
	case KEY_HOME:
		return "KEY_HOME";
	case KEY_END:
		return "KEY_END";
	case KEY_BACKSPACE:
		return "KEY_BACKSPACE";
	case KEY_DC:
		return "KEY_DC";
	case KEY_IC:
		return "KEY_IC";
	case KEY_NPAGE:
		return "KEY_NPAGE";
	case KEY_PPAGE:
		return "KEY_PPAGE";
	default:
		if(c >= 0 && c < 32) {
			buf[0] = '^';
			buf[1] = (char) ('A' + c - 1);
			buf[2] = '\0';
			return buf;
		}
		if(c >= 32 && c < 127) {
			buf[0] = (char) c;
			buf[1] = '\0';
			return buf;
		}
		snprintf(buf, sizeof(buf), "KEY_%d", c);
		return buf;
	}
}

int erasechar(void)
{
	return '\b';
}

int killchar(void)
{
	return 21;		/* Ctrl-U */
}

void use_env(bool f)
{
	_use_env = f;
}
