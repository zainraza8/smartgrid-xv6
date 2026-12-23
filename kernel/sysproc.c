#include "types.h"
#include "riscv.h"
#include "defs.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "proc.h"
#include "vm.h"

uint64
sys_exit(void)
{
  int n;
  argint(0, &n);
  kexit(n);
  return 0; // not reached
}

uint64
sys_getpid(void)
{
  return myproc()->pid;
}

uint64
sys_fork(void)
{
  return kfork();
}

uint64
sys_wait(void)
{
  uint64 p;
  argaddr(0, &p);
  return kwait(p);
}
uint64
sys_grid_register(void)
{
  char name[32];
  int max_power;
  int priority;

  if (argstr(0, name, sizeof(name)) < 0)
    return -1;

  argint(1, &max_power);
  argint(2, &priority);

  return grid_register_device(name, max_power, priority);
}
uint64
sys_grid_get_device(void)
{
  int id;
  uint64 addr;

  argint(0, &id);
  argaddr(1, &addr);

  return grid_get_device(id, addr);
}
uint64
sys_grid_set_state(void)
{
  int id, state;

  argint(0, &id);
  argint(1, &state);

  return grid_set_state(id, state);
}

uint64
sys_grid_update_usage(void)
{
  int id, usage;

  argint(0, &id);
  argint(1, &usage);

  return grid_update_usage(id, usage);
}

uint64
sys_grid_get_stats(void)
{
  uint64 addr;

  argaddr(0, &addr);

  return grid_get_stats(addr);
}
uint64
sys_grid_set_capacity(void)
{
  int capacity;

  argint(0, &capacity);

  return grid_set_capacity(capacity);
}

uint64
sys_grid_shed_load(void)
{
  return grid_shed_load();
}

uint64
sys_grid_restore_load(void)
{
  return grid_restore_load();
}
uint64
sys_grid_get_events(void)
{
  uint64 addr;
  int max_events;

  argaddr(0, &addr);
  argint(1, &max_events);

  return grid_get_events(addr, max_events);
}

uint64
sys_grid_clear_events(void)
{
  return grid_clear_events();
}

uint64
sys_setpriority(void)
{
  int pid;
  int priority;

  argint(0, &pid);
  argint(1, &priority);

  return proc_setpriority(pid, priority);
}

uint64
sys_getpriority(void)
{
  int pid;

  argint(0, &pid);

  return proc_getpriority(pid);
}

uint64
sys_sbrk(void)
{
  uint64 addr;
  int t;
  int n;

  argint(0, &n);
  argint(1, &t);
  addr = myproc()->sz;

  if (t == SBRK_EAGER || n < 0) {
    if (growproc(n) < 0) {
      return -1;
    }
  } else {
    // Lazily allocate memory for this process: increase its memory
    // size but don't allocate memory. If the processes uses the
    // memory, vmfault() will allocate it.
    if (addr + n < addr)
      return -1;
    if (addr + n > TRAPFRAME)
      return -1;
    myproc()->sz += n;
  }
  return addr;
}

uint64
sys_pause(void)
{
  int n;
  uint ticks0;

  argint(0, &n);
  if (n < 0)
    n = 0;
  acquire(&tickslock);
  ticks0 = ticks;
  while (ticks - ticks0 < n) {
    if (killed(myproc())) {
      release(&tickslock);
      return -1;
    }
    sleep_prepare(&ticks);
    release(&tickslock);
    sleep();
    acquire(&tickslock);
  }
  release(&tickslock);
  return 0;
}

uint64
sys_kill(void)
{
  int pid;

  argint(0, &pid);
  return kkill(pid);
}

// return how many clock tick interrupts have occurred
// since start.
uint64
sys_uptime(void)
{
  uint xticks;

  acquire(&tickslock);
  xticks = ticks;
  release(&tickslock);
  return xticks;
}
