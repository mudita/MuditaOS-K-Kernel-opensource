// SPDX-License-Identifier: GPL-2.0
/*
 * Copyright (C) 2025 Mudita ltd
 * Author: Pawel Wojcicki <pawel.wojcicki@mudita.com>
 */

#include "eink_hal.h"

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/sysfs.h>
#include <linux/errno.h>
#include <linux/delay.h>
#include <linux/platform_device.h>
#include <linux/spi/spi.h>
#include <linux/err.h>

MODULE_DESCRIPTION("E-Ink driver loader");
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Mudita Ltd.");

#define ASSERT_DEFAULT(x)                                               \
do {    if (x) break;                                                   \
        printk(KERN_EMERG "### ASSERTION FAILED %s: %s: %d: %s\n",      \
            __FILE__, __func__, __LINE__, #x); dump_stack(); BUG();     \
} while (0)

/* Helper to get Eink API via eink_getCallback */
#define EINK_CB eink_getCallback()

/* Replace all Eink* calls with EINK_CB->* */
#define EinkInit                EINK_CB->init
#define EinkDeinit              EINK_CB->deinit
#define EinkWakeup              EINK_CB->wakeup
#define EinkSleep               EINK_CB->sleep
#define EinkPowerOff           EINK_CB->powerOff
#define EinkClearScreen         EINK_CB->clearScreen
#define EinkRefreshScreen       EINK_CB->refreshScreen
#define EinkGetBpp              EINK_CB->getBpp
#define EinkSetBpp              EINK_CB->setBpp
#define EinkGetWaveformMode     EINK_CB->getWaveformMode
#define EinkSetWaveformType     EINK_CB->setWaveformType
#define EinkGetWaveformModeName EINK_CB->getWaveformModeName
#define EinkDecodeWaveformModeName EINK_CB->decodeWaveformModeName
#define EinkSetTconTimingsMode  EINK_CB->setTconTimingsMode
#define EinkGetTconTimingsMode  EINK_CB->getTconTimingsMode
#define EinkGetTconTimingsModeName EINK_CB->getTconTimingsModeName
#define EinkDecodeTconTimingsModeName EINK_CB->decodeTconTimingsModeName
#define EinkDecodeRefreshModeName EINK_CB->decodeRefreshModeName
#define EinkGetRefreshModeName  EINK_CB->getRefreshModeName
#define EinkGetRefreshMode      EINK_CB->getRefreshMode
#define EinkSetRefreshMode      EINK_CB->setRefreshMode
#define EinkSetContrast         EINK_CB->setContrast
#define EinkGetContrast         EINK_CB->getContrast
#define EinkSetBrightness       EINK_CB->setBrightness
#define EinkGetBrightness       EINK_CB->getBrightness
#define EinkSetGammaCorrection  EINK_CB->setGammaCorrection
#define EinkGetGammaCorrection  EINK_CB->getGammaCorrection
#define EinkGetDitheringParameter EINK_CB->getDitheringParameter
#define EinkSetDitheringParameter EINK_CB->setDitheringParameter
#define EinkGetDitheringType    EINK_CB->getDitheringType
#define EinkSetDitheringType    EINK_CB->setDitheringType
#define EinkGetTemperatureCorrection EINK_CB->getTemperatureCorrection
#define EinkSetTemperatureCorrection EINK_CB->setTemperatureCorrection
#define EinkGetTemperature      EINK_CB->getTemperature
#define EinkEnableManualMode EINK_CB->enableManualMode
#define EinkGetManualMode EINK_CB->getManualMode
#define EinkSetFpsLimit EINK_CB->setFpsLimit
#define EinkGetFpsLimit EINK_CB->getFpsLimit

struct eink_data 
{
    struct kobject* eink_dbg_kobj;
    struct spi_device* spi;
    
    EinkHndl_t einkDrv;
};

static unsigned int g_powerOn = 0;
static struct eink_data g_einkData;

static ssize_t logLevel_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
	return snprintf(buf, PAGE_SIZE, "%d\n", getEinkHalDebugLogLevel());
}

