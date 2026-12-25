# Kbuild makefile for the out-of-tree pan-tilt mount driver.
#
# Under Yocto, module.bbclass runs "make modules" and "make modules_install"
# with KERNEL_SRC set. For a manual build against a kernel tree:
#   make KERNEL_SRC=/path/to/kernel/build

obj-m := pantilt-mount.o

# Headers shared with the firmware and userland
ccflags-y += -I$(src)/../include

SRC := $(shell pwd)
KERNEL_SRC ?= /lib/modules/$(shell uname -r)/build

all modules:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC) modules

modules_install:
	$(MAKE) -C $(KERNEL_SRC) M=$(SRC) modules_install

clean:
	rm -f *.o *~ core .depend .*.cmd *.ko *.mod *.mod.c *.mod.o
	rm -f Module.markers Module.symvers modules.order
	rm -rf .tmp_versions Modules.symvers

.PHONY: all modules modules_install clean
