/**
 * @file version.h
 * @brief Firmware version information
 *
 * Version is configured via Kconfig (menuconfig -> Firmware Manager -> Version)
 */

#ifndef VERSION_H
#define VERSION_H

#include "sdkconfig.h"

/*===========================================================================*/
/* Version Macros                                                             */
/*===========================================================================*/

#define FWMGR_VERSION_MAJOR     CONFIG_FWMGR_VERSION_MAJOR
#define FWMGR_VERSION_MINOR     CONFIG_FWMGR_VERSION_MINOR
#define FWMGR_VERSION_PATCH     CONFIG_FWMGR_VERSION_PATCH

/** Version as a single 32-bit number for comparison: 0x00MMNNPP */
#define FWMGR_VERSION_NUMBER    ((FWMGR_VERSION_MAJOR << 16) | \
                                 (FWMGR_VERSION_MINOR << 8) | \
                                 FWMGR_VERSION_PATCH)

/** Stringify helper macros */
#define FWMGR_STR(x)            #x
#define FWMGR_XSTR(x)           FWMGR_STR(x)

/** Version as string: "M.N.P" */
#define FWMGR_VERSION_STRING    FWMGR_XSTR(FWMGR_VERSION_MAJOR) "." \
                                FWMGR_XSTR(FWMGR_VERSION_MINOR) "." \
                                FWMGR_XSTR(FWMGR_VERSION_PATCH)

/** Device type for firmware distribution */
#define FWMGR_DEVICE_TYPE       CONFIG_FWMGR_DEVICE_TYPE

/** Project name for firmware distribution */
#define FWMGR_PROJECT_NAME      "ant-nexus-fwmgr"

#endif /* VERSION_H */
