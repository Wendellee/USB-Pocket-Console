#ifndef UI_FONT_H_
#define UI_FONT_H_

#include <stdbool.h>
#include <stdint.h>

/* 4-bit alpha bitmap: high nibble first, row-major, tightly packed per glyph. */
typedef struct
{
    uint32_t offset;
    uint16_t advance_q8;
    uint8_t width;
    uint8_t height;
    int8_t x_offset;
    int8_t y_offset; /* Relative to text baseline, usually negative. */
} ui_glyph_t;

typedef struct
{
    const uint8_t * bitmap;
    const ui_glyph_t * glyphs;
    uint8_t first;
    uint8_t last;
    uint8_t ascent;
    uint8_t descent;
} ui_font_t;

/* Ink bounds of one ASCII line relative to x=0 and baseline=0. */
typedef struct
{
    int16_t left;
    int16_t top;
    int16_t right;  /* Exclusive. */
    int16_t bottom; /* Exclusive. */
} ui_text_bounds_t;

bool ui_text_measure(const ui_font_t * font, const char * text, ui_text_bounds_t * bounds);
/* Render one RGB565 scanline; clips text to [x,x+width), paints background.
 * No MCU/FSP dependency. Caller supplies width*2 bytes of storage.
 */
void ui_text_render_row(const ui_font_t * font, const char * text,
                        int16_t text_x, int16_t baseline_y, int16_t x, int16_t y,
                        uint16_t width, uint16_t foreground, uint16_t background,
                        uint8_t * output);

#endif /* UI_FONT_H_ */
