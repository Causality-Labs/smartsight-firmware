#ifndef PANTILT_MOUNT_IOCTL_H
#define PANTILT_MOUNT_IOCTL_H

#include <linux/ioctl.h>
#include <linux/types.h>

struct pantilt_pos {
	__s32 pan;
	__s32 tilt;
};

#define PANTILT_MAGIC 'p'

#define PANTILT_SET_POS  _IOW(PANTILT_MAGIC, 1, struct pantilt_pos)
#define PANTILT_GET_POS  _IOR(PANTILT_MAGIC, 2, struct pantilt_pos)
#define PANTILT_ENABLE   _IO(PANTILT_MAGIC, 3)
#define PANTILT_DISABLE  _IO(PANTILT_MAGIC, 4)
#define PANTILT_HOME     _IO(PANTILT_MAGIC, 5)

#endif
