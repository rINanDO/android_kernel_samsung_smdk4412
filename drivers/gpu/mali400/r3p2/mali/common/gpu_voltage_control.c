/*
 * gpu_voltage_control.c -- gpu voltage control interface for the sgs2/3
 *
 *  Copyright (C) 2011 Michael Wodkins
 *  twitter - @xdanetarchy
 *  XDA-developers - netarchy
 *
 *  Modified for SiyahKernel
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

#include "gpu_voltage_control.h"

#define MIN_VOLTAGE_GPU  500000
#define MAX_VOLTAGE_GPU 1300000
#define MAX_MALI_STEPS 5

typedef struct mali_dvfs_tableTag{
    unsigned int clock;
    unsigned int freq;
    unsigned int vol;
    unsigned int downthreshold;
    unsigned int upthreshold;
}mali_dvfs_table;

/* MALI_DVFS_STEPS entries: 3 on the 4210, so don't assume 5 */
extern mali_dvfs_table mali_dvfs[];
extern const unsigned int mali_dvfs_steps;

static ssize_t gpu_voltage_show(struct device *dev, struct device_attribute *attr, char *buf) {
        unsigned int i;
        ssize_t len = 0;

        for (i = 0; i < mali_dvfs_steps; i++)
                len += sprintf(buf + len, "Step%u: %u\n", i + 1, mali_dvfs[i].vol);
        return len;
}

static ssize_t gpu_voltage_store(struct device *dev, struct device_attribute *attr, const char *buf,
                                                                        size_t count) {
        int gv[MAX_MALI_STEPS];
        unsigned int i, steps = mali_dvfs_steps;
        int ret;

        if (steps > MAX_MALI_STEPS)
                return -EINVAL;

        ret = sscanf(buf, "%d %d %d %d %d", &gv[0], &gv[1], &gv[2], &gv[3], &gv[4]);
        if (ret != (int)steps)
                return -EINVAL;

        /* safety floor and ceiling - netarchy */
        for (i = 0; i < steps; i++) {
                if (gv[i] < MIN_VOLTAGE_GPU)
                        gv[i] = MIN_VOLTAGE_GPU;
                else if (gv[i] > MAX_VOLTAGE_GPU)
                        gv[i] = MAX_VOLTAGE_GPU;
                mali_dvfs[i].vol = gv[i];
        }
        return count;
}

static DEVICE_ATTR(gpu_control, S_IRUGO | S_IWUSR, gpu_voltage_show, gpu_voltage_store);

static struct attribute *gpu_voltage_control_attributes[] = {
        &dev_attr_gpu_control.attr,
        NULL
};

static struct attribute_group gpu_voltage_control_group = {
        .attrs = gpu_voltage_control_attributes,
};

static struct miscdevice gpu_voltage_control_device = {
        .minor = MISC_DYNAMIC_MINOR,
        .name = "gpu_voltage_control",
};

void gpu_voltage_control_start()
{
        printk("Initializing gpu voltage control interface\n");

        misc_register(&gpu_voltage_control_device);
        if (sysfs_create_group(&gpu_voltage_control_device.this_device->kobj,
                                &gpu_voltage_control_group) < 0) {
                printk("%s sysfs_create_group failed\n", __FUNCTION__);
                pr_err("Unable to create group for %s\n", gpu_voltage_control_device.name);
        }
}
