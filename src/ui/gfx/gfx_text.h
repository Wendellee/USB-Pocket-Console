#ifndef GFX_TEXT_H_
#define GFX_TEXT_H_

#include "bsp_api.h"
#include "font.h"

/* Draw a clipped rectangle of one text line, including its background.
 * y/baseline coordinates may be offscreen for animation. Main loop only.
 */
fsp_err_t gfx_text_draw_region(const ui_font_t * font, const char * text,
                               int16_t text_x, int16_t baseline_y,
                               int16_t x, int16_t y, uint16_t width, uint16_t height,
                               uint16_t foreground, uint16_t background);

#endif /* GFX_TEXT_H_ */
