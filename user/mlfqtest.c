#include "kernel/types.h"
#include "kernel/param.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/pinfo.h"

#define MAXP 64

static struct pinfo buf[MAXP];

static int
find_proc(int n, int pid)
{
  for (int i = 0; i < n; i++)
    if (buf[i].pid == pid)
      return i;
  return -1;
}

static void
busy(int t)
{
  int start = uptime();
  while (uptime() - start < t)
    ;
}

static void
test_entry(void)
{
  printf("\n== TEST 1: new processes start in Q3, init/sh in Q1 ==\n");
  int pids[4];

  for (int i = 0; i < 2; i++) {
    pids[i] = fork();
    if (pids[i] == 0) {
      busy(5);
      exit(0);
    }
  }

  int n = getprocs(buf, MAXP);
  for (int i = 0; i < 2; i++) {
    int idx = find_proc(n, pids[i]);
    if (idx < 0 || buf[idx].queue != 3) {
      printf("  FAIL: pid %d not in Q3\n", pids[i]);
    }
  }
  for (int i = 0; i < n; i++)
    if ((buf[i].pid == 1 || buf[i].pid == 2)) { //testing whether init and sh are in queue 1
      if (buf[i].queue != 1) {
        printf("  FAIL: pid %d not in Q1\n", buf[i].pid);
      }else {
        printf("proccess name : %s with pid: %d is running in queue 1\n", buf[i].name, buf[i].pid);
      }
    }

  while (wait(0) > 0)
    ;
  }

static void
test_fcfs(void)
{
  printf("\n== TEST 2: FCFS in Q3 (finish order = arrival order) ==\n");

  for (int i = 0; i < 3; i++) {
    if (fork() == 0) {
      busy((3-i) * 5); //first child executes in 15 ticks second in 10 and third in 5 ticks.
      exit(0);
    }
    busy(2);
  }

  while (wait(0) > 0)
    ;

}

static void
test_aging(void)
{
  printf("\n== TEST 3: aging (AGING_LIMIT=%d) ==\n", AGING_LIMIT);

  setmlfq(0, 1, 10, 100);

  for (int i = 0; i < 4; i++) {
    if (fork() == 0) {
      busy(80);
      exit(0);
    }
  }

  pause(320);

  while (wait(0) > 0)
    ;
}

static void
test_rr(void)
{
  printf("\n== TEST 4: RR in Q1 (children finish close together) ==\n");
  int pids[3];

  for (int i = 0; i < 3; i++) {
    pids[i] = fork();
    if (pids[i] == 0) {
      volatile unsigned long x = 0;
      for (unsigned long j = 0; j < 600000000UL; j++) x += j;
      exit(0);
    }
  }
  for (int i = 0; i < 3; i++)
    setmlfq(pids[i], 1, 10, 100);

  while (wait(0) > 0)
    ;
}

static void
test_sjf(void)
{
  printf("\n== TEST 5: SJF in Q2 with conf=100 (shortest burst first) ==\n");
  int pids[4];
  int bursts[] = {20, 5, 15, 8};

  for (int i = 0; i < 4; i++) {
    pids[i] = fork();
    if (pids[i] == 0) {
      busy((int) bursts[i]);
      exit(0);
    }
  }
  
  for (int i = 0; i < 4; i++)
    setmlfq(pids[i], 2, bursts[i], 100);

  while (wait(0) > 0)
    ;
}

int
main(int argc, char *argv[])
{
  printf("MLFQ tests: QUANTUM_RR=%d AGING_LIMIT=%d\n", QUANTUM_RR, AGING_LIMIT);

  int t = argc > 1 ? atoi(argv[1]) : 0;
  if (t == 0 || t == 1) test_entry();
  if (t == 0 || t == 2) test_fcfs();
  if (t == 0 || t == 3) test_aging();
  if (t == 0 || t == 4) test_rr();
  if (t == 0 || t == 5) test_sjf();
  exit(0);
}