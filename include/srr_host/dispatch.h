#ifndef SRR_DISPATCH_H
#define SRR_DISPATCH_H
#include "neutrino.h"
typedef struct {
  int chid;
} name_attach_t;
name_attach_t *srr_name_attach(void *, const char *, unsigned, const char *,
                               int);
int srr_name_open(const char *, int, const char *, int);
#define name_attach(d, n, f) srr_name_attach((d), (n), (f), __FILE__, __LINE__)
#define name_open(n, f) srr_name_open((n), (f), __FILE__, __LINE__)
#define name_close(c) ConnectDetach(c)
#endif
