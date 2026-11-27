#ifndef _PMAX_H_
#define _PMAX_H_

/*
 * Generic MIPS64 (-march=mips64r2 -mabi=64 -EB) configuration for arch/pmax.
 */
#ifndef KERNBASE
#define KERNBASE                0xffffffff80100000ULL
#endif


#ifndef PHYSTOP
#define PHYSTOP                 0xffffffff88000000ULL
#endif

#ifndef PMAX_CONS_BASE
#define PMAX_CONS_BASE          0xffffffffbf000900ULL
#endif


#ifndef PMAX_CONS_STRIDE
#define PMAX_CONS_STRIDE        1U
#endif

#ifndef PMAX_TIMER_HZ
#define PMAX_TIMER_HZ           100000000ULL
#endif

#ifndef PMAX_TICK_HZ

#define PMAX_TICK_HZ            100ULL
#endif

#ifndef PMAX_MAX_CPUS
#define PMAX_MAX_CPUS           4
#endif


#ifndef STACKSIZE
#define STACKSIZE               4096
#endif

#ifndef TRAPFRAME
#define TRAPFRAME               0xfffffffffffff000ULL
#endif

#ifndef TRAMPOLINE
#define TRAMPOLINE              0xfffffffffffff000ULL
#endif

#endif /* !_PMAX_H_ */
