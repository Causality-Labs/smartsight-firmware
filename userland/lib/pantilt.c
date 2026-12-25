#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "pantilt-mount-ioctl.h"
#include "pantilt.h"

struct pantilt
{
	int fd;
};

pantilt_t *pantilt_open(const char *path)
{
	pantilt_t *pt = malloc(sizeof(*pt));
	if (pt == NULL)
	{
		return NULL;
	}

	pt->fd = open(path != NULL ? path : PANTILT_DEFAULT_DEVICE, O_RDWR | O_CLOEXEC);
	if (pt->fd < 0)
	{
		int err = errno;

		free(pt);
		errno = err;
		return NULL;
	}

	return pt;
}

void pantilt_close(pantilt_t *pt)
{
	if (pt == NULL)
	{
		return;
	}

	close(pt->fd);
	free(pt);
}

int pantilt_enable(pantilt_t *pt)
{
	return ioctl(pt->fd, PANTILT_ENABLE);
}

int pantilt_disable(pantilt_t *pt)
{
	return ioctl(pt->fd, PANTILT_DISABLE);
}

int pantilt_home(pantilt_t *pt)
{
	return ioctl(pt->fd, PANTILT_HOME);
}

int pantilt_set_position(pantilt_t *pt, int32_t pan, int32_t tilt)
{
	struct pantilt_pos pos = { .pan = pan, .tilt = tilt };

	return ioctl(pt->fd, PANTILT_SET_POS, &pos);
}

int pantilt_get_position(pantilt_t *pt, int32_t *pan, int32_t *tilt)
{
	struct pantilt_pos pos;

	if (ioctl(pt->fd, PANTILT_GET_POS, &pos) < 0)
	{
		return -1;
	}

	*pan = pos.pan;
	*tilt = pos.tilt;
	return 0;
}
