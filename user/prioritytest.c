
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  int pid;
  int result;
  int priority;

  printf("\n========== PRIORITY SYSTEM TEST ==========\n");

  printf("\n--- Default Priority Test ---\n");

  pid = getpid();
  priority = getpriority(pid);

  printf("Current PID: %d\n", pid);
  printf("Default Priority: %d\n", priority);

  printf("\n--- Set Priority Test ---\n");

  result = setpriority(pid, 8);

  printf("Set Priority Result: %d\n", result);
  printf("Updated Priority: %d\n", getpriority(pid));

  printf("\n--- Invalid Priority Test ---\n");

  result = setpriority(pid, 11);
  printf("Priority 11 Result: %d\n", result);

  result = setpriority(pid, 0);
  printf("Priority 0 Result: %d\n", result);

  printf("\n--- Invalid PID Test ---\n");

  result = getpriority(9999);
  printf("Invalid PID Result: %d\n", result);

  printf("\n--- Child Inheritance Test ---\n");

  pid = fork();

  if (pid < 0) {
    printf("Fork failed!\n");
  } else if (pid == 0) {
    printf("Child PID: %d\n", getpid());
    printf("Child Priority: %d\n", getpriority(getpid()));
    exit(0);
  } else {
    wait(0);
    printf("Parent Priority: %d\n", getpriority(getpid()));
  }

  printf("\n========== PRIORITY TEST COMPLETED ==========\n");

  exit(0);
}
