// SPDX-License-Identifier: GPL-2.0-only
#include <linux/init.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/cdev.h>
#include <linux/poll.h>
#include <linux/device.h>
#include <linux/uaccess.h>
#include <linux/kfifo.h>
#include <linux/mutex.h>
#include <linux/wait.h>
#include "pantilt-mount-ioctl.h"

#define PANTILT_MOUNT "pantilt-mount"
#define PANTILT_BUF_SIZE 256

struct pantilt_dev {
	struct cdev cdev;
	struct mutex lock;
	struct pantilt_pos pos;
	bool enabled;
	wait_queue_head_t readq;
	wait_queue_head_t writeq;
	DECLARE_KFIFO(fifo, char, PANTILT_BUF_SIZE);
};

static dev_t pantilt_devt;
static struct class *pantilt_class;
static struct pantilt_dev pantilt; 


static int pantilt_open(struct inode *inode, struct file *filp)
{
	struct pantilt_dev *dev = container_of(inode->i_cdev, struct pantilt_dev, cdev);

	filp->private_data = dev;
	pr_info(PANTILT_MOUNT ": open\n");
	return 0;
}

static int pantilt_release(struct inode *inode, struct file *filp)
{
	pr_info(PANTILT_MOUNT ": release\n");
	return 0;
}

static long pantilt_unlocked_ioctl(struct file *filp, unsigned int cmd, unsigned long arg)
{
	struct pantilt_dev *dev = filp->private_data;
	void __user *uarg = (void __user *)arg;
	struct pantilt_pos pos;
	long ret = 0;

	if (mutex_lock_interruptible(&dev->lock))
		return -ERESTARTSYS;

	switch (cmd) {
	case PANTILT_SET_POS:
		if (copy_from_user(&pos, uarg, sizeof(pos)))
			ret = -EFAULT;
		else
			dev->pos = pos;
		break;

	case PANTILT_GET_POS:
		if (copy_to_user(uarg, &dev->pos, sizeof(dev->pos)))
			ret = -EFAULT;
		break;

	case PANTILT_ENABLE:
		dev->enabled = true;
		pr_info(PANTILT_MOUNT ": enabled\n");
		break;

	case PANTILT_DISABLE:
		dev->enabled = false;
		pr_info(PANTILT_MOUNT ": disabled\n");
		break;

	case PANTILT_HOME:
		dev->pos.pan = 0;
		dev->pos.tilt = 0;
		pr_info(PANTILT_MOUNT ": homed\n");
		break;

	default:
		ret = -ENOTTY;
		break;
	}

	mutex_unlock(&dev->lock);

	return ret;
}

static ssize_t pantilt_read(struct file *filp, char __user *buf, size_t count, loff_t *ppos)
{
	struct pantilt_dev *dev = filp->private_data;
	unsigned int bytes_read = 0;
	int ret;

	if (mutex_lock_interruptible(&dev->lock))
		return -ERESTARTSYS;

	// Only enter this while loop, if there is no data in the fifo
	while (kfifo_is_empty(&dev->fifo)) {
		/* Release the lock so a writer can get in and add data. */
		mutex_unlock(&dev->lock);

		/* Caller asked not to wait: tell them to try again later. */
		if (filp->f_flags & O_NONBLOCK)
			return -EAGAIN;

		/* Sleep until a writer adds data. Ctrl+C wakes us and aborts. */
		if (wait_event_interruptible(dev->readq, !kfifo_is_empty(&dev->fifo)))
			return -ERESTARTSYS;

		/* Woken up: take the lock again, then loop to re-check the fifo. */
		if (mutex_lock_interruptible(&dev->lock))
			return -ERESTARTSYS;
	}

	ret = kfifo_to_user(&dev->fifo, buf, count, &bytes_read);

	mutex_unlock(&dev->lock);

	if (ret)
		return -EFAULT;

	wake_up_interruptible(&dev->writeq);

	pr_info(PANTILT_MOUNT ": read %u bytes\n", bytes_read);
	return bytes_read;
}

