/*
 * gpu_clock_control.c -- a clock control interface for the sgs2/3
 *
 *  Copyright (C) 2011 Michael Wodkins
 *  twitter - @xdanetarchy
 *  XDA-developers - netarchy
 *  modified by gokhanmoral
 *
 *  Modified by Andrei F. for Galaxy S3 / Perseus kernel (June 2012)
 *
 *  This program is free software; you can redistribute  it and/or modify it
 *  under  the terms of the GNU General Public License as published by the
 *  Free Software Foundation;
 *
 */

#include <linux/platform_device.h>
#include <linux/miscdevice.h>

#include "gpu_clock_control.h"

#define GPU_MAX_CLOCK 800
#define GPU_MIN_CLOCK 10
#define MAX_MALI_STEPS 5

typedef struct mali_dvfs_tableTag{
    unsigned int clock;
    unsigned int freq;
    unsigned int vol;
    unsigned int downthreshold;
    unsigned int upthreshold;
}mali_dvfs_table;

/*
 * The table has MALI_DVFS_STEPS entries: 5 on the 4212/4412 but 3 on the
 * 4210. Only touch the entries that exist; this file used to assume 5.
 */
extern mali_dvfs_table mali_dvfs[];
extern const unsigned int mali_dvfs_steps;

static ssize_t gpu_clock_show(struct device *dev, struct device_attribute *attr, char *buf) {
        unsigned int i;
        ssize_t len = 0;

        for (i = 0; i < mali_dvfs_steps; i++)
                len += sprintf(buf + len, "Step%u: %u\n", i, mali_dvfs[i].clock);
        for (i = 0; i + 1 < mali_dvfs_steps; i++)
                len += sprintf(buf + len, "Threshold%u-%u/up-down: %u%% %u%%\n", i, i + 1,
                               mali_dvfs[i].upthreshold, mali_dvfs[i + 1].downthreshold);
        return len;
}

/*
 * "up0% down1% up1% down2% ..." sets the thresholds between the steps,
 * "clk0 clk1 ..." sets the clocks; both need one value per step (pair).
 */
static ssize_t gpu_clock_store(struct device *dev, struct device_attribute *attr,
                               const char *buf, size_t count) {
        int g[(MAX_MALI_STEPS - 1) * 2];
        unsigned int i, steps = mali_dvfs_steps;
        int ret;

        if (steps > MAX_MALI_STEPS)
                return -EINVAL;

        ret = sscanf(buf, "%d%% %d%% %d%% %d%% %d%% %d%% %d%% %d%%",
                     &g[0], &g[1], &g[2], &g[3], &g[4], &g[5], &g[6], &g[7]);
        if (ret == (int)(steps - 1) * 2) {
                for (i = 0; i < (steps - 1) * 2; i++)
                        if (g[i] < 0 || g[i] > 100)
                                return -EINVAL;
                for (i = 0; i + 1 < steps; i++) {
                        mali_dvfs[i].upthreshold = g[i * 2];
                        mali_dvfs[i + 1].downthreshold = g[i * 2 + 1];
                }
                return count;
        }

        ret = sscanf(buf, "%d %d %d %d %d", &g[0], &g[1], &g[2], &g[3], &g[4]);
        if (ret != (int)steps)
                return -EINVAL;

        /* safety floor and ceiling - netarchy */
        for (i = 0; i < steps; i++) {
                if (g[i] < GPU_MIN_CLOCK)
                        g[i] = GPU_MIN_CLOCK;
                else if (g[i] > GPU_MAX_CLOCK)
                        g[i] = GPU_MAX_CLOCK;
                mali_dvfs[i].clock = g[i];
        }

        return count;
}


static DEVICE_ATTR(gpu_control, S_IRUGO | S_IWUSR, gpu_clock_show, gpu_clock_store);

static struct attribute *gpu_clock_control_attributes[] = {
        &dev_attr_gpu_control.attr,
        NULL
};

static struct attribute_group gpu_clock_control_group = {
        .attrs = gpu_clock_control_attributes,
};

static struct miscdevice gpu_clock_control_device = {
        .minor = MISC_DYNAMIC_MINOR,
        .name = "gpu_clock_control",
};

void gpu_clock_control_start()
{
        printk("Initializing gpu clock control interface\n");

        misc_register(&gpu_clock_control_device);
        if (sysfs_create_group(&gpu_clock_control_device.this_device->kobj,
                                &gpu_clock_control_group) < 0) {
                printk("%s sysfs_create_group failed\n", __FUNCTION__);
                pr_err("Unable to create group for %s\n", gpu_clock_control_device.name);
        }
}
