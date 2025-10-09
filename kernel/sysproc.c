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
  uint64 addr;
  int flags;
  
  // 获取两个参数：status地址和flags
  if(argaddr(0, &addr) < 0 || argint(1, &flags) < 0)
    return -1;
  return wait(addr, flags);
}

uint64 sys_sbrk(void) {
  int addr;
  int n;

  if (argint(0, &n) < 0) return -1;
  addr = myproc()->sz;
  if (growproc(n) < 0) return -1;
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

uint64 sys_rename(void) {
  char name[16];
  int len = argstr(0, name, MAXPATH);
  if (len < 0) {
    return -1;
  }
  struct proc *p = myproc();
  memmove(p->name, name, len);
  p->name[len] = '\0';
  return 0;
}

uint64 sys_yield(void) {
    struct proc *p = myproc();
    
    // 1. 打印上下文保存地址范围（完全匹配图片格式）
    printf("Save the context of the process to the memory region from address %p to %p\n",
           (uint64)(void *)&p->context, 
           (uint64)(void *)&p->context + sizeof(struct context));
    
    // 2. 打印当前进程信息（完全匹配图片格式）
    printf("Current running process pid is %d and user pc is %p\n",
           p->pid, p->trapframe->epc);
    
    // 3. 查找下一个可运行进程
    struct proc *next = 0;
    int found = 0;
    
    // 环形遍历进程表
    for(int i = 1; i < NPROC && !found; i++) {
        int idx = (p - proc + i) % NPROC;
        next = &proc[idx];
        
        acquire(&next->lock);
        if(next->state == RUNNABLE && next != p) {
            found = 1;
        }
        release(&next->lock);
    }
    
    // 4. 打印下一个进程信息（完全匹配图片格式）
    if(found) {
        printf("Next runnable process pid is %d and user pc is %p\n",
               next->pid, next->trapframe->epc);
    }
    
    // 5. 调用 yield 让出 CPU
    yield();
    return 0;
}