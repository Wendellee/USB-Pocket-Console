#include "font.h"
#include <stddef.h>
#include <limits.h>

static const ui_glyph_t * ui_font_glyph(const ui_font_t * font, unsigned char character)
{
    if ((character < font->first) || (character > font->last))
    {
        character = (unsigned char) '?';
        if ((character < font->first) || (character > font->last)) { return NULL; }
    }
    return &font->glyphs[character - font->first];
}

bool ui_text_measure(const ui_font_t * font, const char * text, ui_text_bounds_t * bounds)
{
    if ((font == NULL) || (text == NULL) || (bounds == NULL)) { return false; }
    int32_t pen_q8 = 0;
    int32_t left = INT16_MAX, top = INT16_MAX, right = INT16_MIN, bottom = INT16_MIN;
    bool ink = false;
    for (; *text != '\0'; ++text)
    {
        const ui_glyph_t * glyph = ui_font_glyph(font, (unsigned char) *text);
        if (glyph == NULL) { continue; }
        int32_t gx = ((pen_q8 + 128) >> 8) + glyph->x_offset;
        if ((glyph->width != 0U) && (glyph->height != 0U))
        {
            if (gx < left) { left = gx; }
            if (glyph->y_offset < top) { top = glyph->y_offset; }
            if ((gx + glyph->width) > right) { right = gx + glyph->width; }
            if ((glyph->y_offset + glyph->height) > bottom) { bottom = glyph->y_offset + glyph->height; }
            ink = true;
        }
        pen_q8 += glyph->advance_q8;
        if (pen_q8 > ((int32_t) INT16_MAX << 8)) { return false; }
    }
    if (!ink) { *bounds = (ui_text_bounds_t) {0}; return true; }
    if ((left < INT16_MIN) || (right > INT16_MAX)) { return false; }
    *bounds = (ui_text_bounds_t) {(int16_t) left, (int16_t) top, (int16_t) right, (int16_t) bottom};
    return true;
}

static uint16_t ui_blend565(uint16_t foreground, uint16_t background, uint32_t alpha)
{
    uint32_t inverse = 15U - alpha;
    uint32_t r = ((((uint32_t) foreground >> 11) * alpha) + (((uint32_t) background >> 11) * inverse) + 7U) / 15U;
    uint32_t g = (((((uint32_t) foreground >> 5) & 63U) * alpha) +
                  ((((uint32_t) background >> 5) & 63U) * inverse) + 7U) / 15U;
    uint32_t b = ((((uint32_t) foreground & 31U) * alpha) + (((uint32_t) background & 31U) * inverse) + 7U) / 15U;
    return (uint16_t) ((r << 11) | (g << 5) | b);
}

void ui_text_render_row(const ui_font_t * font, const char * text,
                        int16_t text_x, int16_t baseline_y, int16_t x, int16_t y,
                        uint16_t width, uint16_t foreground, uint16_t background,
                        uint8_t * output)
{
    if ((font == NULL) || (text == NULL) || (output == NULL)) { return; }
    for (uint32_t i = 0U; i < width; ++i)
    {
        output[2U * i] = (uint8_t) (background >> 8);
        output[2U * i + 1U] = (uint8_t) background;
    }
    int32_t pen_q8 = 0;
    for (; *text != '\0'; ++text)
    {
        const ui_glyph_t * glyph = ui_font_glyph(font, (unsigned char) *text);
        if (glyph == NULL) { continue; }
        int32_t gx = (int32_t) text_x + ((pen_q8 + 128) >> 8) + glyph->x_offset;
        int32_t row = (int32_t) y - baseline_y - glyph->y_offset;
        if ((row >= 0) && (row < glyph->height))
        {
            for (uint32_t column = 0U; column < glyph->width; ++column)
            {
                int32_t target = gx + (int32_t) column - x;
                if ((target < 0) || (target >= width)) { continue; }
                uint32_t pixel = (uint32_t) row * glyph->width + column;
                uint8_t packed = font->bitmap[glyph->offset + pixel / 2U];
                uint32_t alpha = ((pixel & 1U) == 0U) ? (packed >> 4) : (packed & 15U);
                if (alpha != 0U)
                {
                    uint16_t previous = (uint16_t) (((uint16_t) output[2U * (uint32_t) target] << 8) |
                                                    output[2U * (uint32_t) target + 1U]);
                    uint16_t color = ui_blend565(foreground, previous, alpha);
                    output[2U * (uint32_t) target] = (uint8_t) (color >> 8);
                    output[2U * (uint32_t) target + 1U] = (uint8_t) color;
                }
            }
        }
        pen_q8 += glyph->advance_q8;
        if (pen_q8 > ((int32_t) INT16_MAX << 8)) { return; }
    }
}
