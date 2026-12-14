// SPDX-License-Identifier: GPL-2.0
/*
 * Drivers for on-board GPS chip.
 * This is a simple driver to turn on/off power and receive gps interrupt.
 */
#include "airoha_gps_driver.h"
#include "linux/hardirq.h"
#include "linux/mutex.h"
#include <linux/list.h>
#include <linux/atomic.h>
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/device/class.h>
#include <linux/errno.h>
#include <linux/fs.h>
#include <linux/gpio/consumer.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/kdev_t.h>
#include <linux/kernel.h>
#include <linux/ktime.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>
#include <linux/of_gpio.h>
#include <linux/platform_device.h>
#include <linux/pm_wakeup.h>
#include <linux/poll.h>
#include <linux/semaphore.h>
#include <linux/spinlock.h>
#include <linux/timer.h>
#include <linux/types.h>
#include <linux/uaccess.h>
#include <linux/version.h>
#include <linux/wait.h>
// Customer Defined

#define SUPPORT_IRQ_WAKEUP
#define DISABLE_WAKEUP_PIN_WHEN_POWERON
// #define SUPPORT_EDGE_TRIGGER
// #define USE_GPIOD_TO_IRQ
// Customer Defined End
#define GPS_MAJOR 3
#define GPS_MINOR 0
#define AIROHA_GPS_DEVICE_NAME "airoha_gps"
#define AIROHA_LOG_TAG "airoha_gps"
#define GPS_LOGD(format, ...) pr_info(AIROHA_LOG_TAG format, ##__VA_ARGS__)
#define GPS_LOGI(format, ...) pr_info(AIROHA_LOG_TAG format, ##__VA_ARGS__)
#define GPS_LOGW(format, ...) pr_warn(AIROHA_LOG_TAG format, ##__VA_ARGS__)
#define GPS_LOGE(format, ...) pr_err(AIROHA_LOG_TAG format, ##__VA_ARGS__)
#define UNUSED(obj) void(obj)

/* GLOBAL SYMBOL */

static int gps_interrupt;
static int pps_interrupt;
static dev_t gps_dev_number;
static struct class *gps_class;
struct cdev *gps_dev;
static struct airoha_gps_context s_airoha_gps_context = { 0 };
static DEFINE_SPINLOCK(gps_lock);
static DEFINE_MUTEX(gps_node_mutex);
// condition
static wait_queue_head_t gps_wait_queue;
static atomic_t s_interrupt_flag = ATOMIC_INIT(0);
static atomic_t open_num = ATOMIC_INIT(0);
static const struct of_device_id airoha_gps_match_table[] = {
	{ .compatible = "airoha,airoha-gps" },
	{}
};
static int airoha_gps_gpio_probe(struct platform_device *pdev);
static int airoha_gps_gpio_remove(struct platform_device *pdev);
static int airoha_gps_pdev_to_gps_devices(struct platform_device *pdev,
					  struct airoha_gps_device *gdevice);
static int register_airoha_gpio(struct platform_device *pdev,
				struct airoha_gps_device *gdevice);
static int unregister_airoha_gpio(struct platform_device *pdev,
				  struct airoha_gps_device *gdevice);
