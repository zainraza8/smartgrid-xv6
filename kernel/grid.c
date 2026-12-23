#include "types.h"
#include "param.h"
#include "riscv.h"
#include "spinlock.h"
#include "proc.h"
#include "defs.h"
#include "grid.h"
#define GRID_MAX_DEVICES 16
#define GRID_NAME_LEN 32

struct grid_device {
  int id;
  char name[GRID_NAME_LEN];
  int max_power;
  int current_usage;
  int priority;
  int state;
  int auto_shed;
};

static struct spinlock grid_lock;
static struct grid_device devices[GRID_MAX_DEVICES];
static int next_device_id;
static int grid_capacity;
static struct grid_event event_log[GRID_EVENT_LOG_SIZE];
static int event_count;
static int event_next;
static int next_event_id;
static void
grid_log_event(int type, int device_id, int value)
{
  struct grid_event *event;

  event = &event_log[event_next];

  event->event_id = next_event_id++;
  event->type = type;
  event->device_id = device_id;
  event->value = value;

  event_next = (event_next + 1) % GRID_EVENT_LOG_SIZE;

  if (event_count < GRID_EVENT_LOG_SIZE)
    event_count++;
}

void
grid_init(void)
{
  initlock(&grid_lock, "grid");

  acquire(&grid_lock);

  for (int i = 0; i < GRID_MAX_DEVICES; i++) {
    devices[i].id = 0;
    devices[i].state = 0;
    devices[i].auto_shed = 0;
  }

  next_device_id = 1;
  grid_capacity = 0;
  event_count = 0;
  event_next = 0;
  next_event_id = 1;
  release(&grid_lock);
}
//register_grid
int
grid_register_device(char *name, int max_power, int priority)
{
  int i;

  // Validate input.
  if (name[0] == '\0' || max_power <= 0 ||
      priority < 1 || priority > 5)
    return -1;

  acquire(&grid_lock);

  // Find an empty device slot.
  for (i = 0; i < GRID_MAX_DEVICES; i++) {
    if (devices[i].id == 0)
      break;
  }

  // Check whether the table is full.
  if (i == GRID_MAX_DEVICES) {
    release(&grid_lock);
    return -1;
  }

  // Assign a unique ID.
  devices[i].id = next_device_id++;

  // Store device information.
  safestrcpy(devices[i].name, name, GRID_NAME_LEN);
  devices[i].max_power = max_power;
  devices[i].current_usage = max_power;
  devices[i].priority = priority;
  devices[i].state = 1;
  devices[i].auto_shed = 0;

  int id = devices[i].id;
  grid_log_event(GRID_EVENT_REGISTER, id, max_power);
  release(&grid_lock);

  return id;
}

//get_grid
int
grid_get_device(int id, uint64 addr)
{
  struct grid_device_info info;
  int i;

  acquire(&grid_lock);

  for (i = 0; i < GRID_MAX_DEVICES; i++) {
    if (devices[i].id == id)
      break;
  }

  if (i == GRID_MAX_DEVICES) {
    release(&grid_lock);
    return -1;
  }

  info.id = devices[i].id;
  safestrcpy(info.name, devices[i].name, sizeof(info.name));
  info.max_power = devices[i].max_power;
  info.current_usage = devices[i].current_usage;
  info.priority = devices[i].priority;
  info.state = devices[i].state;
  info.auto_shed = devices[i].auto_shed;

  release(&grid_lock);

  if (copyout(myproc()->pagetable, myproc()->sz,
              addr, (char *)&info, sizeof(info)) < 0)
    return -1;

  return 0;
}

//setstate
int
grid_set_state(int id, int state)
{
  int i;

  if (state != 0 && state != 1)
    return -1;

  acquire(&grid_lock);

  for (i = 0; i < GRID_MAX_DEVICES; i++) {
    if (devices[i].id == id)
      break;
  }

  if (i == GRID_MAX_DEVICES) {
    release(&grid_lock);
    return -1;
  }

  devices[i].state = state;

  if (state == 0)
    devices[i].current_usage = 0;
  else
    devices[i].current_usage = devices[i].max_power;

  devices[i].auto_shed = 0;

  if (state == 1)
    grid_log_event(GRID_EVENT_ON, id, devices[i].current_usage);
  else
    grid_log_event(GRID_EVENT_OFF, id, 0);

  release(&grid_lock);

  return 0;
}
//updateusage
int
grid_update_usage(int id, int usage)
{
  int i;

  if (usage < 0)
    return -1;

  acquire(&grid_lock);

  for (i = 0; i < GRID_MAX_DEVICES; i++) {
    if (devices[i].id == id)
      break;
  }

  if (i == GRID_MAX_DEVICES) {
    release(&grid_lock);
    return -1;
  }

  if (devices[i].state == 0 ||
      usage > devices[i].max_power) {
    release(&grid_lock);
    return -1;
  }

  devices[i].current_usage = usage;

  grid_log_event(GRID_EVENT_USAGE, id, usage);

  release(&grid_lock);

  return 0;
}
int
grid_get_stats(uint64 addr)
{
  struct grid_stats stats;
  int i;

  stats.total_devices = 0;
  stats.active_devices = 0;
  stats.total_max_power = 0;
  stats.total_current_usage = 0;
  acquire(&grid_lock);
  stats.grid_capacity = grid_capacity;
  for (i = 0; i < GRID_MAX_DEVICES; i++) {
    if (devices[i].id != 0) {
      stats.total_devices++;

      stats.total_max_power += devices[i].max_power;

      if (devices[i].state == 1) {
        stats.active_devices++;
        stats.total_current_usage += devices[i].current_usage;
      }
    }
  }

  release(&grid_lock);

  struct proc *p = myproc();

  if (copyout(p->pagetable, p->sz,
              addr, (char *)&stats, sizeof(stats)) < 0)
    return -1;

  return 0;
}

