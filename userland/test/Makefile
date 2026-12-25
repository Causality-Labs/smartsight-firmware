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
CPPFLAGS += -I../../include -I../lib
LDFLAGS += -static

LIB := ../lib/libpantilt.a

all: $(TARGET)

$(TARGET): main.c $(LIB)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o $@ $^

# Always ask the library's Makefile whether it is up to date
$(LIB): FORCE
	$(MAKE) -C ../lib

clean:
	rm -f $(TARGET)

FORCE:

.PHONY: all clean FORCE
