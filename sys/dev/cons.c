//
// Console input and output, to the uart.
// Reads are line at a time.
// Implements special input characters:
//   newline    -- end of line
//   control-h  -- backspace
//   control-u  -- kill line
//   control-d  -- end of file
//   control-c  -- SIGINT
//   control-\  -- SIGQUIT
//   control-z  -- SIGTSTP
//   control-t  -- SIGINFO status + signal
//   control-p  -- print process list
//

#include <stdarg.h>

#include <sys/types.h>
#include <sys/param.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/fs.h>
#include <sys/file.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <sys/proc.h>
#include <sys/signal.h>
#include <sys/ioctl.h>
#include <sys/systm.h>

#define BACKSPACE 0x100       // erase the last output character
#define C(x)      ((x) - '@') // Control-x

extern int psignal(int pid, int signo);
extern void siginfo_status(void);
extern void sig_broadcast_user(int signo);

//
// send one character to the uart, but don't use
// interrupts or sleep(). safe to be called from
// interrupts, e.g. by printk and to echo input
// characters.
//
void
consputc(int c)
{
  if (c == BACKSPACE) {
    // if the user typed backspace, overwrite with a space.
    uartputc_sync('\b');
    uartputc_sync(' ');
    uartputc_sync('\b');
  } else {
    uartputc_sync(c);
  }
}

struct {
  struct spinlock lock;

  // input circular buffer
#define INPUT_BUF_SIZE 128
  char buf[INPUT_BUF_SIZE];
  uint r; // Read index
  uint w; // Write index
  uint e; // Edit index

  int pgrp;
  int nonblock;
  struct winsize ws;
} cons;

//
// user write() system calls to the console go here.
// uses sleep() and UART interrupts.
//
int
consolewrite(int user_src, uint64 src, int n)
{
  char buf[32]; // move batches from user space to uart.
  int i = 0;

  while (i < n) {
    int nn = sizeof(buf);
    if (nn > n - i)
      nn = n - i;
    if (either_copyin(buf, user_src, src + i, nn) == -1)
      break;
    uartwrite(buf, nn);
    i += nn;
  }

  return i;
}

//
// user read()s from the console go here.
// copy (up to) a whole input line to dst.
// user_dst indicates whether dst is a user
// or kernel address.
//
int
consoleread(int user_dst, uint64 dst, int n)
{
  uint target;
  int c;
  char cbuf;

  target = n;
  acquire(&cons.lock);
  while (n > 0) {
    // wait until interrupt handler has put some
    // input into cons.buffer.
    while (cons.r == cons.w) {
      if (cons.nonblock) {
        release(&cons.lock);
        return (target - n > 0) ? (int)(target - n) : -1;
      }
      if (killed(myproc())) {
        release(&cons.lock);
        return -1;
      }
      sleep_prepare(&cons.r);
      release(&cons.lock);
      sleep();
      acquire(&cons.lock);
    }

    c = cons.buf[cons.r++ % INPUT_BUF_SIZE];

    if (c == C('D')) { // end-of-file
      if (n < target) {
        // Save ^D for next time, to make sure
        // caller gets a 0-byte result.
        cons.r--;
      }
      break;
    }

    // copy the input byte to the user-space buffer.
    cbuf = c;
    if (either_copyout(user_dst, dst, &cbuf, 1) == -1)
      break;

    dst++;
    --n;

    if (c == '\n') {
      // a whole line has arrived, return to
      // the user-level read().
      break;
    }
  }
  release(&cons.lock);

  return target - n;
}

