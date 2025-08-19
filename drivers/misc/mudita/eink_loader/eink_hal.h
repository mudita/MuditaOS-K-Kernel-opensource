/*
 * Copyright (C) 2025 Mudita Ltd.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

#ifndef EINK_HAL_H
#define EINK_HAL_H

#include "eink_types.h"

struct EinkHal;
typedef struct EinkHal* EinkHalHndl_t;

typedef struct EinkCallbackTable {
    int (*init)(EinkHndl_t* eink, void* commHndl);
    int (*deinit)(EinkHndl_t* eink);
    int (*wakeup)(EinkHndl_t const eink);
    int (*sleep)(EinkHndl_t const eink);
    int (*powerOff)(EinkHndl_t const eink, int state);
    int (*clearScreen)(EinkHndl_t const eink, enum EInkFillPattern pattern, unsigned int restoreFrame);
    int (*writeImage)(EinkHndl_t const eink, unsigned char* image);
    int (*writeImagePart)(EinkHndl_t const eink, unsigned char* image, EinkImagePart_t srcParams, EinkImagePart_t destParams);
    int (*refreshScreen)(EinkHndl_t const eink);
    int (*getBpp)(EinkHndl_t const eink, unsigned int* bpp);
    int (*setBpp)(EinkHndl_t const eink, unsigned int bpp);
    int (*getWaveformMode)(EinkHndl_t const eink, enum EInkWaveformType* mode);
    int (*setWaveformType)(EinkHndl_t const eink, enum EInkWaveformType type);
    const char* (*getWaveformModeName)(enum EInkWaveformType type);
    enum EInkWaveformType (*decodeWaveformModeName)(const char* waveformName);
    int (*setTconTimingsMode)(EinkHndl_t const eink, enum EInkTimingsMode mode);
    int (*getTconTimingsMode)(EinkHndl_t const eink, enum EInkTimingsMode* timings);
    const char* (*getTconTimingsModeName)(enum EInkTimingsMode type);
    enum EInkTimingsMode (*decodeTconTimingsModeName)(const char* timingName);
    enum EInkRefreshMode (*decodeRefreshModeName)(const char* modeName);
    const char* (*getRefreshModeName)(enum EInkRefreshMode refrehMode);
    int (*getRefreshMode)(EinkHndl_t const eink, enum EInkRefreshMode* refreshMode);
    int (*setRefreshMode)(EinkHndl_t const eink, enum EInkRefreshMode mode);
    enum EInkState (*getState)(EinkHndl_t const eink);
    int (*getUpdateMode)(EinkHndl_t const eink, enum EInkUpdateMode* mode);
    int (*getDisplayShape)(EinkHndl_t const eink, struct EinkDisplayShape* retShape);
    int (*setContrast)(EinkHndl_t const eink, unsigned char contrastDec);
    int (*getContrast)(EinkHndl_t const eink, unsigned char* retContrastDec);
    int (*setBrightness)(EinkHndl_t const eink, unsigned char level);
    int (*getBrightness)(EinkHndl_t const eink, unsigned char* retLevel);
    int (*setGammaCorrection)(EinkHndl_t const eink, enum EInkGammaCorrectionLevel level);
    int (*getGammaCorrection)(EinkHndl_t const eink, enum EInkGammaCorrectionLevel* retLevel);
    int (*getDitheringParameter)(EinkHndl_t const eink, int* retValue);
    int (*setDitheringParameter)(EinkHndl_t const eink, int value);
    int (*getDitheringType)(EinkHndl_t const eink, enum EInkDitheringType* retType);
    int (*setDitheringType)(EinkHndl_t const eink, enum EInkDitheringType type);
    int (*getTemperatureCorrection)(EinkHndl_t const eink, int* retCorrection);
    int (*setTemperatureCorrection)(EinkHndl_t const eink, int correction);
    int (*getTemperature)(EinkHndl_t const eink, int* retTemperature);
    int (*enableManualMode)(EinkHndl_t const eink, unsigned int enable);
    int (*getManualMode)(EinkHndl_t const eink, unsigned int* retEnable);
    void (*setFpsLimit)(unsigned int fpsLimit);
    int (*getFpsLimit)(void);
} EinkCallbackTable_t;

int eink_registerCallbackTable(const EinkCallbackTable_t* cbTable);
const EinkCallbackTable_t* eink_getCallback(void);

int eink_initHal(struct EinkHal** einkHalHndl, struct EinkInitParams* const params);
int eink_deinitHal(struct EinkHal** einkHalHndl);

int eink_powerUpSequence(struct EinkHal* const hw);
int eink_powerDownSequence(struct EinkHal* const hw);

int eink_write(struct EinkHal* hw, void* buf, unsigned int size);
int eink_read(struct EinkHal* hw, void* buf, unsigned int size);

int eink_isReady(struct EinkHal* const hw);
void eink_waitForReady(struct EinkHal* const hw);

int eink_get_battery_capacity(void);

void setEinkHalDebugLogLevel(int level);
int getEinkHalDebugLogLevel(void);

#endif // EINK_HAL_H