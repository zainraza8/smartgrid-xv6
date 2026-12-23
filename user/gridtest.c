#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/grid.h"
#include "user/user.h"

char*
event_name(int type)
{
  if (type == GRID_EVENT_REGISTER)
    return "Device Registered";

  if (type == GRID_EVENT_ON)
    return "Device Turned ON";

  if (type == GRID_EVENT_OFF)
    return "Device Turned OFF";

  if (type == GRID_EVENT_USAGE)
    return "Usage Updated";

  if (type == GRID_EVENT_CAPACITY)
    return "Capacity Changed";

  if (type == GRID_EVENT_SHED)
    return "Device Automatically Shed";

  if (type == GRID_EVENT_RESTORE)
    return "Device Restored";

  return "Unknown Event";
}

int
main(void)
{
  int hospital, emergency, residential, office, decorative;
  int result;
  int i;

  struct grid_stats stats;
  struct grid_device_info info;
  struct grid_event events[GRID_EVENT_LOG_SIZE];

  printf("\n========== SMARTGRID OS TEST ==========\n");

  // Start with an empty event history.
  grid_clear_events();

  // Register five devices.
  printf("\n--- Device Registration ---\n");

  hospital = grid_register("Hospital", 4000, 5);
  emergency = grid_register("Emergency", 1000, 5);
  residential = grid_register("Residential", 3000, 3);
  office = grid_register("Office", 3000, 2);
  decorative = grid_register("Decorative", 2000, 1);

  printf("Hospital ID: %d\n", hospital);
  printf("Emergency ID: %d\n", emergency);
  printf("Residential ID: %d\n", residential);
  printf("Office ID: %d\n", office);
  printf("Decorative ID: %d\n", decorative);

  // Configure capacity.
  printf("\n--- Power Management ---\n");

  grid_set_capacity(9000);

  printf("Grid capacity set to 9000 W\n");

  // Automatically shed low-priority devices.
  result = grid_shed_load();

  printf("Devices automatically shed: %d\n", result);

  // Display statistics.
  grid_get_stats(&stats);

  printf("\n--- Statistics After Shedding ---\n");

  printf("Total Devices: %d\n", stats.total_devices);
  printf("Active Devices: %d\n", stats.active_devices);
  printf("Maximum Power: %d W\n", stats.total_max_power);
  printf("Current Usage: %d W\n", stats.total_current_usage);
  printf("Grid Capacity: %d W\n", stats.grid_capacity);

  // Verify the Decorative device.
  grid_get_device(decorative, &info);

  printf("\n--- Decorative Device Status ---\n");

  printf("Name: %s\n", info.name);
  printf("State: %d\n", info.state);
  printf("Auto Shed: %d\n", info.auto_shed);
  printf("Saved Usage: %d W\n", info.current_usage);

  // Restore devices as capacity increases.
  printf("\n--- Device Restoration ---\n");

  grid_set_capacity(11000);

  result = grid_restore_load();

  printf("Restored at 11000 W: %d device(s)\n", result);

  grid_set_capacity(13000);

  result = grid_restore_load();

  printf("Restored at 13000 W: %d device(s)\n", result);

  grid_get_stats(&stats);

  printf("Final Active Devices: %d\n", stats.active_devices);
  printf("Final Current Usage: %d W\n", stats.total_current_usage);

  // Retrieve event history.
  printf("\n========== SMARTGRID EVENT LOG ==========\n");

  result = grid_get_events(events, GRID_EVENT_LOG_SIZE);

  if (result < 0) {
    printf("Could not retrieve events!\n");
  } else {
    printf("Total Events Retrieved: %d\n\n", result);

    for (i = 0; i < result; i++) {
      printf("Event ID: %d\n", events[i].event_id);
      printf("Event: %s\n", event_name(events[i].type));
      printf("Device ID: %d\n", events[i].device_id);
      printf("Value: %d\n", events[i].value);
      printf("------------------------------\n");
    }
  }

  // Clear event history.
  printf("\n--- Event Log Clearing Test ---\n");

  result = grid_clear_events();

  printf("Clear Result: %d\n", result);

  result = grid_get_events(events, GRID_EVENT_LOG_SIZE);

  printf("Events Remaining: %d\n", result);

  printf("\n========== ALL TESTS COMPLETED ==========\n");

  exit(0);
}
