#include "kernel/types.h"
#include "user/user.h"

#define NCHILD   4
#define RUNTIME  300   // ticks (about 30 seconds)
#define WARMUP   10    // ticks before all children start together

int
main(void)
{
  int nices[NCHILD] = {0, 5, 10, 15};
  int start = uptime() + WARMUP;
  int end = start + RUNTIME;

  printf("cfstest: running for %d ticks...\n", RUNTIME);

  for (int i = 0; i < NCHILD; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("cfstest: fork failed\n");
      exit(1);
    }

    if (pid == 0) {
      if (setnice(getpid(), nices[i]) < 0) {
        printf("cfstest: setnice failed\n");
        exit(1);
      }

      // sleep until the common start time
      int wait_ticks = start - uptime();
      if (wait_ticks > 0)
        pause(wait_ticks);

      // count until the common end time
      uint64 count = 0;
      while (uptime() < end)
        count++;

      // print one at a time so the lines don't mix
      pause(i * 5);
      printf("pid=%d nice=%d count=%lu\n", getpid(), nices[i], count);
      exit(0);
    }
  }

  while (wait(0) > 0)
    ;

  printf("cfstest: done\n");
  exit(0);
}