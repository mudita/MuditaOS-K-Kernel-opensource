/*
 * MStar MSG21XX touchscreen driver
 *
 * Copyright (c) 2006-2012 MStar Semiconductor, Inc.
 *
 * Copyright (C) 2012 Bruce Ding <bruce.ding@mstarsemi.com>
 *
 * Copyright (c) 2014, The Linux Foundation. All rights reserved.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
*/


#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/fs.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/log2.h>
#include <linux/delay.h>
#include <linux/delay.h>
#include <linux/dma-mapping.h>
#include <linux/gpio.h>
#include <linux/miscdevice.h>
	



#include <linux/platform_device.h>

#include <linux/gpio.h>
#include <linux/poll.h>
#include <linux/interrupt.h>


#include <linux/input.h>
#include <linux/ioport.h>
#include <linux/miscdevice.h>
#include <linux/uaccess.h>
#include <linux/proc_fs.h>

#include <linux/types.h>
#include "private_slot_rw.h"

#define SN_MODULE_NAME			"nvrom_write"		// Name of this driver module
#define SN_MISC_NAME			"nvrom_write"


#define SignDataNum 64

static int major;
static struct class *nvrom_write_class;  
static struct device *newmobi_sn;

/*************************************************/

ssize_t nvrom_write_show(struct device *dev, struct device_attribute *attr,char *buf)
{
    
	ssize_t ret = 0;
	char *ptr = buf;
	u8 buffer[SignDataNum] = {0};
	emmc_partition_rw("proinfo",0,1024*1024,buffer,7); 
	printk("[nvrom_write]: %s\n",buffer);
	ptr += sprintf(ptr,"****%s***\n",buffer);
	ret = ptr - buf;
	
	return ret;
}
ssize_t nvrom_write_store(struct device *dev, struct device_attribute *attr,const char *buf, size_t count)
{
	
	u8 buffer[SignDataNum] = {0};
	sscanf(buf,"%s\n",buffer);	
	emmc_partition_rw("proinfo",1,1024*1024,buffer, 7); 
	
	return count;
}

static const struct file_operations char_mem_ops = {  
    .owner = THIS_MODULE,  
};

static DEVICE_ATTR(nvrom_write, 0644, nvrom_write_show , nvrom_write_store);

static int __init nvrom_write_mod_init(void)
{
	major = register_chrdev(0, "nvrom_chrdev", &char_mem_ops); 
	nvrom_write_class = class_create(THIS_MODULE, "nvrom_class");  
	newmobi_sn = device_create(nvrom_write_class, NULL, MKDEV(major, 0), NULL, "nvrom_write"); 
	device_create_file(newmobi_sn , &dev_attr_nvrom_write); 
    return 0;
}

static void __exit nvrom_write_mod_exit(void)
{
    printk("[nvrom_write]%s --\n",__func__);
	unregister_chrdev(major, "nvrom_write");  
	device_unregister(newmobi_sn);  //卸载类下的设备
	class_destroy(nvrom_write_class);      //卸载类
	//platform_driver_unregister(&nvrom_write_platform_driver);
	
}

module_init(nvrom_write_mod_init);
module_exit(nvrom_write_mod_exit);

MODULE_DESCRIPTION("newmobi nvrom_write driver");
MODULE_AUTHOR("www.new-mobi.com");
MODULE_LICENSE("GPL v2");