static ssize_t logLevel_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    int val;
    if (sscanf(buf, "%d", &val) != 1)
        return -EINVAL;
    setEinkHalDebugLogLevel(val);
    return count;
}

static ssize_t manualMode_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    int enabled = -1;

    EinkGetManualMode(g_einkData.einkDrv, (unsigned int*)&enabled);
	return snprintf(buf, PAGE_SIZE, "%d\n", enabled);
}

static ssize_t manualMode_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    int manualMode = 0;
    if (sscanf(buf, "%d", &manualMode) != 1)
        return -EINVAL;
    EinkEnableManualMode(g_einkData.einkDrv, manualMode);
    return count;
}


static ssize_t waveform_type_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    enum EInkWaveformType type;

    EinkGetWaveformMode(g_einkData.einkDrv, &type);
	return snprintf(buf, PAGE_SIZE, "%s\n", EinkGetWaveformModeName(type));
}

static ssize_t waveform_type_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    char typeName[8] = {0};
    enum EInkWaveformType type = kEinkWaveformInvalid;
    
    strncpy(typeName, buf, sizeof(typeName));
    if (count < sizeof(typeName))
    {
        typeName[count - 1] = '\0';
    }
    else
    {
        typeName[sizeof(typeName) - 1] = '\0';
    }
        
    type = EinkDecodeWaveformModeName(typeName);
    if (type != kEinkWaveformInvalid)
    {
        EinkSetWaveformType(g_einkData.einkDrv, type);
    }
    else
    {
        pr_warn("%s Invalid waveform type: %d\n", __func__, type);
    }

    return count;
}

static ssize_t timings_mode_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    enum EInkTimingsMode mode;

    EinkGetTconTimingsMode(g_einkData.einkDrv, &mode);
	return snprintf(buf, PAGE_SIZE, "%s\n", EinkGetTconTimingsModeName(mode));
}

static ssize_t timings_mode_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    char modeName[16] = {0};
    enum EInkTimingsMode mode = kEinkTimingsUnknown;

    strncpy(modeName, buf, sizeof(modeName));
    if (count < sizeof(modeName))
    {
        modeName[count - 1] = '\0';
    }
    else
    {
        modeName[sizeof(modeName) - 1] = '\0';
    }

    mode = EinkDecodeTconTimingsModeName(modeName);
    if (mode != kEinkTimingsUnknown)
    {
        EinkSetTconTimingsMode(g_einkData.einkDrv, mode);
    }
    else
    {
        pr_warn("%s Invalid tcon speed: %d\n", __func__, mode);
    }

    return count;
}

static ssize_t refresh_mode_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    enum EInkRefreshMode refresh;

    EinkGetRefreshMode(g_einkData.einkDrv, &refresh);
	return snprintf(buf, PAGE_SIZE, "%s\n", EinkGetRefreshModeName(refresh));
}

static ssize_t refresh_mode_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    char modeName[16] = {0};
    enum EInkRefreshMode mode = kEinkRefreshInvalid;

    strncpy(modeName, buf, sizeof(modeName));
    if (count < sizeof(modeName))
    {
        modeName[count - 1] = '\0';
    }
    else
    {
        modeName[sizeof(modeName) - 1] = '\0';
    }

    mode = EinkDecodeRefreshModeName(modeName);
    if (mode != kEinkRefreshInvalid)
    {
        EinkSetRefreshMode(g_einkData.einkDrv, mode);
    }
    else
    {
        pr_warn("%s Invalid refresh mode: %d\n", __func__, mode);
    }

    return count;
}

static ssize_t pixelbits_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    unsigned int bpp = 0;

    EinkGetBpp(g_einkData.einkDrv, &bpp);
	return snprintf(buf, PAGE_SIZE, "%d\n", bpp);
}