static int airoha_gps_wake_lock(void);
static int airoha_gps_wake_unlock(void);
static irqreturn_t gps_interrupt_proc_handler(int irq, void *data);
static irqreturn_t gps_interrupt_proc_threaded_fn(int n, void *args);
static irqreturn_t gps_pps_intr_proc(int n, void *args);
static unsigned int airoha_gps_poll(struct file *, poll_table *);
static struct platform_driver airoha_gps_platform_driver = {
	.probe = airoha_gps_gpio_probe,
	.remove = airoha_gps_gpio_remove,
	.driver = {
		.name = "airoha_gps",
		.of_match_table = airoha_gps_match_table,
	},
};
const int MSG_QUEUE_MAX_SIZE = 20;
/* GLOBAL SYMBOL END */
static int push_msg_irq(struct airoha_gps_msg_t *msg)
{
	int current_msg_num = 0;
	int current_queue_num = 0;
	unsigned long flags = 0;
	int push_res = 0;
	struct list_head *pos;
	struct airoha_gps_msg_t *front = NULL;
	spin_lock_irqsave(&gps_lock, flags);
	if (atomic_read(&open_num) > 0) {
		list_add(&(msg->node), &s_airoha_gps_context.msg_queue);
		s_airoha_gps_context.msg_num += 1;
		current_msg_num = s_airoha_gps_context.msg_num;
		if (s_airoha_gps_context.msg_num > MSG_QUEUE_MAX_SIZE) {
			GPS_LOGW("push_irq, queue full");
			front = list_first_entry_or_null(
				&s_airoha_gps_context.msg_queue,
				struct airoha_gps_msg_t, node);
			if (front != NULL) {
				list_del(&front->node);
				kfree(front);
			}
			s_airoha_gps_context.msg_num -= 1;
			push_res = -1;
		} else {
			atomic_inc(&s_interrupt_flag);
		}
		// Get list size
		list_for_each(pos, &s_airoha_gps_context.msg_queue) {
			current_queue_num++;
		}
		GPS_LOGD("push_irq, cmsg=%d,cqueue=%d\n", current_msg_num,
			 current_queue_num);
		if (current_msg_num != current_queue_num) {
			GPS_LOGE(
				"push_irq, queue size error: cmsg=%d,cqueue=%d\n",
				current_msg_num, current_queue_num);
		}
	} else {
		push_res = -1;
		kfree(msg);
		GPS_LOGE("push_irq reject, no user use");
	}

	spin_unlock_irqrestore(&gps_lock, flags);
	return push_res;
}
static void clear_msg(void)
{
	unsigned long flags;
	int num = 0;
	struct airoha_gps_msg_t *entry, *tmp;

	spin_lock_irqsave(&gps_lock, flags);
	list_for_each_entry_safe(entry, tmp, &s_airoha_gps_context.msg_queue,
				 node) {
		list_del(&entry->node);
		kfree(entry);
		num++;
	}
	s_airoha_gps_context.msg_num = 0;
	GPS_LOGI("Clear %d message, empty=%d", num,
		 list_empty(&s_airoha_gps_context.msg_queue));
	atomic_set(&s_interrupt_flag, 0);
	spin_unlock_irqrestore(&gps_lock, flags);
}
static int get_msg_num_no_lock(void)
{
	int num = 0;
	struct airoha_gps_msg_t *entry, *tmp;

	list_for_each_entry_safe(entry, tmp, &s_airoha_gps_context.msg_queue,
				 node) {
		num++;
	}

	return num;
}
static int airoha_gps_open(struct inode *inode, struct file *file_p)
{
	mutex_lock(&gps_node_mutex);
	atomic_inc(&open_num);
	mutex_unlock(&gps_node_mutex);
	GPS_LOGD("gps_open,count:%d\n", atomic_read(&open_num));
	return 0;
}
static int airoha_gps_release(struct inode *inode, struct file *file_p)
{
	mutex_lock(&gps_node_mutex);
	atomic_dec_if_positive(&open_num);
	if (s_airoha_gps_context.gps_device.pps_irq > 0) {
		synchronize_irq(s_airoha_gps_context.gps_device.pps_irq);
	}
	if (s_airoha_gps_context.gps_device.gps_irq > 0) {
		synchronize_irq(s_airoha_gps_context.gps_device.gps_irq);
	}
	GPS_LOGD("gps_release,count:%d\n", atomic_read(&open_num));
	if (atomic_read(&open_num) <= 0) {
		clear_msg();
	}
	mutex_unlock(&gps_node_mutex);
	return 0;
}
unsigned int airoha_gps_poll(struct file *flip, poll_table *table)
{
	unsigned int mask = 0;
	int interrupt_num = 0;

	// GPS_LOGD("airoha_gps_poll");
	poll_wait(flip, &gps_wait_queue, table);
	interrupt_num = atomic_read(&s_interrupt_flag);
	if (interrupt_num > 0)
		mask |= POLLIN | POLLRDNORM; /* fd is readable */
	return mask;
}
/**
 * @brief upper layer call read in blocking io to get status
 * Do not call read in different function in the same time
 *
 */
