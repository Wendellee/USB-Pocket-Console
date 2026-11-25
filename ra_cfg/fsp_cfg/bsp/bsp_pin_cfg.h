/* generated configuration header file - do not edit */
#ifndef BSP_PIN_CFG_H_
#define BSP_PIN_CFG_H_
#include "r_ioport.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

#define JOY_RIGHT (BSP_IO_PORT_04_PIN_02)
#define JOY_CENTER (BSP_IO_PORT_04_PIN_03)
#define JOY_UP (BSP_IO_PORT_04_PIN_04)
#define LCD_RST (BSP_IO_PORT_04_PIN_05)
#define LCD_DC (BSP_IO_PORT_04_PIN_06)
#define LCD_SDA (BSP_IO_PORT_07_PIN_01)
#define LCD_SCL (BSP_IO_PORT_07_PIN_02)
#define LCD_CS (BSP_IO_PORT_07_PIN_03)
#define JOY_LEFT (BSP_IO_PORT_07_PIN_08)
#define JOY_DOWN (BSP_IO_PORT_07_PIN_09)

extern const ioport_cfg_t g_bsp_pin_cfg; /* R7FA6M5BH3CFB.pincfg */

void BSP_PinConfigSecurityInit();

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif /* BSP_PIN_CFG_H_ */