static ssize_t pantilt_write(struct file *filp, const char __user *buf, size_t count, loff_t *ppos)
{
	struct pantilt_dev *dev = filp->private_data;
	unsigned int bytes_written = 0;
	int ret;

	if (mutex_lock_interruptible(&dev->lock))
		return -ERESTARTSYS;

	while (kfifo_is_full(&dev->fifo)) {
		/* Release the lock so a reader can get in and make space. */
		mutex_unlock(&dev->lock);

		/* Caller asked not to wait: tell them to try again later. */
		if (filp->f_flags & O_NONBLOCK)
			return -EAGAIN;

		/* Sleep until a reader makes space. Ctrl+C wakes us and aborts. */
		if (wait_event_interruptible(dev->writeq, !kfifo_is_full(&dev->fifo)))
			return -ERESTARTSYS;

		/* Woken up: take the lock again, then loop to re-check the fifo. */
		if (mutex_lock_interruptible(&dev->lock))
			return -ERESTARTSYS;
	}

	ret = kfifo_from_user(&dev->fifo, buf, count, &bytes_written);

	mutex_unlock(&dev->lock);

	if (ret)
		return -EFAULT;

	wake_up_interruptible(&dev->readq);

	pr_info(PANTILT_MOUNT ": wrote %u bytes\n", bytes_written);
	return bytes_written;
}

static __poll_t pantilt_poll(struct file *filp, struct poll_table_struct *wait)
{
	struct pantilt_dev *dev = filp->private_data;
	__poll_t mask = 0;

	// Notify poll when data arrives
	poll_wait(filp, &dev->readq, wait);

	// Notify poll when space frees up
	poll_wait(filp, &dev->writeq, wait);

	if (!kfifo_is_empty(&dev->fifo))
		mask |= EPOLLIN | EPOLLRDNORM;

	if (!kfifo_is_full(&dev->fifo))
		mask |= EPOLLOUT | EPOLLWRNORM;

	return mask;
}

static const struct file_operations pantilt_fops = {
	.owner = THIS_MODULE,
	.open = pantilt_open,
	.release = pantilt_release,
	.unlocked_ioctl = pantilt_unlocked_ioctl,
	.compat_ioctl = compat_ptr_ioctl,
	.read = pantilt_read,
	.poll = pantilt_poll,
	.write = pantilt_write,
};

static int __init pantilt_init(void)
{
	int ret;
	struct device *dev;

	ret = alloc_chrdev_region(&pantilt_devt, 0, 1, PANTILT_MOUNT);
	if (ret < 0) {
		pr_err(PANTILT_MOUNT ": alloc_chrdev_region failed: %d\n", ret);
		return ret;
	}

	mutex_init(&pantilt.lock);
	init_waitqueue_head(&pantilt.readq);
	init_waitqueue_head(&pantilt.writeq);
	INIT_KFIFO(pantilt.fifo);

	cdev_init(&pantilt.cdev, &pantilt_fops);

	ret = cdev_add(&pantilt.cdev, pantilt_devt, 1);
	if (ret) {
		pr_err(PANTILT_MOUNT ": cdev_add failed: %d\n", ret);
		goto err_region;
	}

	pantilt_class = class_create(PANTILT_MOUNT);
	if (IS_ERR(pantilt_class)) {
		ret = PTR_ERR(pantilt_class);
		pr_err(PANTILT_MOUNT ": class_create failed: %d\n", ret);
		goto err_cdev;
	}

	dev = device_create(pantilt_class, NULL, pantilt_devt, NULL, PANTILT_MOUNT);
	if (IS_ERR(dev)) {
		ret = PTR_ERR(dev);
		pr_err(PANTILT_MOUNT ": device_create failed: %d\n", ret);
		goto err_class;
	}

	pr_info(PANTILT_MOUNT ": hello world\n");
	pr_info(PANTILT_MOUNT ": major=%u minor=%u\n", MAJOR(pantilt_devt), MINOR(pantilt_devt));

	return 0;

err_class:
	class_destroy(pantilt_class);
err_cdev:
	cdev_del(&pantilt.cdev);
err_region:
	unregister_chrdev_region(pantilt_devt, 1);
	return ret;
}

static void __exit pantilt_exit(void)
{
	device_destroy(pantilt_class, pantilt_devt);
	class_destroy(pantilt_class);
	cdev_del(&pantilt.cdev);
	unregister_chrdev_region(pantilt_devt, 1);
	pr_info(PANTILT_MOUNT ": goodbye world\n");
}

module_init(pantilt_init);
module_exit(pantilt_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Ime Asamudo");
MODULE_DESCRIPTION("Pan-tilt mount driver");
