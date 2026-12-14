#ifndef SRR_H
#define SRR_H
#include <errno.h>
#include <unistd.h>
#ifdef __QNX__
#include <sys/dispatch.h>
#include <sys/neutrino.h>
#else
#include "srr_host/dispatch.h"
#include "srr_host/neutrino.h"
#endif
typedef struct {
  const char *name;
  void *(*entry)(void *);
  void *arg;
  int priority;
} srr_thread;
int srr_run(const srr_thread *, int);
void srr_bind(int, int);
void srr_check(int, const char *, const char *, int);
void srr_defer(int, const char *, int);
#define SRR_CHECK(v) srr_check(!!(v), #v, __FILE__, __LINE__)
/* Annotation only: ownership can be handed to another thread without closing
 * the debt. */
#define SRR_DEFER(r) srr_defer((r), __FILE__, __LINE__)
/* Record the actual return line without adding a scheduling choice. */
#ifdef __QNX__
#define SRR_RETURN() return NULL
#else
void *srr_thread_return(const char *, int);
#define SRR_RETURN() return srr_thread_return(__FILE__, __LINE__)
#endif
#endif
