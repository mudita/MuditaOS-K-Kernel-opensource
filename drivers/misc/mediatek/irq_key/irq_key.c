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
#include <linux/i2c.h>
#include <linux/i2c-dev.h>
#include <linux/log2.h>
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

#ifdef CONFIG_OF
#include <linux/of.h>
#include <linux/of_irq.h>
#include <linux/of_address.h>
#include <linux/of_gpio.h>

#endif

#if defined(CONFIG_MTK_LEGACY)
#include <mach/mt_gpio.h>
#include <cust_gpio_usage.h>
#endif
#include <linux/workqueue.h>
#include <linux/input.h>
#include<linux/timer.h>

#include <linux/sysfs.h>
#include <linux/iio/consumer.h>

#define irqkey_MODULE_NAME			"irqkey_key"		// Name of this driver module
#define NM_MISC_NAME				"nm_miscdev"	

#define KEY_HALL_OPEN              KEY_PROGRAM
#define KEY_HALL_CLOSE             KEY_PVR

typedef struct _keyinfo{
	unsigned int gpio_num;
	unsigned int gpio_irq;
	unsigned int irkkey_eint_type;
	unsigned int flag_active;
}_KEYINFO;

static _KEYINFO key1;
struct input_dev *irqkey_input;
static struct _KEYINFO *irq_pd1;

static struct timer_list buttons_timer1;

static unsigned int gpio_irq1;
unsigned int irqkey_debounce,  irqkey_gpiopin;

static struct pinctrl *pinctrl1;
static struct pinctrl_state *pins_default;

static struct pinctrl_state *eint_pin1_as_int;
static struct pinctrl_state *pin168_camera_ldo_output0, *pin168_camera_ldo_output1; 

unsigned int cust_mic_sel;

int camera_gpio_state = 1;
//static struct pinctrl_state *pin9_simsel_ldo_output0, *pin9_simsel_ldo_output1; 
//unsigned int pin9_simsel_ldo_en;
static struct of_device_id irqkey_of_match[] = {
	{ .compatible = "new-mobi,irq_key_drv", },
	{ },
};

static int get_gpio_info(struct platform_device *pdev)
{
	int ret = 0;
	struct device_node *node = NULL;

	
	printk("%s -- enter\n",__func__);

	
	pinctrl1 = devm_pinctrl_get(&pdev->dev);
	if (IS_ERR(pinctrl1)) {
		ret = PTR_ERR(pinctrl1);
		printk("%s %d :: fwq Cannot find touch pinctrl1!\n",__func__,__LINE__);
		return ret;
	}
	pins_default = pinctrl_lookup_state(pinctrl1, "default");

	eint_pin1_as_int = pinctrl_lookup_state(pinctrl1, "key_pin1_as_int");
	if (IS_ERR(eint_pin1_as_int)) {
		ret = PTR_ERR(eint_pin1_as_int);
		printk("%s %d :fwq Cannot find pinctrl eint_pin1_as_int!\n",__func__,__LINE__);
		return ret;
	}

	pin168_camera_ldo_output0 = pinctrl_lookup_state(pinctrl1, "gpio168_camera_ldo_output0");
	if (IS_ERR(pin168_camera_ldo_output0)) {
		ret = PTR_ERR(pin168_camera_ldo_output0);
		printk("%s %d :fwq Cannot find pinctrl pin168_camera_ldo_output0!\n",__func__,__LINE__);
		//return ret;
	}
	pin168_camera_ldo_output1 = pinctrl_lookup_state(pinctrl1, "gpio168_camera_ldo_output1");
	if (IS_ERR(pin168_camera_ldo_output1)) {
		ret = PTR_ERR(pin168_camera_ldo_output1);
		printk("%s %d :fwq Cannot find pinctrl pin168_camera_ldo_output1!\n",__func__,__LINE__);
		//return ret;
	}


	node = of_find_matching_node(node, irqkey_of_match);
	if (!node) {
		printk("Error: %s can't find compatible dts node\n",__func__);
		return -1;
	}

	cust_mic_sel = of_get_named_gpio(node, "cust-mic-sel", 0);
	if(!gpio_is_valid(cust_mic_sel))
		printk("%s %d cust_mic_sel fail\n",__func__,__LINE__);
	else
	{
		printk("%s %d cust_mic_sel success \n",__func__,__LINE__);
		
		ret = gpio_request(cust_mic_sel, "cust_camera_avcc");
		printk("%s %d  ret =%d \n",__func__,__LINE__,ret);

		ret = gpio_direction_output(cust_mic_sel, 1);
		printk("%s %d  ret =%d \n",__func__,__LINE__,ret);
	}


	
	
	printk("%s %d :-- end\n",__func__,__LINE__);
	return true;
}

