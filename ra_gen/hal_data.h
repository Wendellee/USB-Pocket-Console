/* generated HAL header file - do not edit */
#ifndef HAL_DATA_H_
#define HAL_DATA_H_
#include <stdint.h>
#include "bsp_api.h"
#include "common_data.h"
#include "r_usb_basic.h"
#include "r_usb_basic_api.h"
#include "r_usb_phid_api.h"
#include "r_qspi.h"
#include "r_spi_flash_api.h"
#include "r_spi.h"
FSP_HEADER
/* Basic on USB Instance. */
extern const usb_instance_t g_usb_device;

/** Access the USB instance using these structures when calling API functions directly (::p_api is not used). */
extern usb_instance_ctrl_t g_usb_device_ctrl;
extern const usb_cfg_t g_usb_device_cfg;

#ifndef NULL
void NULL(void*);
#endif

#if 0 == BSP_CFG_RTOS
#ifndef NULL
void NULL(usb_callback_args_t*);
#endif
#endif

#if 2 == BSP_CFG_RTOS
#ifndef NULL
void NULL(usb_event_info_t *, usb_hdl_t, usb_onoff_t);
#endif
#endif
/** PHID Driver on USB Instance. */
extern const spi_flash_instance_t g_qspi_flash;
extern qspi_instance_ctrl_t g_qspi_flash_ctrl;
extern const spi_flash_cfg_t g_qspi_flash_cfg;
/** SPI on SPI Instance. */
extern const spi_instance_t g_spi_lcd;

/** Access the SPI instance using these structures when calling API functions directly (::p_api is not used). */
extern spi_instance_ctrl_t g_spi_lcd_ctrl;
extern const spi_cfg_t g_spi_lcd_cfg;

/** Callback used by SPI Instance. */
#ifndef lcd_spi_callback
void lcd_spi_callback(spi_callback_args_t *p_args);
#endif

#define RA_NOT_DEFINED (1)
#if (RA_NOT_DEFINED == RA_NOT_DEFINED)
#define g_spi_lcd_P_TRANSFER_TX (NULL)
#else
    #define g_spi_lcd_P_TRANSFER_TX (&RA_NOT_DEFINED)
#endif
#if (RA_NOT_DEFINED == RA_NOT_DEFINED)
#define g_spi_lcd_P_TRANSFER_RX (NULL)
#else
    #define g_spi_lcd_P_TRANSFER_RX (&RA_NOT_DEFINED)
#endif
#undef RA_NOT_DEFINED
void hal_entry(void);
void g_hal_init(void);
FSP_FOOTER
#endif /* HAL_DATA_H_ */
