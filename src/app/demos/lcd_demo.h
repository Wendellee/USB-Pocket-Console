/*
 * lcd_demo.h
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#ifndef LCD_DEMO_H_
#define LCD_DEMO_H_

#include "bsp_api.h"

/* 1: show the original test for 3 s, then the selected wallpaper.
 * 0: retain the original test and blinking white block indefinitely.
 */
#define LCD_DEMO_SHOW_PROFILE       (1U)
#define LCD_DEMO_TEST_HOLD_MS       (3000U)

/* Wallpaper selection: 1=original profile, 2=photo, 3=profile_wire.
 * LCD_DEMO_SHOW_PROFILE remains the master wallpaper on/off switch.
 */
#ifndef LCD_DEMO_WALLPAPER
#define LCD_DEMO_WALLPAPER          (1U)
#endif

/* Draw once after lcd_panel_init(): black background, RGB blocks and white
 * edge border. Returns the first drawing error. Does not initialize the panel.
 */
fsp_err_t lcd_demo_run(void);

/* Show the uploaded profile image, fitted and centered without cropping.
 * RGB565 bytes are preconverted in Flash; no PNG decoder/framebuffer needed.
 */
fsp_err_t lcd_demo_show_profile(void);
fsp_err_t lcd_demo_show_photo(void);
fsp_err_t lcd_demo_show_profile_wire(void);
fsp_err_t lcd_demo_show_wallpaper(void);

#endif /* LCD_DEMO_H_ */

