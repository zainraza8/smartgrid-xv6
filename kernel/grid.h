#ifndef GRID_H
#define GRID_H

#define GRID_EVENT_LOG_SIZE 32

#define GRID_EVENT_REGISTER 1
#define GRID_EVENT_ON 2
#define GRID_EVENT_OFF 3
#define GRID_EVENT_USAGE 4
#define GRID_EVENT_CAPACITY 5
#define GRID_EVENT_SHED 6
#define GRID_EVENT_RESTORE 7

struct grid_device_info {
  int id;
  char name[32];
  int max_power;
  int current_usage;
  int priority;
  int state;
  int auto_shed;
};

struct grid_stats {
  int total_devices;
  int active_devices;
  int total_max_power;
  int total_current_usage;
  int grid_capacity;
};

struct grid_event {
  int event_id;
  int type;
  int device_id;
  int value;
};

#endif