#define READ_BUFFER_LENGTH 64
static ssize_t airoha_gps_read(struct file *file_p, char __user *user,
			       size_t len, loff_t *offset)
{
	int result = 0;
	unsigned long copy_len = 0;
	unsigned long copy_result = 0;
	unsigned long flags;
	char buffer[READ_BUFFER_LENGTH] = { 0 };
	int intr_num = 0;
	struct airoha_gps_msg_t msg;
	int queue_size = 0;
	const char *token = "UNKNOWN";

	memset(&msg, 0, sizeof(msg));
	msg.boot_time = 0;
	msg.type = AIROHA_GPS_MSG_TYPE_UNKNOWN;
	intr_num = atomic_read(&s_interrupt_flag);
	if (intr_num == 0 && file_p->f_flags & O_NONBLOCK)
		return -EAGAIN;

	result = wait_event_interruptible(gps_wait_queue,
					  atomic_read(&s_interrupt_flag) > 0);
	if (result)
		return -1;
	spin_lock_irqsave(&gps_lock, flags);
	if (!list_empty(&s_airoha_gps_context.msg_queue)) {
		struct airoha_gps_msg_t *front = list_first_entry_or_null(
			&s_airoha_gps_context.msg_queue,
			struct airoha_gps_msg_t, node);
		if (front != NULL) {
			msg.boot_time = front->boot_time;
			msg.type = front->type;
			msg.level = front->level;
			list_del(&front->node);
			kfree(front);
			s_airoha_gps_context.msg_num--;
		}
	} else {
		GPS_LOGW("GPS int with empty queue");
	}
	queue_size = get_msg_num_no_lock();
	spin_unlock_irqrestore(&gps_lock, flags);
	if (msg.type == AIROHA_GPS_MSG_TYPE_PPS)
		token = "PPS";
	else if (msg.type == AIROHA_GPS_MSG_TYPE_WAKEUP)
		token = "INT";

	if (len > sizeof(buffer))
		copy_len = sizeof(buffer);
	else
		copy_len = len;
	result = snprintf(buffer, copy_len, "%s %d %lld %d %d %d\n", token,
			  msg.type, (long long)msg.boot_time, queue_size,
			  s_airoha_gps_context.msg_num, msg.level);
	if (result < 0) {
		GPS_LOGE("snprintf failed, result = %d\n", result);
	}

	copy_result = copy_to_user(user, buffer, copy_len);
	if (copy_result != 0) {
		GPS_LOGW("copy_to_user failed, copy_result = %lu\n",
			 copy_result);
	}
	atomic_dec_if_positive(&s_interrupt_flag);
	return len;
}
static ssize_t airoha_gps_write(struct file *file_p, const char __user *user,
				size_t len, loff_t *offset)
{
	char buffer[READ_BUFFER_LENGTH] = { 0 };
	int result = 0;
	int copy_len;
	int ret;

	if (len > (sizeof(buffer) - 1))
		copy_len = sizeof(buffer) - 1;
	else
		copy_len = len;

	result = copy_from_user(buffer, user, copy_len);
	buffer[sizeof(buffer) - 1] = 0;
	if (strstr(buffer, "OPEN") != NULL) {
		gps_chip_enable(1);
	} else if (strstr(buffer, "CLOSE") != NULL) {
		gps_chip_enable(0);
	} else if (strstr(buffer, "DI") != NULL) {
		ret = gpiod_direction_output(
			s_airoha_gps_context.gps_device.wakeup_gps_gpio, 1);
		GPS_LOGD("DI, ret = %d\n", ret);
	} else if (strstr(buffer, "DF") != NULL) {
		ret = gpiod_direction_output(
			s_airoha_gps_context.gps_device.wakeup_gps_gpio, 0);
		GPS_LOGD("DF, ret = %d\n", ret);
	} else if (strstr(buffer, "LOCKWA") != NULL) {
		airoha_gps_wake_lock();
	} else if (strstr(buffer, "UNLOCK") != NULL) {
		airoha_gps_wake_unlock();
	}
	return copy_len;
}
static int airoha_gps_gpio_probe(struct platform_device *pdev)
{
	GPS_LOGD("%s %p\n", __func__, pdev);
	s_airoha_gps_context.dev = &(pdev->dev);
	airoha_gps_pdev_to_gps_devices(pdev, &s_airoha_gps_context.gps_device);
	register_airoha_gpio(pdev, &s_airoha_gps_context.gps_device);
	if (!s_airoha_gps_context.dev)
		GPS_LOGE("platform devices do not contains dev");

	device_init_wakeup(s_airoha_gps_context.dev, 1);
	device_wakeup_enable(s_airoha_gps_context.dev);
	(void)pdev;
	return 0;
}
static int airoha_gps_gpio_remove(struct platform_device *pdev)
{
	unregister_airoha_gpio(pdev, &s_airoha_gps_context.gps_device);
	return 0;
}
static int airoha_free_gpio(struct gpio_desc *desc)
{
	if (!IS_ERR(desc) && desc != NULL)
		devm_gpiod_put(s_airoha_gps_context.dev, desc);
	return 0;
}
int airoha_gps_pdev_to_gps_devices(struct platform_device *pdev,
				   struct airoha_gps_device *gdevice)
{
	// find host wakeup 3335(GPIO26) FALLING_DOWN_TRIGGER
	struct device_node *airoha_gps_node = pdev->dev.of_node;
	int err;
	GPS_LOGD("convert gpio settings...");

