/* Harness for the real QNX kernel. No host IPC model is linked here. */
#ifndef __QNX__
#error "Compile this file with QNX SDP 8.0 qcc, not the host compiler"
#endif
#include "srr.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>

static atomic_int checks, failed;

void srr_bind(int chid, int receiver) {
  (void)chid;
  (void)receiver;
}

void srr_defer(int rcvid, const char *file, int line) {
  (void)rcvid;
  (void)file;
  (void)line;
}

void srr_check(int ok, const char *text, const char *file, int line) {
  atomic_fetch_add(&checks, 1);
  if (!ok) {
    atomic_fetch_add(&failed, 1);
    fprintf(stderr, "FAIL %s:%d %s\n", file, line, text);
  }
}

int srr_run(const srr_thread *defs, int count) {
  pthread_t threads[3];
  if (count < 1 || count > 3)
    return 2;
  for (int i = 0; i < count; i++) {
    int error = pthread_create(&threads[i], NULL, defs[i].entry, defs[i].arg);
    if (error) {
      fprintf(stderr, "pthread_create: %d\n", error);
      exit(2);
    }
  }
  for (int i = 0; i < count; i++) {
    int error = pthread_join(threads[i], NULL);
    if (error) {
      fprintf(stderr, "pthread_join: %d\n", error);
      exit(2);
    }
  }
  printf("NATIVE_QNX8 checks=%d failed=%d completed\n", atomic_load(&checks),
         atomic_load(&failed));
  return atomic_load(&failed) ? 1 : 0;
}