void mic_sel_sethigh(void)
{
	int ret ; 
	ret = gpio_direction_output(cust_mic_sel, 1);
	printk("%s %d  ret =%d \n",__func__,__LINE__,ret);
		
}

void mic_sel_setlow(void)
{
	int ret ; 
	ret = gpio_direction_output(cust_mic_sel, 0);
	printk("%s %d  ret =%d \n",__func__,__LINE__,ret);
		
}
int mic_sel_get_gpio(void)
{
	int ret ; 
	ret = gpio_get_value(cust_mic_sel);
	printk("%s %d  ret =%d \n",__func__,cust_mic_sel,ret);
	return ret;
		
}

EXPORT_SYMBOL(mic_sel_sethigh);
EXPORT_SYMBOL(mic_sel_setlow);
EXPORT_SYMBOL(mic_sel_get_gpio);



void gpio_as_int(void)
{
	printk("%s -- enter\n",__func__);
	pinctrl_select_state(pinctrl1, eint_pin1_as_int);
}

irqreturn_t irqkey_irq_handler1(int irq, void *data)
{
//	printk("%s %d %d \n" , __func__,irq,__LINE__);

	irq_pd1 = (struct _KEYINFO *)data;
	
	if(gpio_get_value(key1.gpio_num) == 0)
	{
		irq_set_irq_type(gpio_irq1, IRQ_TYPE_LEVEL_HIGH);
	}else
	{
		irq_set_irq_type(gpio_irq1, IRQ_TYPE_LEVEL_LOW);
	}
	mod_timer(&buttons_timer1, jiffies + msecs_to_jiffies(10));
	
	return IRQ_HANDLED;
}
int irq_key_state = 0;
EXPORT_SYMBOL(irq_key_state);

/* HW key switch (Offline+) notifier.
 *
 * The switch physically cuts the headset MIC line, so a headset plugged in
 * while it is locked is detected as 3-pole and stays that way after the switch
 * is released. accdet has to re-run detection at that point, but it is a
 * module and cannot be called directly from here (this file is built-in), so
 * it registers a callback instead.
 *
 * Called from timer context: the callback must not sleep.
 */
static void (*hwks_notify_cb)(int locked);

void irq_key_register_hwks_notifier(void (*cb)(int locked))
{
	WRITE_ONCE(hwks_notify_cb, cb);
}
EXPORT_SYMBOL(irq_key_register_hwks_notifier);

static void irq_key_notify_hwks(int locked)
{
	void (*cb)(int locked) = READ_ONCE(hwks_notify_cb);

	if (cb)
		cb(locked);
}

extern unsigned int hwswitch_camera_recognized;
extern unsigned int hwswitch_camera_is_permitted;

