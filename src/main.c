/*
 * Copyright (c) 2016 Intel Corporation
 * Copyright (c) 2020 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: Apache-2.0
 */

/**
 * @file Sample app to demonstrate PWM.
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
// SD Memory access
#include <zephyr/storage/disk_access.h>
#include <zephyr/fs/fs.h>
#include <ff.h>

static const struct pwm_dt_spec pwm_led0 = PWM_DT_SPEC_GET(DT_ALIAS(pwm_led0));

static FATFS fat_fs;
static struct fs_mount_t mp = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
	.mnt_point = "/SD:",
};

int main(void)
{

	printk("PWM-based blinky\n");

	if (!pwm_is_ready_dt(&pwm_led0))
	{
		printk("Error: PWM device %s is not ready\n",
			   pwm_led0.dev->name);
		return 0;
	}

	// Initialize the PWM
	int period = pwm_led0.period;
	int pulse = 0;
	int ret = pwm_set_dt(&pwm_led0, period, pulse);
	if (ret)
	{
		printk("Error: PWM device ");
		return 0;
	}
	// Initialize the SD card
	ret = fs_mount(&mp);
	if (ret != 0)
	{
		printk("Failed to mount SD card (%d)\n", ret);
		return ret;
	}

	struct fs_file_t file;
	fs_file_t_init(&file);

	ret = fs_open(&file, "/SD:/nihao.txt", FS_O_READ);
	if (ret == 0)
	{
		printk("SD card file opened!");
		char buf[128];
		ssize_t n = fs_read(&file, buf, sizeof(buf) - 1);
		if (n > 0)
		{
			buf[n] = '\0';
			printk("File contents:\n%s\n", buf);
		}
		fs_close(&file);
	}
	else
	{
		printk("Failed to open file (%d)\n", ret);
	}

	while (1)
	{
		pulse = 0 * period / 4;
		pwm_set_dt(&pwm_led0, period, pulse);
		k_sleep(K_MSEC(500));

		pulse = period / 2;
		pwm_set_dt(&pwm_led0, period, pulse);
		k_sleep(K_MSEC(500));
	}
	return 0;
}
