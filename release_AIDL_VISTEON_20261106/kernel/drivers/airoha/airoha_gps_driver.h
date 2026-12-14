/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Drivers for on-board GPS chip.
 * This is a simple driver to turn on/off power and receive gps interrupt.
 */
#ifndef _AIROHA_GPS_DRIVER_H
#define _AIROHA_GPS_DRIVER_H


#include <linux/gpio/consumer.h>
#include <linux/cdev.h>
#include <linux/mod_devicetable.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/interrupt.h>
#include <linux/types.h>
#include <linux/list.h>

static int airoha_gps_open(struct inode *inode, struct file *file_p);
static ssize_t airoha_gps_read(struct file *file_p, char __user *user,
			       size_t len, loff_t *offset);
static ssize_t airoha_gps_write(struct file *file_p, const char __user *user,
				size_t len, loff_t *offset);
static int airoha_gps_init(void);
static void airoha_gps_exit(void);
//Common API
static int gps_chip_enable(bool enable);

//END of API
enum {
	AIROHA_GPS_MSG_TYPE_UNKNOWN,
	AIROHA_GPS_MSG_TYPE_WAKEUP,
	AIROHA_GPS_MSG_TYPE_PPS,
};
enum {
	AIROHA_GPS_GPIO_BIT_WAKEUP_GPS = 0,
	AIROHA_GPS_GPIO_BIT_WAKEUP_HOST,
	AIROHA_GPS_GPIO_BIT_PWR,
	AIROHA_GPS_GPIO_BIT_PPS
};
struct airoha_gps_msg_t {
	struct list_head node;
	int type;
	int64_t boot_time;
	int level;
};

struct airoha_gps_device {
	struct gpio_desc *chip_ldo_gpio;
	struct gpio_desc *wakeup_gps_gpio;
	struct gpio_desc *wakeup_host_gpio;
	struct gpio_desc *pps_gpio;
	char has_pwr_gpio;
	char has_wakeup_gps_gpio;
	char has_wakeup_host_gpio;
	char has_pps_gpio;
	uint32_t wakeup_duration_ms;
	int gps_irq;
	int pps_irq;
	char valid;
};

struct airoha_gps_context {
	struct airoha_gps_device gps_device;
	struct device *dev;
	struct list_head msg_queue;
	int msg_num;
};

#endif
