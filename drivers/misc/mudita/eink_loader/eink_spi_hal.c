// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2025 Mudita ltd
 * Author: Pawel Wojcicki <pawel.wojcicki@mudita.com>
 */

#include "eink_hal.h"

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/delay.h>
#include <linux/errno.h>
#include <linux/regulator/consumer.h>
#include <linux/power_supply.h>
#include <linux/spi/spi.h>
#include <linux/of_gpio.h>

MODULE_AUTHOR("Mudita Ltd.");
MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("Meink hardware abstraction layer");

/* SPI Configuration Constants */
#define EINK_SPI_MAX_SPEED_HZ  18000000  /* 18 MHz */

static int dbglogLevel = 0;
static const EinkCallbackTable_t* g_callbackTable = 0;

struct EinkSpiGpio 
{
	int rst_pin_num;
    int busy_pin_num;
	int cs_pin_num;
    int pin_3v3_num;
};

struct EinkHal
{
    struct EinkSpiGpio gpio;
    struct spi_device* spi;
	struct regulator* reg1v8;
};

void setEinkHalDebugLogLevel(int level)
{
    if (level < 0) {
        pr_warn("%s: Invalid log level %d, must be >= 0\n", __func__, level);
        return;
    }
    pr_info("%s@%d, level=%d\n", __func__, __LINE__, level);
    dbglogLevel = level;
}
EXPORT_SYMBOL(setEinkHalDebugLogLevel);

int getEinkHalDebugLogLevel(void)
{
    return dbglogLevel;
}
EXPORT_SYMBOL(getEinkHalDebugLogLevel);

int eink_registerCallbackTable(const EinkCallbackTable_t* cbTable)
{
    if (cbTable == NULL) {
        pr_err("%s: NULL callback table provided\n", __func__);
        return -EINVAL;
    }
    g_callbackTable = cbTable;
    return 0;
}
EXPORT_SYMBOL(eink_registerCallbackTable);

const EinkCallbackTable_t* eink_getCallback(void)
{
    return g_callbackTable;
}
EXPORT_SYMBOL(eink_getCallback);

int eink_initHal(struct EinkHal** einkHalHndl, struct EinkInitParams* const params)
{
    int ret = -1;
    struct spi_device* spi;
	struct device_node* np;
    struct EinkHal* hw = 0;

    if (einkHalHndl == NULL || params == NULL || params->deviceHndl == NULL) {
        pr_err("%s: Invalid parameters\n", __func__);
        return -EINVAL;
    }

    spi = (struct spi_device*)params->deviceHndl;
    np = spi->dev.of_node;
	
	pr_warn("%s@%d\n", __func__, __LINE__);
	pr_warn("Spi handle: %p\n", spi);

    hw = kcalloc(1, sizeof(struct EinkHal), GFP_KERNEL);
    if (hw == 0)
    {
        pr_warn("Display: Eink Hw internal struct allocation fail\n");
        return ret;
    }

    *einkHalHndl = hw;

	/* setup spi related info */
	spi->bits_per_word = 8;
	spi->mode = SPI_MODE_0;
    spi->max_speed_hz = EINK_SPI_MAX_SPEED_HZ;
	ret = spi_setup(spi);
	if (ret < 0) {
		dev_err(&spi->dev, "spi setup failed %d", ret);
		return ret;
	}

    hw->gpio.pin_3v3_num = of_get_named_gpio(np, "eink,3v3-gpio", 0);
    if (gpio_is_valid(hw->gpio.pin_3v3_num)) {
        ret = devm_gpio_request_one(&spi->dev, hw->gpio.pin_3v3_num, GPIOF_OUT_INIT_HIGH, "eink,3v3-gpio");
        if (ret) {
            dev_err(&spi->dev, "failed to request gpio %d for the enable pin of linear regulator\n", hw->gpio.pin_3v3_num);
            return ret;
        }
    }

	hw->gpio.busy_pin_num = of_get_named_gpio(np, "eink,busy-gpio", 0);
	if (gpio_is_valid(hw->gpio.busy_pin_num)) {
		ret = devm_gpio_request_one(&spi->dev, hw->gpio.busy_pin_num, GPIOF_DIR_IN, "eink,busy-gpio");
		if (ret) {
			dev_err(&spi->dev, "failed to request busy gpio %d\n", hw->gpio.busy_pin_num);
			return ret;
		}
	}

	hw->gpio.rst_pin_num = of_get_named_gpio(np, "eink,reset-gpio", 0);
	if (gpio_is_valid(hw->gpio.rst_pin_num)) {
		ret = devm_gpio_request_one(&spi->dev, hw->gpio.rst_pin_num, GPIOF_OUT_INIT_HIGH, "eink,reset-gpio");
		if (ret) {
			dev_err(&spi->dev, "failed to request reset gpio %d\n", hw->gpio.rst_pin_num);
			return ret;
		}
	}

    hw->spi = spi;
    ret = eink_powerUpSequence(hw);
    return ret;
}
EXPORT_SYMBOL(eink_initHal);

