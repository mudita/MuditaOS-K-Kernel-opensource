// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2025 Mudita ltd
 * Author: Pawel Wojcicki <pawel.wojcicki@mudita.com>
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/device.h>
#include <linux/sysfs.h>
#include <linux/string.h>
#include <linux/slab.h>

#define BUF_SIZE 32

enum {
    kMaxExtraDataSize = 3072,
};

extern int irq_key_state;

static int kill_switch_state_on_boot = -1;
static int first_use_req = 0;
static int cycle_count = -1;
static char first_boot_date[BUF_SIZE] = "";
static char first_use_predicted_date[BUF_SIZE] = "";

static char* extra_data = NULL;
static int extra_req = 0;
static int hysteresis_enable = 1; // Default to enabled
static int extra_data_len = 0;
static int charge_limit = 100;

static struct kobject *battery_monitor_kobj;
static struct kobject *hwks_on_boot_kobj;

static ssize_t hwks_on_boot_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, BUF_SIZE, "%d", kill_switch_state_on_boot);
}

static ssize_t first_use_date_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, BUF_SIZE, "%s", first_boot_date);
}

static ssize_t first_use_date_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    if (count > BUF_SIZE - 1)
        count = BUF_SIZE - 1;
    strncpy(first_boot_date, buf, count);
    first_boot_date[count] = '\0';
    return count;
}

static ssize_t first_use_predicted_date_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, BUF_SIZE, "%s", first_use_predicted_date);
}

static ssize_t first_use_predicted_date_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    if (count > BUF_SIZE - 1)
        count = BUF_SIZE - 1;
    strncpy(first_use_predicted_date, buf, count);
    first_use_predicted_date[count] = '\0';
    return count;
}

static ssize_t first_use_trigger_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, BUF_SIZE, "%d", first_use_req);
}

static ssize_t first_use_trigger_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int first_use = 0;
    
    if (sscanf(buf, "%d", &first_use) > 0)
    {
        first_use_req = first_use;
    }

    return count;
}

static ssize_t cycle_counter_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, PAGE_SIZE, "%d", cycle_count);
}

static ssize_t cycle_counter_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int tmp = 0;
    if (sscanf(buf, "%d", &tmp) > 0)
    {
        cycle_count = tmp;
    }
    return count;
}

static ssize_t charge_limit_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, BUF_SIZE, "%d", charge_limit);
}

static ssize_t charge_limit_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int tmp = 0;
    if (sscanf(buf, "%d", &tmp) > 0)
    {
        if (tmp < 50 || (tmp > 100))
        {
            tmp = 100;
        }
        
        charge_limit = tmp;
    }
    return count;
}

static ssize_t extra_data_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    if (extra_data == NULL)
    {
        return scnprintf(buf, 1, "");
    }
 
    return scnprintf(buf, extra_data_len, "%s", extra_data);
}

static ssize_t extra_data_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    if (count > (kMaxExtraDataSize - 1))
    {
        count = kMaxExtraDataSize - 1;
    }

    if (extra_data == NULL)
    {
        extra_data = kzalloc(count, GFP_KERNEL);
        if (extra_data == NULL)
        {
            return -ENOMEM;
        }
    }
    else
    {
        kfree(extra_data);
        extra_data = kzalloc(count, GFP_KERNEL);
        if (extra_data == NULL)
        {
            return -ENOMEM;
        }
    }

    strncpy(extra_data, buf, count);
    extra_data_len = count + 1;
    return count;
}

static ssize_t extra_trigger_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, BUF_SIZE, "%d", extra_req);
}

static ssize_t extra_trigger_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int extra = 0;
    if (sscanf(buf, "%d", &extra) > 0)
    {
        extra_req = extra;
    }

    return count;
}

static ssize_t hysteresis_enable_show(struct kobject *kobj, struct kobj_attribute *attr, char *buf)
{
    return scnprintf(buf, BUF_SIZE, "%d", hysteresis_enable);
}

static ssize_t hysteresis_enable_store(struct kobject *kobj, struct kobj_attribute *attr, const char *buf, size_t count)
{
    int hysteresis_enable_req = hysteresis_enable = 1; // Default to enabled
    if (sscanf(buf, "%d", &hysteresis_enable_req) > 0)
    {
        hysteresis_enable = hysteresis_enable_req;
    }
    return count;
}

static struct kobj_attribute hwks_on_boot_attr = __ATTR(hwks_on_boot, 0400, hwks_on_boot_show, NULL);
static struct kobj_attribute first_use_trigger_attr = __ATTR(first_use_trigger, 0600, first_use_trigger_show, first_use_trigger_store);
static struct kobj_attribute first_use_date_attr = __ATTR(first_use_date, 0600, first_use_date_show, first_use_date_store);
static struct kobj_attribute first_use_predicted_date_attr = __ATTR(first_use_predicted_date, 0600, first_use_predicted_date_show, first_use_predicted_date_store);
static struct kobj_attribute cycle_counter_attr = __ATTR(cycle_counter, 0600, cycle_counter_show, cycle_counter_store);
static struct kobj_attribute extra_data_attr = __ATTR(extra_data, 0600, extra_data_show, extra_data_store);
static struct kobj_attribute extra_trigger_attr = __ATTR(extra_trigger, 0600, extra_trigger_show, extra_trigger_store);
static struct kobj_attribute charge_limit_attr = __ATTR(charge_limit, 0600, charge_limit_show, charge_limit_store);
static struct kobj_attribute hysteresis_enable_attr = __ATTR(hysteresis_enable, 0600, hysteresis_enable_show, hysteresis_enable_store);

static struct attribute *battery_monitor_attrs[] = {
    &cycle_counter_attr.attr,
    &first_use_trigger_attr.attr,
    &first_use_date_attr.attr,
    &first_use_predicted_date_attr.attr,
    &hwks_on_boot_attr.attr,
    &extra_data_attr.attr,
    &extra_trigger_attr.attr,
    &charge_limit_attr.attr,
    &hysteresis_enable_attr.attr,
    NULL,
};

static struct attribute_group battery_monitor_attr_group = {
    .attrs = battery_monitor_attrs,
};

static int __init battery_monitor_init(void)
{
    int ret = 0;

    kill_switch_state_on_boot = irq_key_state;

    battery_monitor_kobj = kobject_create_and_add("battery_monitor", kernel_kobj);
    if (!battery_monitor_kobj)
        return -ENOMEM;

    ret = sysfs_create_group(battery_monitor_kobj, &battery_monitor_attr_group);
    if (ret) {
        kobject_put(battery_monitor_kobj);
    }

    return ret;
}

static void __exit battery_monitor_exit(void)
{
    kobject_put(battery_monitor_kobj);
}

module_init(battery_monitor_init);
module_exit(battery_monitor_exit);

MODULE_AUTHOR("Mudita Ltd.");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Module to help control battery monitor");
