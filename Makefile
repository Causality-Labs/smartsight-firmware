# Convenience wrapper around each component's own build.
# The firmware is built with west inside Docker, see firmware/README.md.
#
#   make driver KERNEL_SRC=/path/to/kernel/build ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu-

all: lib test

driver:
	$(MAKE) -C kernel

lib:
	$(MAKE) -C userland/lib

test: lib
	$(MAKE) -C userland/test

clean:
	$(MAKE) -C kernel clean
	$(MAKE) -C userland/lib clean
	$(MAKE) -C userland/test clean

.PHONY: all driver lib test clean
