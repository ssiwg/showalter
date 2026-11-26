#include <sys/resource.h>
#include <unistd.h>

static struct rlimit proc_rlim[RLIM_NLIMITS];
static int rlim_inited = 0;

static void ensure_rlim(void)
{
	int i;

	if(rlim_inited)
		return;
	for(i = 0; i < RLIM_NLIMITS; i++) {
		proc_rlim[i].rlim_cur = RLIM_INFINITY;
		proc_rlim[i].rlim_max = RLIM_INFINITY;
	}
	rlim_inited = 1;
}

int getrlimit(int resource, struct rlimit *rlp)
{
	ensure_rlim();
	if(!rlp || resource < 0 || resource >= RLIM_NLIMITS)
		return -1;
	*rlp = proc_rlim[resource];
	return 0;
}

int setrlimit(int resource, const struct rlimit *rlp)
{
	ensure_rlim();
	if(!rlp || resource < 0 || resource >= RLIM_NLIMITS)
		return -1;
	if(rlp->rlim_cur > rlp->rlim_max ||
	   rlp->rlim_max > proc_rlim[resource].rlim_max)
		return -1;
	proc_rlim[resource] = *rlp;
	return 0;
}

int getrusage(int who, struct rusage *rusage)
{
	(void) who;
	if(!rusage)
		return -1;
	memset(rusage, 0, sizeof(*rusage));
	return 0;
}
