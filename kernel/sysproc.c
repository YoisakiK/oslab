#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "date.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"

uint64 sys_exit(void) {
  int n;
  if (argint(0, &n) < 0) return -1;
  exit(n);
  return 0;  // not reached
}

uint64 sys_getpid(void) { return myproc()->pid; }

uint64 sys_fork(void) { return fork(); }

uint64 sys_wait(void) {
  uint64 p;
  if (argaddr(0, &p) < 0) return -1;
  return wait(p);
}

uint64 sys_sbrk(void) {
  int addr;
  int n;
  struct proc *p = myproc();

  if (argint(0, &n) < 0) return -1;
  addr = p->sz;
  
  // TASK3: Check user address space doesn't exceed PLIC
  if (n > 0 && (uint64)(p->sz + n) >= PLIC) {
    return -1;
  }
  
  if (growproc(n) < 0) return -1;
  
  // TASK3: Update kernel page table mappings when memory changes
  pte_t *pte, *kernelPte;
  uint64 va;
  if (n > 0) {
    // Memory expansion: map new pages
    for (va = addr; va < p->sz && va < PLIC; va += PGSIZE) {
      pte = walk(p->pagetable, va, 0);
      if (pte == 0 || (*pte & PTE_V) == 0) continue;
      kernelPte = walk(p->k_pagetable, va, 1);
      if (kernelPte == 0) continue;
      *kernelPte = (*pte) & ~PTE_U;  // Copy mapping without PTE_U flag
    }
  } else if (n < 0) {
    // Memory shrink: clear mappings for freed pages
    for (va = p->sz; va < (uint64)addr && va < PLIC; va += PGSIZE) {
      kernelPte = walk(p->k_pagetable, va, 0);
      if (kernelPte != 0 && (*kernelPte & PTE_V)) {
        *kernelPte = 0;  // Clear mapping
      }
    }
  }
  
  return addr;
}

uint64 sys_sleep(void) {
  int n;
  uint ticks0;

  if (argint(0, &n) < 0) return -1;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (myproc()->killed) {
      release(&tickslock);
      return -1;
    }
    sleep(&ticks, &tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64 sys_kill(void) {
  int pid;

  if (argint(0, &pid) < 0) return -1;
  return kill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64 sys_uptime(void) {
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}

uint64 sys_checkvm() { return (uint64)test_pagetable(); }