static ssize_t pixelbits_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    unsigned int bpp = 0;

    switch(buf[0])
    {
        case '1':
            bpp = 1;
            break;
        case '2':
            bpp = 2;
            break;
        case '4':
            bpp = 4;
            break;
        default:
            dev_err(dev, "Invalid bits per pixel: must be 1, 2, or 4\n");
            return -EINVAL;
    }

    if (EINK_CB && EINK_CB->setBpp) {
        EinkSetBpp(g_einkData.einkDrv, bpp);
    }
    return count;
}

static ssize_t dither_type_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    enum EInkDitheringType type = 0;

    EinkGetDitheringType(g_einkData.einkDrv, &type);
	return snprintf(buf, PAGE_SIZE, "%d\n", type);
}

static ssize_t dither_type_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    unsigned int type = 0;

    if (sscanf(buf, "%u", &type) != 1)
        return -EINVAL;
    if (type < kEinkDithering_count)
    {
        EinkSetDitheringType(g_einkData.einkDrv, (enum EInkDitheringType)type);
    }
    return count;
}
static ssize_t dither_parameter_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    int value = 0;

    EinkGetDitheringParameter(g_einkData.einkDrv, &value);
	return snprintf(buf, PAGE_SIZE, "%d\n", value);
}

static ssize_t dither_parameter_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    unsigned int value = 0;

    if (sscanf(buf, "%u", &value) != 1)
        return -EINVAL;
    if (value <= 255)
    {
        EinkSetDitheringParameter(g_einkData.einkDrv, value);
    }
    return count;
}

/* For compatybility with MuditaSDK Eink API */
static ssize_t dither_colors_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    unsigned int nColors = 0;

    EinkGetDitheringParameter(g_einkData.einkDrv, &nColors);
	return snprintf(buf, PAGE_SIZE, "%d\n", nColors);
}

static ssize_t dither_colors_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    unsigned int nColors = 0;

    if (sscanf(buf, "%u", &nColors) != 1)
        return -EINVAL;
    if (nColors == 0)
    {
        EinkSetDitheringType(g_einkData.einkDrv, kEinkDitheringTypeNotSpecified);
    }
    else if (nColors <= 255)
    {
        EinkSetDitheringType(g_einkData.einkDrv, kEinkDitheringTypeFloydSteinbergOpt1);
        EinkSetDitheringParameter(g_einkData.einkDrv, nColors);
    }
    return count;
}

static ssize_t gamma_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    unsigned int gamma = 0;

    EinkGetGammaCorrection(g_einkData.einkDrv, &gamma);
	return snprintf(buf, PAGE_SIZE, "%d\n", gamma);
}

static ssize_t gamma_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    int gamma = 0;
    if (sscanf(buf, "%d", &gamma) != 1)
        return -EINVAL;
    EinkSetGammaCorrection(g_einkData.einkDrv, (enum EInkGammaCorrectionLevel)gamma);
    return count;
}
    
static ssize_t contrast_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    unsigned char contrast = 0;

    EinkGetContrast(g_einkData.einkDrv, &contrast);
	return snprintf(buf, PAGE_SIZE, "%u\n", contrast);
}

static ssize_t contrast_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    unsigned int contrast = 0;

    if (sscanf(buf, "%u", &contrast) != 1)
        return -EINVAL;
    if (contrast > 255)
        return -EINVAL;
    EinkSetContrast(g_einkData.einkDrv, (unsigned char)contrast);
    return count;
}
    
static ssize_t brightness_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
    unsigned char brightness = 0;

    EinkGetBrightness(g_einkData.einkDrv, &brightness);
	return snprintf(buf, PAGE_SIZE, "%u\n", brightness);
}

static ssize_t brightness_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    unsigned int brightness = 0;

    if (sscanf(buf, "%u", &brightness) != 1)
        return -EINVAL;
    if (brightness > 255)
        return -EINVAL;
    EinkSetBrightness(g_einkData.einkDrv, (unsigned char)brightness);
    return count;
}
    
