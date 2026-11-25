#include "ui_label.h"
fsp_err_t ui_label_draw(const ui_font_t * font, const char * text, int16_t x, int16_t baseline,
                        uint16_t width, uint16_t foreground, uint16_t background)
{
    return gfx_text_draw_region(font, text, x, baseline, x, (int16_t)(baseline - font->ascent),
                                width, (uint16_t)(font->ascent + font->descent), foreground, background);
}