void hwswitch_control_vcama_by_gpio168(bool onoff)
{
	if (onoff) {
		if (pinctrl1 && pin168_camera_ldo_output1) {
			pinctrl_select_state(pinctrl1, pin168_camera_ldo_output1);
		}
	} else {
		if (pinctrl1 && pin168_camera_ldo_output0) {
			pinctrl_select_state(pinctrl1, pin168_camera_ldo_output0);
		}

	}
}
EXPORT_SYMBOL(hwswitch_control_vcama_by_gpio168);
static void buttons_timer_function1(struct timer_list *t)
{
	struct _KEYINFO * pindesc = irq_pd1;

	if (!pindesc)
		return;
	
	if (gpio_get_value(key1.gpio_num))
	{
		input_report_key(irqkey_input, KEY_F6, 1);
		input_sync(irqkey_input);
		input_report_key(irqkey_input, KEY_F6, 0);


		if (hwswitch_camera_recognized) {
		    printk("%s: set camera =permitted.\n", __func__);
		    hwswitch_camera_is_permitted = 1;
		    camera_gpio_state = 1;
		} else {
			    printk("%s: camera is not recognized!!\n", __func__);
		}
		
		input_sync(irqkey_input);	

		input_report_key(irqkey_input, KEY_HALL_OPEN, 1);
		input_sync(irqkey_input);
		input_report_key(irqkey_input, KEY_HALL_OPEN, 0);
		input_sync(irqkey_input);

		irq_key_state = 0;
		irq_key_notify_hwks(irq_key_state);
	}
	else
	{
		input_report_key(irqkey_input, KEY_F7, 1);
		input_sync(irqkey_input);
		input_report_key(irqkey_input, KEY_F7, 0);

		if (hwswitch_camera_recognized) {
		    printk("%s: set camera =forbidden.\n", __func__);
		    hwswitch_camera_is_permitted = 0;
		    camera_gpio_state = 0;
		} else {
		    printk("%s: camera is not recognized!!\n", __func__);
		}

		input_sync(irqkey_input);	

		input_report_key(irqkey_input, KEY_HALL_CLOSE, 1);
		input_sync(irqkey_input);
		input_report_key(irqkey_input, KEY_HALL_CLOSE, 0);
		input_sync(irqkey_input);

		irq_key_state = 1;
		irq_key_notify_hwks(irq_key_state);
	}
	
}
struct iio_channel *micsel_auxadc;

bool irqkey_irq_registration(void)
{
	int ret;
	struct device_node *node = NULL;
	int ints[5] = {0,0,0,0,0};
    unsigned long trig_type = IRQ_TYPE_NONE;
	

	printk("%s %d -- enter\n",__func__,__LINE__);
	gpio_as_int();	
	
	node = of_find_compatible_node(NULL, NULL, "new-mobi,irq_key_drv");
	if (node) 
	{
		ret = of_property_read_u32(node, "debounce", &irqkey_debounce);
		if (ret) {
			printk("%s of_property_read_u32_array fail, ret = %d\n", __func__,ret);
			return ret;
		}
		key1.gpio_num = of_get_named_gpio(node, "pin1-gpios", 0);
		gpio_set_debounce(key1.gpio_num, irqkey_debounce);
		printk("%s gpio_set_debounce(ints[0]=%d, ints[1]=%d);\n", __func__,ints[0],ints[1]);
		gpio_irq1 = irq_of_parse_and_map(node, 0);
		if(!gpio_irq1){
			printk("%s : can`t irq_of_parse_and_map for abc \n", __func__);
			return false;
		}
		
		if (gpio_get_value(key1.gpio_num))
		{
		
			irq_key_state = 0;
            		trig_type = IRQ_TYPE_LEVEL_LOW;
			printk("%s %d -irq_pin = 1 - enter\n",__func__,__LINE__);
			if (hwswitch_camera_recognized) {
				hwswitch_camera_is_permitted = 1;
				camera_gpio_state = 1;
			}
		}
		else
		{
			
			irq_key_state = 1;
            		trig_type = IRQ_TYPE_LEVEL_HIGH;
			printk("%s %d --irq_pin = 0- enter\n",__func__,__LINE__);

			if (hwswitch_camera_recognized) {
				hwswitch_camera_is_permitted = 0;
				camera_gpio_state = 0;
			}
		}

		//camera avdd
		pinctrl_select_state(pinctrl1, pin168_camera_ldo_output1);

		ret = request_irq(gpio_irq1, (irq_handler_t)irqkey_irq_handler1, trig_type, "irqkey_eint_5", &key1);
		if (ret) {
			printk("%s : EINT IRQ LINE NOT AVAILABLE, ret = %d\n", __func__, ret);
			return false;
		} 
		
		key1.gpio_irq = gpio_irq1;
		key1.irkkey_eint_type = trig_type;

		printk("%s : set EINT finished, irqkey_irq=%d", __func__,gpio_irq1);
		
	}
	else
		return false;
	
	timer_setup(&buttons_timer1, buttons_timer_function1, 0);
	
	printk("%s -- end\n",__func__);
	return true;

} 

int camera_gpio_ctl(int on_off)
{
	int ret = 0;

	if(on_off)
	{
		camera_gpio_state = 1;
		hwswitch_camera_is_permitted = 1;
	}
	else
	{
		camera_gpio_state = 0;
		hwswitch_camera_is_permitted = 0;
	}

	return ret;
}

