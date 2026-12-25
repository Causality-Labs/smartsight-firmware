#ifndef PANTILT_H
#define PANTILT_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Userspace library for the pan-tilt mount driver.
 *
 * Functions returning int give 0 on success, or -1 with errno set.
 * Positions are passed to the driver unchanged; it does not define units yet.
 */

#define PANTILT_DEFAULT_DEVICE "/dev/pantilt-mount"

typedef struct pantilt pantilt_t;

/* Pass NULL to use PANTILT_DEFAULT_DEVICE. Returns NULL with errno set on error. */
pantilt_t *pantilt_open(const char *path);
void pantilt_close(pantilt_t *pt);

int pantilt_enable(pantilt_t *pt);
int pantilt_disable(pantilt_t *pt);
int pantilt_home(pantilt_t *pt);
int pantilt_set_position(pantilt_t *pt, int32_t pan, int32_t tilt);
int pantilt_get_position(pantilt_t *pt, int32_t *pan, int32_t *tilt);

#ifdef __cplusplus
}
#endif

#endif /* PANTILT_H */
