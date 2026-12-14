# Run after loading a licensed QNX SDP 8.0 qnxsdp-env.sh.
QCC ?= qcc
VARIANT ?= gcc_ntox86_64
ROOT := ..
OUT := $(ROOT)/build/qnx
CPPFLAGS := -I$(ROOT)/include
CFLAGS := -std=c11 -Wall -Wextra -Werror
SOURCES := $(ROOT)/examples/sensor.c $(ROOT)/examples/pipeline.c
NATIVE := native.c

.PHONY: all mutants clean
all: $(OUT)/sensor $(OUT)/pipeline $(OUT)/scenarios

$(OUT):
	mkdir -p $@

$(OUT)/sensor: $(ROOT)/examples/sensor.c $(NATIVE) $(ROOT)/include/srr.h | $(OUT)
	$(QCC) -V$(VARIANT) $(CPPFLAGS) $(CFLAGS) $< $(NATIVE) -o $@

$(OUT)/pipeline: $(ROOT)/examples/pipeline.c $(NATIVE) $(ROOT)/include/srr.h | $(OUT)
	$(QCC) -V$(VARIANT) $(CPPFLAGS) $(CFLAGS) $< $(NATIVE) -o $@

$(OUT)/scenarios: $(ROOT)/tests/scenarios.c $(NATIVE) $(ROOT)/include/srr.h | $(OUT)
	$(QCC) -V$(VARIANT) $(CPPFLAGS) $(CFLAGS) $< $(NATIVE) -o $@

mutants: $(OUT)/sensor-delete_reply $(OUT)/pipeline-delete_reply

$(OUT)/%-delete_reply: $(ROOT)/examples/generated/%-delete_reply.c $(NATIVE) $(ROOT)/include/srr.h | $(OUT)
	$(QCC) -V$(VARIANT) $(CPPFLAGS) $(CFLAGS) $< $(NATIVE) -o $@

clean:
	rm -rf $(OUT)