EXPORT_SYMBOL(camera_gpio_ctl);
EXPORT_SYMBOL(camera_gpio_state);

int mic_adc_volt_get(void)
{
	int mic_adc_volt = 0,ret;

	ret = iio_read_channel_raw(micsel_auxadc, &mic_adc_volt);

	printk("%s %d ret = %d mic_adc_volt=%d \n",__func__,__LINE__,ret,mic_adc_volt);

	return mic_adc_volt;
}

EXPORT_SYMBOL(mic_adc_volt_get);
static ssize_t show_irq_key(struct device *dev, struct device_attribute *attr, char *buf)
{
    return scnprintf(buf, PAGE_SIZE, "%d\n",gpio_get_value(key1.gpio_num));
}

static DEVICE_ATTR(irq_key,0664, show_irq_key, NULL);

static int irqkey_platform_probe(struct platform_device *pdev) 
{
	int err=0 ;
	int mic_adc_vol;
	
	printk("%s %d -- enter\n",__func__,__LINE__);
	err = get_gpio_info(pdev);
	if(!err){
		printk("%s: get_gpio_info is failed  err = %d\n  ", __func__,err);
		return 0;
	}
	irqkey_irq_registration();
	irqkey_input= input_allocate_device();
	if (!irqkey_input) {
		err = -ENOMEM;
		printk("%s: failed to allocate input device\n", __func__);
		goto err_free_mem;
	}
	irqkey_input->name = "nm_irqkey-key";
	irqkey_input->phys = "nm_irqkey irq-key/input0";
	
	__set_bit(EV_KEY, irqkey_input->evbit);
	__set_bit(KEY_F6,irqkey_input->keybit);
	__set_bit(KEY_F7,irqkey_input->keybit);
	__set_bit(KEY_HALL_OPEN, irqkey_input->keybit);
	__set_bit(KEY_HALL_CLOSE, irqkey_input->keybit);

	err = input_register_device(irqkey_input);
	if (err) {
		printk("%s unable to register input device\n",__func__);
		goto err_free_mem;
	}

	micsel_auxadc = devm_iio_channel_get(&pdev->dev,"adc-channel");
	err = PTR_ERR_OR_ZERO(micsel_auxadc);
	if (err) {
		if (err != -EPROBE_DEFER)
			dev_dbg(&pdev->dev, "Error: Get micsel_auxadc iio ch failed (%d)\n",err);
		//return ret;
	}

	err = iio_read_channel_raw(micsel_auxadc, &mic_adc_vol);
	printk("%s %d mic_adc_vol = %d \n",__func__,__LINE__,mic_adc_vol);

	err = sysfs_create_file(&pdev->dev.kobj, &dev_attr_irq_key.attr);
    if(err){
        printk("Failed to create sysfs node\n");
    }
	printk("%s %d -- end\n",__func__,__LINE__);
	
	return 0;

	
	err_free_mem:
		input_free_device(irqkey_input);
	
	return 0;
}
/*----------------------------------------------------------------------------*/
static int irqkey_platform_remove(struct platform_device *pdev)
{
	return 0;
}


static struct platform_driver irqkey_platform_driver =
{
	.probe      = irqkey_platform_probe,
	.remove     = irqkey_platform_remove,    
	.driver     = 
	{
		.name = irqkey_MODULE_NAME,
		.of_match_table = irqkey_of_match,
		.owner = THIS_MODULE,

	}
};



static int __init irqkey_mod_init(void)
{

    printk("%s --\n",__func__);

	if(platform_driver_register(&irqkey_platform_driver))
	{
		printk("[NEI2C]%s failed to platform_driver_register driver \n",__func__);
		return -ENODEV;
	}

    return 0;
}

static void __exit irqkey_mod_exit(void)
{
    printk("%s --\n",__func__);
	platform_driver_unregister(&irqkey_platform_driver);
	
}

module_init(irqkey_mod_init);
module_exit(irqkey_mod_exit);

MODULE_DESCRIPTION("newmobi i2c driver demo driver");
MODULE_AUTHOR("tangh@new-mobi.com");
MODULE_LICENSE("GPL v2");