static ssize_t fpsLimit_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
	return snprintf(buf, PAGE_SIZE, "%d\n", EinkGetFpsLimit());
}

static ssize_t fpsLimit_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    unsigned int newFpsLimit = 0;
    if (sscanf(buf, "%u", &newFpsLimit) != 1)
        return -EINVAL;
    EinkSetFpsLimit(newFpsLimit);
    return count;
}

static ssize_t clear_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    int fill = -1;
    if (sscanf(buf, "%d", &fill) != 1)
        return -EINVAL;

    if (fill == 1 || fill == 0)
    {
        EinkClearScreen(g_einkData.einkDrv, fill, 1);
    }
    else if (fill == 2) /* single-transition deep refresh of the current frame */
    {
        EinkRefreshScreen(g_einkData.einkDrv);
    }

    return count;
}

static ssize_t power_show(struct device *dev,
				 struct device_attribute *attr,
				 char *buf)
{
	return snprintf(buf, PAGE_SIZE, "%d\n", g_powerOn);
}

static ssize_t power_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    int power = -1;
    if (sscanf(buf, "%d", &power) != 1)
        return -EINVAL;
    if (power == 1 || power == 0)
    {
        EinkPowerOff(g_einkData.einkDrv, power);
        g_powerOn = power;
    }
    return count;
}

static ssize_t eink_temperature_show(struct device *dev,
		struct device_attribute *attr,
		char *buf)
{
    int actTemperature = 0;
    EinkGetTemperature(g_einkData.einkDrv, &actTemperature);
	return snprintf(buf, PAGE_SIZE, "%d\n", actTemperature);
}

static ssize_t temperature_offset_show(struct device *dev,
		struct device_attribute *attr,
		char *buf)
{
    int offset = 0;
    EinkGetTemperatureCorrection(g_einkData.einkDrv, &offset);
	return snprintf(buf, PAGE_SIZE, "%d\n", offset);
}

static ssize_t temperature_offset_store(struct device *dev,
				    struct device_attribute *attr,
				    const char *buf, size_t count)
{
    int offset = 0;
    if (sscanf(buf, "%d", &offset) > 0)
    {
        EinkSetTemperatureCorrection(g_einkData.einkDrv, offset);
    }

    return count;
}

static DEVICE_ATTR(pixelbits, S_IWUSR|S_IWGRP | S_IRUGO, pixelbits_show, pixelbits_store);
static DEVICE_ATTR(waveform_mode, S_IWUSR|S_IWGRP | S_IRUGO, waveform_type_show, waveform_type_store);
static DEVICE_ATTR(timings_mode, S_IWUSR|S_IWGRP | S_IRUGO, timings_mode_show, timings_mode_store);
static DEVICE_ATTR(refresh_mode, S_IWUSR|S_IWGRP | S_IRUGO, refresh_mode_show, refresh_mode_store);
static DEVICE_ATTR(gamma, S_IWUSR|S_IWGRP | S_IRUGO, gamma_show, gamma_store);
static DEVICE_ATTR(contrast, S_IWUSR|S_IWGRP | S_IRUGO, contrast_show, contrast_store);
static DEVICE_ATTR(brightness, S_IWUSR|S_IWGRP | S_IRUGO, brightness_show, brightness_store);
static DEVICE_ATTR(fps_limit, S_IWUSR|S_IWGRP | S_IRUGO, fpsLimit_show, fpsLimit_store);
static DEVICE_ATTR(dither_type, S_IWUSR|S_IWGRP | S_IRUGO, dither_type_show, dither_type_store);
static DEVICE_ATTR(dither_param, S_IWUSR|S_IWGRP | S_IRUGO, dither_parameter_show, dither_parameter_store);
static DEVICE_ATTR(dither_colors, S_IWUSR|S_IWGRP | S_IRUGO, dither_colors_show, dither_colors_store);
static DEVICE_ATTR(manual_mode, S_IWUSR|S_IWGRP | S_IRUGO, manualMode_show, manualMode_store);
static DEVICE_ATTR(eink_temperature, S_IWUSR|S_IWGRP | S_IRUGO, eink_temperature_show, NULL);
static DEVICE_ATTR(temperature_offset, S_IWUSR|S_IWGRP | S_IRUGO, temperature_offset_show, temperature_offset_store);
static DEVICE_ATTR(log_level, S_IWUSR|S_IWGRP | S_IRUGO, logLevel_show, logLevel_store);
static DEVICE_ATTR(clear, S_IWUSR|S_IWGRP | S_IRUGO, NULL, clear_store);
static DEVICE_ATTR(power, S_IWUSR|S_IWGRP | S_IRUGO, power_show, power_store);