	err = 0;

	gdevice->wakeup_gps_gpio =
		devm_gpiod_get(&pdev->dev, "wakeup-gps", GPIOD_OUT_LOW);
	err = err | (IS_ERR(gdevice->wakeup_gps_gpio)
		     << AIROHA_GPS_GPIO_BIT_WAKEUP_GPS);
	if (!IS_ERR(gdevice->wakeup_gps_gpio))
		gdevice->has_wakeup_gps_gpio = 1;

	gdevice->wakeup_host_gpio =
		devm_gpiod_get(&pdev->dev, "wakeup-host", GPIOD_IN);
	err = err | (IS_ERR(gdevice->wakeup_host_gpio)
		     << AIROHA_GPS_GPIO_BIT_WAKEUP_HOST);
	if (!IS_ERR(gdevice->wakeup_host_gpio))
		gdevice->has_wakeup_host_gpio = 1;

	gdevice->chip_ldo_gpio =
		devm_gpiod_get(&pdev->dev, "pwr", GPIOD_OUT_LOW);

	err = err | (IS_ERR(gdevice->chip_ldo_gpio) << AIROHA_GPS_GPIO_BIT_PWR);
	if (!IS_ERR(gdevice->chip_ldo_gpio))
		gdevice->has_pwr_gpio = 1;
	gdevice->pps_gpio = devm_gpiod_get(&pdev->dev, "pps", GPIOD_IN);
	if (!IS_ERR(gdevice->pps_gpio))
		gdevice->has_pps_gpio = 1;
	err = err | (IS_ERR(gdevice->pps_gpio) << AIROHA_GPS_GPIO_BIT_PPS);
	if (!IS_ERR(gdevice->pps_gpio))
		gdevice->has_pps_gpio = 1;
	GPS_LOGI("Has PWR GPIO: %d", gdevice->has_pwr_gpio);
	GPS_LOGI("Has WAKEUP-HOST GPIO: %d", gdevice->has_wakeup_host_gpio);
	GPS_LOGI("Has WAKEUP-GPS GPIO: %d", gdevice->has_wakeup_gps_gpio);
	GPS_LOGI("Has PPS GPIO: %d", gdevice->has_pps_gpio);
	if (err) {
		GPS_LOGE("init gpio error: %x %p|%p|%p\n", err,
			 gdevice->wakeup_gps_gpio, gdevice->wakeup_host_gpio,
			 gdevice->chip_ldo_gpio);
	}
	gdevice->wakeup_duration_ms = -1;
	of_property_read_u32(airoha_gps_node, "lock-sleep-ms",
			     &gdevice->wakeup_duration_ms);
	GPS_LOGD("GPIO: %p|%p|%p wakeup duration %d ms", gdevice->chip_ldo_gpio,
		 gdevice->wakeup_gps_gpio, gdevice->wakeup_host_gpio,
		 gdevice->wakeup_duration_ms);
	if (gdevice->has_wakeup_host_gpio) {
#ifdef USE_GPIOD_TO_IRQ
		gps_interrupt = gpiod_to_irq(gdevice->wakeup_host_gpio);
#else
		gps_interrupt = platform_get_irq_byname(pdev, "gps");
#endif
		GPS_LOGD("GPS IRQ= %d", gps_interrupt);
		err = devm_request_threaded_irq(
			&(pdev->dev), gps_interrupt, gps_interrupt_proc_handler,
			gps_interrupt_proc_threaded_fn,
#ifdef SUPPORT_EDGE_TRIGGER
			IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING |
				IRQF_ONESHOT,
#else
			IRQF_TRIGGER_RISING | IRQF_ONESHOT,
#endif
			"airoha_gps_interrupt", NULL);
		if (err)
			dev_err(&pdev->dev, "Request IRQ Error: %d", err);

		gdevice->gps_irq = gps_interrupt;
#ifdef SUPPORT_IRQ_WAKEUP
		err = enable_irq_wake(gps_interrupt);
		if (err) {
			dev_err(&pdev->dev, "Request IRQ(%d) Wakeup Error: %d",
				gdevice->gps_irq, err);
			// return err;
		}
#endif
	}
	if (gdevice->has_pps_gpio) {
#ifdef USE_GPIOD_TO_IRQ
		pps_interrupt = gpiod_to_irq(gdevice->pps_gpio);
#else
		pps_interrupt = platform_get_irq_byname(pdev, "pps");
#endif
		GPS_LOGD("PPS IRQ= %d", pps_interrupt);
		err = devm_request_irq(&(pdev->dev), pps_interrupt,
				       gps_pps_intr_proc, IRQF_TRIGGER_RISING,
				       "airoha_pps_interrupt", NULL);
		if (err)
			dev_err(&pdev->dev, "Request IRQ Error: %d", err);

		gdevice->pps_irq = pps_interrupt;
	}
	gdevice->valid = 1;
	return 0;
}
static const struct file_operations gps_cdev_ops = {
	.open = airoha_gps_open,
	.write = airoha_gps_write,
	.read = airoha_gps_read,
	.release = airoha_gps_release,
	.poll = airoha_gps_poll,
	.owner = THIS_MODULE,
};
int register_airoha_gpio(struct platform_device *pdev,
			 struct airoha_gps_device *gdevice)
{
	int result;

