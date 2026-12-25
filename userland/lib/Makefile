# Makefile for libpantilt, the userspace library for the pan-tilt driver.
# Cross-compiles for the target with the Ubuntu aarch64 toolchain:
#   sudo apt install gcc-aarch64-linux-gnu

CROSS_COMPILE ?= aarch64-linux-gnu-
CC := $(CROSS_COMPILE)gcc
AR := $(CROSS_COMPILE)ar

TARGET := libpantilt.a
CFLAGS += -Wall -Wextra -O2
CPPFLAGS += -I../../include

all: $(TARGET)

$(TARGET): pantilt.o
	$(AR) rcs $@ $^

pantilt.o: pantilt.c pantilt.h ../../include/pantilt-mount-ioctl.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) *.o

.PHONY: all clean