static struct attribute *einkinfo_attrs[] = {
	&dev_attr_pixelbits.attr,
	&dev_attr_waveform_mode.attr,
    &dev_attr_timings_mode.attr,
    &dev_attr_refresh_mode.attr,
    &dev_attr_gamma.attr,
    &dev_attr_contrast.attr,
    &dev_attr_brightness.attr,
    &dev_attr_fps_limit.attr,
    &dev_attr_dither_type.attr,
    &dev_attr_dither_param.attr,
    &dev_attr_dither_colors.attr,
    &dev_attr_manual_mode.attr,
    &dev_attr_log_level.attr,
    &dev_attr_clear.attr,
    &dev_attr_power.attr,
    &dev_attr_eink_temperature.attr,
    &dev_attr_temperature_offset.attr,
    
	NULL,
};

static const struct attribute_group einkinfo_attr_group = {
	.attrs = einkinfo_attrs,
};

static int eink_spi_probe(struct spi_device *spi)
{
	int ret = -1;
    EinkHndl_t einkDrv = 0;

    memset((void *)&g_einkData, 0x0, sizeof(struct eink_data));
    g_einkData.spi = spi;

    ret = EinkInit(&einkDrv, spi);
    if (ret != 0)
    {
        return ret;
    }
    g_einkData.einkDrv = einkDrv;
    dev_set_drvdata(&spi->dev, &g_einkData);

    g_einkData.eink_dbg_kobj = kobject_create_and_add("einkinfo", NULL);
	if (!g_einkData.eink_dbg_kobj) {
        dev_err(&spi->dev, "eink failed to create sysfs object\n");
		return -ENOMEM;
    }

	ret = sysfs_create_group(g_einkData.eink_dbg_kobj, &einkinfo_attr_group);
	if (ret)
    {
        /** @todo release eink object */
		kobject_put(g_einkData.eink_dbg_kobj);
    }

    return ret;
}

static int eink_spi_remove(struct spi_device *spi)
{
    EinkDeinit(g_einkData.einkDrv);
    
    sysfs_remove_group(g_einkData.eink_dbg_kobj, &einkinfo_attr_group);
    kobject_put(g_einkData.eink_dbg_kobj);

	printk(KERN_INFO "eink driver: removed\n");
	return 0;
}

static const struct of_device_id eink_spi_of_match[] = 
{
    { .compatible = "eink,wd043wc5", },
    { /* Sentinel */ }
};

static struct spi_driver panel_ed043wc5_driver = 
{
    .driver = {
        .owner = THIS_MODULE,
        .name = "eink_spi",
        .of_match_table = eink_spi_of_match,
	},
	.probe = eink_spi_probe,
	.remove = eink_spi_remove,   
};

static int __init eink_loader_init(void)
{
    return spi_register_driver(&panel_ed043wc5_driver);
}

static void __exit eink_loader_exit(void)
{
    spi_unregister_driver(&panel_ed043wc5_driver);
}

module_init(eink_loader_init);
module_exit(eink_loader_exit);
