# Makefile for the pan-tilt driver test program.
# Cross-compiles for the target with the Ubuntu aarch64 toolchain:
#   sudo apt install gcc-aarch64-linux-gnu
#
# Linked statically so it runs even if the target's glibc is older
# than the host's.

CROSS_COMPILE ?= aarch64-linux-gnu-
CC := $(CROSS_COMPILE)gcc

TARGET := pantilt-test
CFLAGS += -Wall -Wextra -O2
LDFLAGS += -static

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

.PHONY: all clean
