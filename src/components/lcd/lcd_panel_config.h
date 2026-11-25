/*
 * lcd_panel_config.h
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#ifndef LCD_PANEL_CONFIG_H_
#define LCD_PANEL_CONFIG_H_

/* Fixed portrait mode. Offsets follow the supplier example; verify on hardware. */
#define LCD_PANEL_WIDTH       (128U)
#define LCD_PANEL_HEIGHT      (150U)
#define LCD_PANEL_X_OFFSET    (0U)
#define LCD_PANEL_Y_OFFSET    (5U)

/* Supplier example: MY=MX=MV=0, BGR=1. Fixed portrait orientation only.
 * The actual panel color order and offsets still require hardware validation.
 * Do not enable MV (row/column exchange) without updating geometry/offsets.
 */
#define LCD_PANEL_MADCTL                  (0x08U)

/* INVON/INVOFF controls pixel polarity inversion, NOT RGB/BGR order.
 * The active supplier initialization leaves inversion disabled.
 */
#define LCD_PANEL_INVERSION_ENABLED       (0U)

/* Reset and sleep-out delays follow the active supplier example, in ms. */
#define LCD_PANEL_POWER_SETTLE_MS         (80U)
#define LCD_PANEL_RESET_LOW_MS            (80U)
#define LCD_PANEL_RESET_RECOVERY_MS       (120U)
#define LCD_PANEL_SLEEP_OUT_DELAY_MS      (120U)

/* Additional conservative settling margin after enabling display output. */
#define LCD_PANEL_DISPLAY_ON_DELAY_MS     (20U)

#endif /* LCD_PANEL_CONFIG_H_ */

