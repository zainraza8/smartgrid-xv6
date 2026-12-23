
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(void)
{
  int gate[2];
  int high_pid;
  int low_pid;
  char tokens[2] = {'H', 'L'};
  char token;
  int i;
  volatile int delay;

  printf("\n========== PRIORITY SCHEDULER TEST ==========\n");

  if (pipe(gate) < 0) {
    printf("Pipe creation failed!\n");
    exit(1);
  }

  high_pid = fork();

  if (high_pid == 0) {
    close(gate[1]);

    read(gate[0], &token, 1);
    close(gate[0]);

    printf("\n[HIGH] Running with priority 9\n");

    for (i = 1; i <= 1000; i++) {
      for (delay = 0; delay < 1000000; delay++)
        ;

      if (i % 100 == 0)
        printf("[HIGH] Completed %d iterations\n", i);
    }

    printf("[HIGH] Finished\n");
    exit(0);
  }

  if (high_pid < 0) {
    printf("High fork failed!\n");
    exit(1);
  }

  low_pid = fork();

  if (low_pid == 0) {
    close(gate[1]);

    read(gate[0], &token, 1);
    close(gate[0]);

    printf("\n[LOW] Running with priority 2\n");

    for (i = 1; i <= 1000; i++) {
      for (delay = 0; delay < 1000000; delay++)
        ;

      if (i % 100 == 0)
        printf("[LOW] Completed %d iterations\n", i);
    }

    printf("[LOW] Finished\n");
    exit(0);
  }

  if (low_pid < 0) {
    printf("Low fork failed!\n");
    exit(1);
  }

  setpriority(high_pid, 9);
  setpriority(low_pid, 2);

  close(gate[0]);

  printf("\nBoth processes configured. Releasing together...\n");

  write(gate[1], tokens, 2);

  close(gate[1]);

  wait(0);
  wait(0);

  printf("\n========== SCHEDULER TEST COMPLETED ==========\n");

  exit(0);
}
