#ifndef _GETOPT_H_
#define _GETOPT_H_

extern char *optarg;
extern int opterr;
extern int optind;
extern int optopt;
extern int optreset;

int getopt(int argc, char *const argv[], const char *optstring);

#endif				/* _GETOPT_H_ */