int
grid_set_capacity(int capacity)
{
  if (capacity < 0)
    return -1;

  acquire(&grid_lock);

  grid_capacity = capacity;
  grid_log_event(GRID_EVENT_CAPACITY, 0, capacity);
  release(&grid_lock);

  return 0;
}
int
grid_shed_load(void)
{
  int total = 0;
  int shed_count = 0;
  int i, candidate;

  acquire(&grid_lock);

  // Calculate current total consumption.
  for (i = 0; i < GRID_MAX_DEVICES; i++) {
    if (devices[i].id != 0 && devices[i].state == 1)
      total += devices[i].current_usage;
  }

  // Shed devices until consumption is within capacity.
  while (total > grid_capacity) {

    candidate = -1;

    // Find the lowest-priority active device.
    for (i = 0; i < GRID_MAX_DEVICES; i++) {
      if (devices[i].id == 0 || devices[i].state == 0)
        continue;

      if (candidate == -1 ||
          devices[i].priority < devices[candidate].priority ||
          (devices[i].priority == devices[candidate].priority &&
           devices[i].id < devices[candidate].id)) {
        candidate = i;
      }
    }

    if (candidate == -1)
      break;

    // Disconnect the selected device.
    total -= devices[candidate].current_usage;
    devices[candidate].state = 0;
    devices[candidate].auto_shed = 1;
    grid_log_event(GRID_EVENT_SHED,
               devices[candidate].id,
               devices[candidate].current_usage);

    // Preserve current_usage for future restoration.
    shed_count++;
  }

  release(&grid_lock);

  return shed_count;
}

int
grid_restore_load(void)
{
  int total = 0;
  int restored = 0;
  int i, candidate;

  acquire(&grid_lock);

  // Calculate current active consumption.
  for (i = 0; i < GRID_MAX_DEVICES; i++) {
    if (devices[i].id != 0 && devices[i].state == 1)
      total += devices[i].current_usage;
  }

  while (1) {

    candidate = -1;

    // Find the highest-priority device that fits.
    for (i = 0; i < GRID_MAX_DEVICES; i++) {
      if (devices[i].id == 0 ||
          devices[i].state == 1 ||
          devices[i].auto_shed == 0)
        continue;

      if (devices[i].current_usage > grid_capacity - total)
        continue;

      if (candidate == -1 ||
          devices[i].priority > devices[candidate].priority ||
          (devices[i].priority == devices[candidate].priority &&
           devices[i].id < devices[candidate].id)) {
        candidate = i;
      }
    }

    if (candidate == -1)
      break;

    // Restore the selected device.
    devices[candidate].state = 1;
    devices[candidate].auto_shed = 0;
    grid_log_event(GRID_EVENT_RESTORE,
               devices[candidate].id,
               devices[candidate].current_usage);
    total += devices[candidate].current_usage;
    restored++;
  }

  release(&grid_lock);

  return restored;
}

int
grid_get_events(uint64 addr, int max_events)
{
  struct grid_event events[GRID_EVENT_LOG_SIZE];
  int count;
  int start;
  int skip;
  int i;
  struct proc *p;

  if (max_events < 1 || max_events > GRID_EVENT_LOG_SIZE)
    return -1;

  acquire(&grid_lock);

  count = event_count;

  if (count > max_events)
    count = max_events;

  skip = event_count - count;

  start = (event_next - event_count + GRID_EVENT_LOG_SIZE)
          % GRID_EVENT_LOG_SIZE;

  start = (start + skip) % GRID_EVENT_LOG_SIZE;

  for (i = 0; i < count; i++) {
    events[i] = event_log[start];

    start = (start + 1) % GRID_EVENT_LOG_SIZE;
  }

  release(&grid_lock);

  p = myproc();

  if (copyout(p->pagetable, p->sz,
              addr, (char *)events,
              count * sizeof(struct grid_event)) < 0)
    return -1;

  return count;
}

int
grid_clear_events(void)
{
  acquire(&grid_lock);

  event_count = 0;
  event_next = 0;

  release(&grid_lock);

  return 0;
}
