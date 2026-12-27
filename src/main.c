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

static const struct pwm_dt_spec pwm_led0 = PWM_DT_SPEC_GET(DT_ALIAS(pwm_led0));

int main(void)
{

	printk("PWM-based blinky\n");

	if (!pwm_is_ready_dt(&pwm_led0))
	{
		printk("Error: PWM device %s is not ready\n",
			   pwm_led0.dev->name);
		return 0;
	}

	printk("Calibrating for channel %d...\n", pwm_led0.channel);
	int period = pwm_led0.period;
	int pulse = period / 2;
	int ret = pwm_set_dt(&pwm_led0, period, pulse);
	if (ret)
	{
		printk("Error: PWM device ");
		return 0;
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
