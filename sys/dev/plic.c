#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/defs.h>

//
// the riscv Platform Level Interrupt Controller (PLIC).
//

void
plicinit(void)
{
  // set desired IRQ priorities non-zero (otherwise disabled).
  *(volatile uint32 *)(PLIC + UART0_IRQ * 4) = 1;
  *(volatile uint32 *)(PLIC + VIRTIO0_IRQ * 4) = 1;
}

void
plicinitcpu(void)
{
  int cpu = cpuid();

  // set enable bits for this cpu's S-mode
  // for the uart and virtio disk.
  *(volatile uint32 *)PLIC_SENABLE(cpu) =
    (1 << UART0_IRQ) | (1 << VIRTIO0_IRQ);

  // set this cpu's S-mode priority threshold to 0.
  *(volatile uint32 *)PLIC_SPRIORITY(cpu) = 0;
}

// ask the PLIC what interrupt we should serve.
int
plic_claim(void)
{
  int cpu = cpuid();
  int irq = *(volatile uint32 *)PLIC_SCLAIM(cpu);
  return irq;
}

// tell the PLIC we've served this IRQ.
void
plic_complete(int irq)
{
  int cpu = cpuid();
  *(volatile uint32 *)PLIC_SCLAIM(cpu) = irq;
}
