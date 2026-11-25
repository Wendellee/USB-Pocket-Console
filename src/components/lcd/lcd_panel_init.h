/*
 * lcd_panel_init.h
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#ifndef LCD_PANEL_INIT_H_
#define LCD_PANEL_INIT_H_

#include "bsp_api.h"

/*
 * Blocking initialization for the fixed-portrait 128x150 module.
 * Opens the LCD port, resets the panel, applies the supplier parameters and
 * enables display output. Call from main code with interrupts enabled.
 * Repeated calls reset/reinitialize the panel. Stops at the first error.
 * FSP_SUCCESS means writes completed, not that panel identity was verified.
 * Does not clear GRAM, draw an image or control the unassigned BLK net.
 */
fsp_err_t lcd_panel_init(void);

#endif /* LCD_PANEL_INIT_H_ */