int
consoleioctl(unsigned long req, uint64 arg, int user_src)
{
  struct proc *p = myproc();
  int val;

  switch (req) {
  case TIOCGWINSZ: {
    struct winsize out_ws;
    if (arg == 0)
      return -1;
    acquire(&cons.lock);
    out_ws = cons.ws;
    release(&cons.lock);
    return either_copyout(user_src, arg, (char *)&out_ws, sizeof(out_ws));
  }
  case TIOCSWINSZ: {
    struct winsize in_ws;
    if (arg == 0)
      return -1;
    if (either_copyin((char *)&in_ws, user_src, arg, sizeof(in_ws)) < 0)
      return -1;
    acquire(&cons.lock);
    cons.ws = in_ws;
    release(&cons.lock);
    return 0;
  }
  case TIOCGPGRP: {
    int out_pgrp;
    if (arg == 0)
      return -1;
    acquire(&cons.lock);
    out_pgrp = cons.pgrp;
    release(&cons.lock);
    return either_copyout(user_src, arg, (char *)&out_pgrp, sizeof(out_pgrp));
  }
  case TIOCSPGRP: {
    int in_pgrp;
    if (arg == 0)
      return -1;
    if (either_copyin((char *)&in_pgrp, user_src, arg, sizeof(in_pgrp)) < 0)
      return -1;
    if (in_pgrp <= 0)
      return -1;
    acquire(&cons.lock);
    cons.pgrp = in_pgrp;
    release(&cons.lock);
    return 0;
  }
  case TIOCSCTTY: {
    acquire(&cons.lock);
    if (p)
      cons.pgrp = p->pgid ? p->pgid : p->pid;
    release(&cons.lock);
    return 0;
  }
  case TIOCNOTTY: {
    acquire(&cons.lock);
    cons.pgrp = 1;
    release(&cons.lock);
    return 0;
  }
  case FIONBIO: {
    if (arg == 0)
      return -1;
    if (either_copyin((char *)&val, user_src, arg, sizeof(val)) < 0)
      return -1;
    acquire(&cons.lock);
    cons.nonblock = (val != 0) ? 1 : 0;
    release(&cons.lock);
    return 0;
  }
  case FIONREAD: {
    int avail;
    if (arg == 0)
      return -1;
    acquire(&cons.lock);
    avail = (int)(cons.e - cons.r);
    if (avail < 0)
      avail = 0;
    release(&cons.lock);
    return either_copyout(user_src, arg, (char *)&avail, sizeof(avail));
  }
  case TIOCGETA:
  case TIOCSETA:
  case TIOCSETAW:
  case TIOCSETAF:
  case TIOCEXCL:
  case TIOCNXCL:
    return 0;
  default:
    return -1;
  }
}

//
// the console input interrupt handler.
// uartintr() calls this for each input character.
// do erase/kill processing, append to cons.buf,
// wake up consoleread() if a whole line has arrived.
//
void
consoleintr(int c)
{
  acquire(&cons.lock);

  switch (c) {
  case C('P'): // Print process list.
    procdump();
    break;
  case C('T'): // VSTATUS / SIGINFO.
    siginfo_status();
    sig_broadcast_user(SIGINFO);
    break;
  case C('C'): // Interrupt.
    consputc('^');
    consputc('C');
    consputc('\n');
    sig_broadcast_user(SIGINT);
    break;
  case C('\\'): // Quit (0x1c).
    consputc('^');
    consputc('\\');
    consputc('\n');
    sig_broadcast_user(SIGQUIT);
    break;
  case C('Z'): // Suspend from tty.
    consputc('^');
    consputc('Z');
    consputc('\n');
    sig_broadcast_user(SIGTSTP);
    break;
  case C('U'): // Kill line.
    while (cons.e != cons.w &&
           cons.buf[(cons.e - 1) % INPUT_BUF_SIZE] != '\n') {
      cons.e--;
      consputc(BACKSPACE);
    }
    break;
  case C('H'): // Backspace
  case '\x7f': // Delete key
    if (cons.e != cons.w) {
      cons.e--;
      consputc(BACKSPACE);
    }
    break;
  default:
    if (c != 0 && cons.e - cons.r < INPUT_BUF_SIZE) {
      c = (c == '\r') ? '\n' : c;

      // echo back to the user.
      consputc(c);

      // store for consumption by consoleread().
      cons.buf[cons.e++ % INPUT_BUF_SIZE] = c;

      if (c == '\n' || c == C('D') || cons.e - cons.r == INPUT_BUF_SIZE) {
        // wake up consoleread() if a whole line (or end-of-file)
        // has arrived.
        cons.w = cons.e;
        wakeup(&cons.r);
      }
    }
    break;
  }

  release(&cons.lock);
}

void
consoleinit(void)
{
  initlock(&cons.lock, "cons");
  cons.pgrp = 1;
  cons.nonblock = 0;
  cons.ws.ws_row = 24;
  cons.ws.ws_col = 80;
  cons.ws.ws_xpixel = 0;
  cons.ws.ws_ypixel = 0;

  uartinit();

  // connect read and write system calls
  // to consoleread and consolewrite.
  devsw[CONSOLE].read = consoleread;
  devsw[CONSOLE].write = consolewrite;
}
