/*
 * Copyright (c) 2016 Intel Corporation
 * Copyright (c) 2020 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/storage/disk_access.h>
#include <zephyr/fs/fs.h>
#include <ff.h>
#include <stdlib.h>
#include <string.h>

static const struct pwm_dt_spec pwm_led0 = PWM_DT_SPEC_GET(DT_ALIAS(pwm_led0));

static FATFS fat_fs;
static struct fs_mount_t mp = {
	.type = FS_FATFS,
	.fs_data = &fat_fs,
	.mnt_point = "/SD:",
};

#define TEST_FILE_SIZE 10000000
#define SEGMENT_SIZE 128
#define TOTAL_READS 5000
#define NUM_BLOCKS (TEST_FILE_SIZE / SEGMENT_SIZE)

int main(void)
{
	printk("SD Card Random Read Benchmark App\n");

	if (!pwm_is_ready_dt(&pwm_led0))
	{
		printk("Error: PWM device %s is not ready\n",
			   pwm_led0.dev->name);
	}
	else
	{
		int period = pwm_led0.period;
		pwm_set_dt(&pwm_led0, period, period / 4);
	}

	for (int its = 0; its < 3; its++)
	{
		// 500 ms
		k_sleep(K_MSEC(500));
		pwm_set_dt(&pwm_led0, pwm_led0.period, pwm_led0.period);
		k_sleep(K_MSEC(500));
		pwm_set_dt(&pwm_led0, pwm_led0.period, 0);
	}
	// Initialize the SD card
	int ret = fs_mount(&mp);
	if (ret != 0)
	{
		printk("Failed to mount SD card (%d)\n", ret);
		return ret;
	}
	printk("SD card mounted successfully at /SD:\n");

	struct fs_file_t file;
	fs_file_t_init(&file);

	// Check / create test.tst (10,000,000 bytes)
	ret = fs_open(&file, "/SD:/test.tst", FS_O_READ);
	if (ret != 0)
	{
		printk("test.tst not found, creating 10,000,000 byte test file...\n");
		ret = fs_open(&file, "/SD:/test.tst", FS_O_CREATE | FS_O_WRITE);
		if (ret == 0)
		{
			char chunk[512];
			memset(chunk, 0x55, sizeof(chunk));
			size_t written = 0;
			while (written < TEST_FILE_SIZE)
			{
				size_t to_write = sizeof(chunk);
				if (written + to_write > TEST_FILE_SIZE)
				{
					to_write = TEST_FILE_SIZE - written;
				}
				ssize_t w = fs_write(&file, chunk, to_write);
				if (w <= 0)
				{
					break;
				}
				written += w;
			}
			fs_close(&file);
			printk("Created test.tst successfully (%zu bytes)\n", written);
			ret = fs_open(&file, "/SD:/test.tst", FS_O_READ);
		}
	}

	if (ret != 0)
	{
		printk("Failed to open test.tst (%d)\n", ret);
		return ret;
	}

	printk("Starting random read benchmark (%d reads of %d bytes, aligned to 128-byte blocks)...\n",
		   TOTAL_READS, SEGMENT_SIZE);

	// Seed random number generator with uptime
	srand(k_uptime_get_32());

	char buf[SEGMENT_SIZE];
	uint32_t min_time_us = UINT32_MAX;
	uint32_t max_time_us = 0;
	uint64_t total_time_us = 0;
	int successful_reads = 0;

	for (int i = 0; i < TOTAL_READS; i++)
	{
		int block_idx = rand() % NUM_BLOCKS;
		off_t offset = (off_t)block_idx * SEGMENT_SIZE;

		ret = fs_seek(&file, offset, FS_SEEK_SET);
		if (ret < 0)
		{
			continue;
		}

		uint32_t start_cyc = k_cycle_get_32();
		ssize_t n = fs_read(&file, buf, SEGMENT_SIZE);
		uint32_t end_cyc = k_cycle_get_32();

		if (n == SEGMENT_SIZE)
		{
			uint32_t duration_us = k_cyc_to_us_floor32(end_cyc - start_cyc);
			total_time_us += duration_us;

			if (duration_us < min_time_us)
			{
				min_time_us = duration_us;
			}
			if (duration_us > max_time_us)
			{
				max_time_us = duration_us;
			}
			successful_reads++;
		}
	}

	fs_close(&file);

	uint32_t avg_time_us = (successful_reads > 0) ? (uint32_t)(total_time_us / successful_reads) : 0;

	printk("\n=== SD Card Read Benchmark Results ===\n");
	printk("Total Attempted Reads: %d\n", TOTAL_READS);
	printk("Successful Reads:      %d\n", successful_reads);
	printk("Min Segment Read Time: %u us\n", min_time_us == UINT32_MAX ? 0 : min_time_us);
	printk("Max Segment Read Time: %u us\n", max_time_us);
	printk("Avg Segment Read Time: %u us\n", avg_time_us);
	printk("======================================\n");

	while (1)
	{
		// 500 ms
		k_sleep(K_MSEC(500));
		pwm_set_dt(&pwm_led0, pwm_led0.period, pwm_led0.period);
		k_sleep(K_MSEC(500));
		pwm_set_dt(&pwm_led0, pwm_led0.period, 0);
	}
	return 0;
}
