#ifndef UI_LABEL_H_
#define UI_LABEL_H_
#include "ui/gfx/gfx_text.h"
fsp_err_t ui_label_draw(const ui_font_t * font, const char * text, int16_t x, int16_t baseline,
                        uint16_t width, uint16_t foreground, uint16_t background);
#endif
