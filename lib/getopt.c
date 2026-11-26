/*
 * BSD-style getopt implementation for xv6 userland.
 */

#include <sys/types.h>
#include <stdio.h>
#include <string.h>
#include <getopt.h>
#include <unistd.h>

int opterr = 1;
int optind = 1;
int optopt = 0;
int optreset = 0;
char *optarg = 0;

static const char *place = "";

#define	BADCH	'?'
#define	BADARG	':'
#define	EMSG	""

int getopt(int argc, char *const argv[], const char *optstring)
{
	const char *oli;

	if(optreset != 0) {
		optreset = 0;
		optind = 1;
		place = EMSG;
	}

	if(optstring == 0)
		return (-1);

	if(*place == '\0') {
		if(optind >= argc) {
			place = EMSG;
			return (-1);
		}
		place = argv[optind];
		if(place[0] != '-' || place[1] == '\0') {
			place = EMSG;
			return (-1);
		}
		if(place[1] == '-' && place[2] == '\0') {
			optind++;
			place = EMSG;
			return (-1);
		}
		place++;
	}

	optopt = (int) (unsigned char) *place++;
	if(optopt == ':' || (oli = strchr(optstring, optopt)) == 0) {
		if(optopt == '-')
			return (-1);
		if(*place == '\0')
			optind++;
		if(opterr != 0 && *optstring != ':')
			fprintf(stderr, "%s: illegal option -- %c\n",
				argv[0], optopt);
		return (BADCH);
	}

	oli++;
	if(*oli != ':') {
		optarg = 0;
		if(*place == '\0')
			optind++;
	} else {
		if(*place != '\0') {
			optarg = (char *) place;
		} else if(optind + 1 < argc) {
			optarg = argv[++optind];
		} else {
			place = EMSG;
			optind++;
			if(*optstring == ':')
				return (BADARG);
			if(opterr != 0)
				fprintf(stderr,
					"%s: option requires an argument -- %c\n",
					argv[0], optopt);
			return (BADCH);
		}
		place = EMSG;
		optind++;
	}

	return (optopt);
}