	if (!gdevice->valid) {
		GPS_LOGE("Device invalid!!\n");
		return -1;
	}
	gps_dev = NULL;
	GPS_LOGD("====GPIO init done!!======\n");
	GPS_LOGD("====Device init...\n");
	result = alloc_chrdev_region(&gps_dev_number, 0, 1, "airoha_gps_dev");
	if (result < 0) {
		return result;
	}
	gps_dev = cdev_alloc();
	if (!gps_dev) {
		GPS_LOGD("cdev alloc error!\n");
		return -EPERM;
	}
	gps_dev->owner = THIS_MODULE;
	gps_dev->ops = &gps_cdev_ops;
	cdev_init(gps_dev, &gps_cdev_ops);
	result = cdev_add(gps_dev, gps_dev_number, 1);
	if (result < 0) {
		return result;
	}
// checkpatch.pl may report warning here. To fix this, please merge the specified code block based on your linux version.
#if KERNEL_VERSION(6, 4, 0) >= LINUX_VERSION_CODE
	gps_class = class_create(THIS_MODULE, AIROHA_GPS_DEVICE_NAME);
#else
	gps_class = class_create(AIROHA_GPS_DEVICE_NAME);
#endif
	device_create(gps_class, NULL, gps_dev_number, 0,
		      AIROHA_GPS_DEVICE_NAME);
	GPS_LOGD("====Device init Done\n");
	GPS_LOGD("Please check /dev/%s\n", AIROHA_GPS_DEVICE_NAME);
	GPS_LOGD("Wait....\n");
	return 0;
}
int unregister_airoha_gpio(struct platform_device *pdev,
			   struct airoha_gps_device *gdevice)
{
	if (gdevice->has_wakeup_host_gpio) {
		if (gdevice->gps_irq > 0) {
			disable_irq(gdevice->gps_irq);
			devm_free_irq(&(pdev->dev), gdevice->gps_irq, NULL);
		}
		airoha_free_gpio(gdevice->wakeup_host_gpio);
	}

	if (gdevice->has_pwr_gpio)
		airoha_free_gpio(gdevice->chip_ldo_gpio);

	if (gdevice->has_wakeup_gps_gpio)
		airoha_free_gpio(gdevice->wakeup_gps_gpio);
	if (gdevice->has_pps_gpio) {
		if (gdevice->pps_irq > 0) {
			disable_irq(gdevice->pps_irq);
			devm_free_irq(&(pdev->dev), gdevice->pps_irq, NULL);
		}
		airoha_free_gpio(gdevice->pps_gpio);
	}
	return 0;
}
static irqreturn_t gps_interrupt_proc_handler(int irq, void *data)
{
	return atomic_read(&open_num) > 0 ? IRQ_WAKE_THREAD : IRQ_HANDLED;
}