int eink_deinitHal(struct EinkHal** einkHalHndl)
{
    struct EinkHal* hw = *einkHalHndl;
    struct spi_device* const spi = hw->spi;
    if (hw == 0) 
    {
        return -1;
    }

 	devm_gpio_free(&spi->dev, hw->gpio.rst_pin_num);
	devm_gpio_free(&spi->dev, hw->gpio.busy_pin_num);
	devm_gpio_free(&spi->dev, hw->gpio.pin_3v3_num);

	regulator_put(hw->reg1v8);

    kfree(*einkHalHndl);
    *einkHalHndl = 0;
    return 0;
}    
EXPORT_SYMBOL(eink_deinitHal);

int eink_powerUpSequence(struct EinkHal* const hw)
{
    if (hw == NULL) {
        pr_err("%s: NULL hardware handle\n", __func__);
        return -EINVAL;
    }
    
    if (!gpio_is_valid(hw->gpio.pin_3v3_num) || !gpio_is_valid(hw->gpio.rst_pin_num)) {
        pr_err("%s: Invalid GPIO pins\n", __func__);
        return -EINVAL;
    }
    msleep(10);
    gpio_set_value(hw->gpio.pin_3v3_num, 1);
    msleep(50);
    gpio_set_value(hw->gpio.rst_pin_num, 0);
    msleep(10);
    gpio_set_value(hw->gpio.rst_pin_num, 1);
    msleep(30);

    return 0;
}
EXPORT_SYMBOL(eink_powerUpSequence);

int eink_powerDownSequence(struct EinkHal* const hw)
{
    if (hw == NULL) {
        pr_err("%s: NULL hardware handle\n", __func__);
        return -EINVAL;
    }
    
    if (!gpio_is_valid(hw->gpio.pin_3v3_num)) {
        pr_err("%s: Invalid 3V3 GPIO pin\n", __func__);
        return -EINVAL;
    }

    gpio_set_value(hw->gpio.pin_3v3_num, 0);
    return 0;
}
EXPORT_SYMBOL(eink_powerDownSequence);

static ktime_t gTestLastStep = 0;
int eink_write(struct EinkHal* hw, void* buf, unsigned int size)
{
    struct spi_device* spi;
    int retVal = -1;
    ktime_t nowtime;

    if (hw == NULL || buf == NULL || size == 0) {
        pr_err("%s: Invalid parameters\n", __func__);
        return -EINVAL;
    }

    spi = hw->spi;
    if (spi == NULL) {
        pr_err("%s: NULL SPI device\n", __func__);
        return -EINVAL;
    }

    spi->mode = SPI_MODE_0;
    retVal = spi_setup(spi);
    if (retVal < 0) {
        dev_err(&spi->dev, "spi setup failed %d", retVal);
        return retVal;
    }
    gTestLastStep = ktime_get();
    eink_waitForReady(hw);
    if (dbglogLevel != 0)
    {
        nowtime = ktime_get();
        pr_info("LCD busy time [%lld]ms\n", (long long)ktime_to_ms(nowtime - gTestLastStep));
    }

    gTestLastStep = ktime_get();
    retVal = spi_write(spi, buf, size);
    if (dbglogLevel != 0)
    {
        nowtime = ktime_get();
        pr_info("SPI write time [%lld]ms\n", (long long)ktime_to_ms(nowtime - gTestLastStep));
    }

    return retVal;
}
EXPORT_SYMBOL(eink_write);

