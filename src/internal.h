#ifndef SRR_INTERNAL_H
#define SRR_INTERNAL_H
#include "srr.h"
#include <limits.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define NT 3
#define NR 64
#define NC 32
#define NE 512
#define NS 256
enum { READY, SEND, RECEIVE, REPLY, DONE };
extern const char *states[];
typedef struct {
  srr_thread def;
  int state, permit, registered, line, recv_chid, pulse_only;
  const char *op, *file, *exit_file;
  int exit_line;
  void *buf;
  size_t size;
  struct _msg_info *info;
  int result, error, request;
} Thread;
typedef struct {
  int used, chid, coid, sender, receiver, closed, deferred, priority, sequence;
  const void *sbuf;
  size_t sn;
  void *rbuf;
  size_t rn;
} Request;
typedef struct {
  int used, chid, priority, code, value, sequence, coid;
} Pulse;
typedef struct {
  const char *name;
  name_attach_t attachment;
} Name;
typedef struct {
  int step, tid, line, rcvid, value;
  const char *op, *file, *detail;
  int state[NT];
} Event;
typedef struct {
  int selected, ready[NT], n;
} Choice;
extern Thread th[NT];
extern Request req[NR];
extern Pulse pulses[NR];
extern Name names[NC];
extern int channels[NC], connections[NC], nnames, nthreads, running, sequence,
    step, nevents, nchoices;
extern Event events[NE];
extern Choice choices[NS];
extern int checks, failed_checks, stopping, steps_limit;
extern const char *finding, *reason;
extern pthread_mutex_t mu;
extern pthread_cond_t cv;
extern _Thread_local int tid;
void issue(const char *, const char *);
void record(const char *, int, int, const char *);
void gate(const char *, const char *, int);
void leave(void);
void block(int);
void output(void);
int has_cycle(void);
#endif