irqreturn_t gps_interrupt_proc_threaded_fn(int n, void *args)
{
	struct airoha_gps_msg_t *msg;
	// GPS_LOGD("gps interrupt proc");
	if (atomic_read(&open_num) > 0) {
		msg = kzalloc(sizeof(*msg), GFP_ATOMIC);
		if (msg != NULL) {
			memset(msg, 0, sizeof(*msg));
			msg->boot_time = (int64_t)ktime_get_boottime();
			msg->type = AIROHA_GPS_MSG_TYPE_WAKEUP;
			msg->level = gpiod_get_value_cansleep(
				s_airoha_gps_context.gps_device
					.wakeup_host_gpio);
			// GPS_LOGD("airoha gpio interrupt");
			pm_wakeup_event(s_airoha_gps_context.dev,
					s_airoha_gps_context.gps_device
						.wakeup_duration_ms);
			push_msg_irq(msg);
			wake_up_interruptible(&gps_wait_queue);
		}
	}

	return IRQ_HANDLED;
}
irqreturn_t gps_pps_intr_proc(int n, void *args)
{
	// GPS_LOGD("gps pps interrupt proc");
	struct airoha_gps_msg_t *msg;

	if (atomic_read(&open_num) > 0) {
		GPS_LOGD("user open");
		msg = kzalloc(sizeof(*msg), GFP_ATOMIC);
		if (msg != NULL) {
			msg->boot_time = (int64_t)ktime_get_boottime();
			msg->type = AIROHA_GPS_MSG_TYPE_PPS;
			// GPS_LOGD("airoha gpio interrupt");
			pm_wakeup_event(s_airoha_gps_context.dev,
					s_airoha_gps_context.gps_device
						.wakeup_duration_ms);
			push_msg_irq(msg);
			wake_up_interruptible(&gps_wait_queue);
		}
	}

	return IRQ_HANDLED;
}
static int airoha_gps_init(void)
{
	// Init wait queue
	init_waitqueue_head(&gps_wait_queue);
	GPS_LOGW("====GPIO init Begin V20251223 17:00======\n");
	memset(&s_airoha_gps_context, 0, sizeof(s_airoha_gps_context));
	INIT_LIST_HEAD(&s_airoha_gps_context.msg_queue);
	platform_driver_register(&airoha_gps_platform_driver);
	return 0;
}
static void airoha_gps_exit(void)
{
	device_destroy(gps_class, gps_dev_number);
	class_destroy(gps_class);
	unregister_chrdev_region(gps_dev_number, 1);
	platform_driver_unregister(&airoha_gps_platform_driver);
	GPS_LOGD("====gps driver exit======\n");
	GPS_LOGD("[airoha_gps] exit!\n");
}
#define CHIPEN_SLEEP_MS 20
// Common Api
static int gps_chip_enable(bool enable)
{
	int ret = 0;

	if (!s_airoha_gps_context.gps_device.has_pwr_gpio)
		return -EINVAL;

	if (enable) {
#ifdef DISABLE_WAKEUP_PIN_WHEN_POWERON
		if (s_airoha_gps_context.gps_device.has_wakeup_host_gpio) {
			disable_irq(s_airoha_gps_context.gps_device.gps_irq);
			gpiod_direction_output(
				s_airoha_gps_context.gps_device.wakeup_host_gpio,
				0);
			msleep(CHIPEN_SLEEP_MS);
		}
#endif
		ret = gpiod_direction_output(
			s_airoha_gps_context.gps_device.chip_ldo_gpio, 1);
		GPS_LOGD(
			"%s(true), ret = %d, gpio_get_value(ldo) =%d\n",
			__func__, ret,
			gpiod_get_value_cansleep(
				s_airoha_gps_context.gps_device.chip_ldo_gpio));
#ifdef DISABLE_WAKEUP_PIN_WHEN_POWERON
		if (s_airoha_gps_context.gps_device.has_wakeup_host_gpio) {
			msleep(CHIPEN_SLEEP_MS);
			gpiod_direction_input(s_airoha_gps_context.gps_device
						      .wakeup_host_gpio);
			enable_irq(s_airoha_gps_context.gps_device.gps_irq);
#ifdef SUPPORT_IRQ_WAKEUP
			enable_irq_wake(
				s_airoha_gps_context.gps_device.gps_irq);
		}
#endif
#endif
	} else {
		ret = gpiod_direction_output(
			s_airoha_gps_context.gps_device.chip_ldo_gpio, 0);
		GPS_LOGD(
			"%s(false), ret = %d, gpio_get_value(ldo) =%d\n",
			__func__, ret,
			gpiod_get_value_cansleep(
				s_airoha_gps_context.gps_device.chip_ldo_gpio));
	}

	return 0;
}
int airoha_gps_wake_lock(void)
{
	pm_stay_awake(s_airoha_gps_context.dev);
	return 0;
}
int airoha_gps_wake_unlock(void)
{
	pm_relax(s_airoha_gps_context.dev);
	return 0;
}
MODULE_LICENSE("GPL");
module_init(airoha_gps_init);
module_exit(airoha_gps_exit);
