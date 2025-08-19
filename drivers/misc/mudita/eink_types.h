#ifndef EINK_TYPES_H
#define EINK_TYPES_H

typedef void* EinkHndl_t; /**< Public handle to E-Ink driver */

enum EInkState
{
    kEinkStateInvalid = -1,
    kEinkStateUninitialized = 0,
    kEinkStateIdle,
    kEinkStateBusy,
    kEinkStatePartialRefreshing,
    kEinkStateFullRefreshing,
    kEinkStateError
};

enum EInkWaveformType
{
    kEinkWaveformInvalid = -1,
    kEinkWaveformAUTO = 0, /* Auto-mode */
    kEinkWaveformINT, /* Panel initialization / clear screen to white */
    kEinkWaveformA2, /* Animation update, fastest and lowest fidelity, 1bpp */
    kEinkWaveformDU2, /* Direct update, gray to black/white transition, 1bpp */
    kEinkWaveformDU4, /* Direct update, medium fidelity, text to text, 2bpp */
    kEinkWaveformGC16, /* High fidelity, flashing, 4bpp */
    kEinkWaveformGL16, /* High fidelity from white transition, no flashing, 4bpp */
    kEinkWaveformGLR16, /* High fidelity, no flashing, REGAL */
    kEinkWaveformGLD16, /* High fidelity, no flashing, REGAL-D */
    
    kEinkWaveformType_count
};

enum EInkUpdateMode
{
    kEinkUpdateModeInvalid = -1,
    kEinkUpdateModeFull = 0,
    kEinkUpdateModePartial
};

enum EInkRefreshMode
{
    kEinkRefreshInvalid = -1,
    kEinkRefreshDeep,
    kEinkRefreshFast,

    kEinkRefreshMode_count
};

enum EInkBuffering_types
{
    kEinkBufferingUnknown = 0,
    kEinkBufferingSingle = 1,
    kEinkBufferingDouble = 2,
    kEinkBufferingTriple = 3,
    kEinkBufferingMany,

    kEinkBufferingCount
};

enum EInkTimingsMode
{
    kEinkTimingsUnknown = -1,
    kEinkTimingsDeepClean = 0,
    kEinkTimingsHighContrast,
    kEinkTimingsFastRefresh,

    kEinkTimingsMode_count
};

enum EInkPowerState
{
    kEinkPowerInvalid = -1,
    kEinkPowerIdle = 0,
    kEinkPowerEco,
    kEinkPowerStandby,
    kEinkPowerSleep,
    kEinkPowerDeepSleep,
    kEinkPowerPowerOff,

    kEinkPowerState_count

};

enum EInkCommunicationType
{
    kEinkCommUnknown = 0,
    kEinkCommUART = 0x1,
    kEinkCommSPI = 0x2,
    kEinkCommUSB = 0x4,
    kEinkCommI2C = 0x8,

    kEinkComm_other = (int )0xFFFFFFFF
};

enum EInkOrientation
{
    kEinkOrientationHorizontal = 0,
    kEinkOrientationVertical
};

enum EInkColorType
{
    kEinkColorInvalid = -1,
    kEinkColor_ARGB,
    kEinkColor_ABRG,

    kEinkColor_Grey
};

enum EInkDitheringSupport
{
    kEinkDitheringNone = 0,
    kEinkDitheringSoftware,
    kEinkDitheringHardware
};

enum EInkDitheringType
{
    kEinkDitheringTypeNotSpecified = 0,
    kEinkDitheringTypeBayer,
    kEinkDitheringTypeAtkinson,
    kEinkDitheringTypeFloydSteinbergOpt0,
    kEinkDitheringTypeFloydSteinbergOpt1,
    
    kEinkDithering_count
};

enum EInkGammaCorrectionLevel
{
  kEinkGamma_1_00 = -1,
  
  kEinkGamma_0_25 = 0,
  kEinkGamma_0_50,
  kEinkGamma_0_75,
  kEinkGamma_1_25,
  kEinkGamma_1_50,
  kEinkGamma_2_00,
  kEinkGamma_2_20,

  kEinkGamma_count
};

typedef struct EinkPoint
{
	unsigned short x;
	unsigned short y;
} EinkPoint_t;

enum EInkFillPattern 
{
    kEinkPattern_white = 0,
    kEinkPattern_black,

    kEinkPattern_count    
};

/**
 * @brief 
 * 
 */
typedef struct EinkImagePart
{
	EinkPoint_t offset;
	unsigned int width;
	unsigned int height;
} EinkImagePart_t;

struct EinkDummyArea
{
    int offsetX;
    int offsetY;
    int offsetWidth;
    int offsetHeight;
};

/**
 * @brief 
 * dummyOffset can be diffrent for the same model 
 * from diffrent part series
 */
struct EinkDisplayShape
{
    unsigned int width;
    unsigned int height;
    enum EInkOrientation memoryOrganization;
    struct EinkDummyArea dummyArea;
};

struct EinkColor
{
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char alpha;
};

struct EinkImageParams
{
    unsigned int width;
    unsigned int height;
    unsigned int bpp;
    enum EInkOrientation orientation;
    enum EInkColorType color;
};

struct EinkInitParams
{
    enum EInkCommunicationType commType;

    struct EinkDummyArea* dummyArea; /**< Custom dummy Area */
    void* deviceHndl;
    struct EinkDisplayParams* extraParams;
};

#endif // EINK_TYPES_H