int eink_read(struct EinkHal* hw, void* buf, unsigned int size)
{    
    int retVal = -1;
    struct spi_device* spi;

    if (hw == NULL || buf == NULL || size == 0) {
        pr_err("%s: Invalid parameters\n", __func__);
        return -EINVAL;
    }

    spi = hw->spi;
    if (spi == NULL) {
        pr_err("%s: NULL SPI device\n", __func__);
        return -EINVAL;
    }

    spi->mode = SPI_MODE_1;
    retVal = spi_setup(spi);
    if (retVal < 0) {
        dev_err(&spi->dev, "spi setup failed %d", retVal);
        return retVal;
    }

    eink_waitForReady(hw);
    retVal = spi_read(spi, buf, size);
    return retVal;
}
EXPORT_SYMBOL(eink_read);

int eink_isReady(struct EinkHal* const hw)
{
    if (hw == NULL || !gpio_is_valid(hw->gpio.busy_pin_num)) {
        pr_err("%s: Invalid hardware handle or GPIO\n", __func__);
        return -EINVAL;
    }
    return gpio_get_value(hw->gpio.busy_pin_num);
}
EXPORT_SYMBOL(eink_isReady);

void eink_waitForReady(struct EinkHal* const hw)
{
    int firstWait = 1;
    int ready_status;
    unsigned int timeout_ms = 10000; /* 10 second timeout */
    unsigned int elapsed_ms = 0;

    if (hw == NULL) {
        pr_err("%s: NULL hardware handle\n", __func__);
        return;
    }

    while((ready_status = eink_isReady(hw)) == 0)
    {
        if (firstWait)
        {
            udelay(500);
            firstWait = 0;
            elapsed_ms = 1; /* Account for initial delay */
        }
        else
        {
            msleep(3);
            elapsed_ms += 3;
        }
        
        /* Check for timeout to prevent infinite loop */
        if (elapsed_ms >= timeout_ms)
        {
            pr_err("%s: Timeout waiting for display ready (GPIO=%d, elapsed=%ums)\n",
                   __func__, hw->gpio.busy_pin_num, elapsed_ms);
            /* Log GPIO state for debugging */
            pr_err("%s: GPIO busy pin state: %d\n", __func__, 
                   gpio_get_value(hw->gpio.busy_pin_num));
            break;
        }
    }
    
    if (elapsed_ms > 100) {
        /* Log if wait was unusually long but within timeout */
        pr_info("%s: Display ready after %ums\n", __func__, elapsed_ms);
    }
}
EXPORT_SYMBOL(eink_waitForReady);

int eink_get_battery_capacity(void)
{
    struct power_supply* psy;
    union power_supply_propval prop;
    int ret;

    psy = power_supply_get_by_name("battery");
    if (!psy)
        return -ENODEV;

    ret = power_supply_get_property(psy, POWER_SUPPLY_PROP_CAPACITY_LEVEL, &prop);
    if (ret || prop.intval < 0)
        return -EINVAL;
    else
        return prop.intval;
}
EXPORT_SYMBOL(eink_get_battery_capacity);

static int __init meink_hal_init(void)
{
    int ret = 0;

    return ret;
}

static void __exit meink_hal_exit(void)
{
}

module_init(meink_hal_init);
module_exit(meink_hal_exit);

