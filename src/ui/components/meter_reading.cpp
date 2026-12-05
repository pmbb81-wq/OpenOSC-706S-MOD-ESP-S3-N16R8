#include "openosc/ui/components/meter_reading.hpp"
#include "openosc/ui/fonts.hpp"
#include "openosc/ui/format/meter.hpp"
#include <algorithm>
#include <cstring>

namespace openosc::ui {
namespace {
// LVGL's own measure: UTF-8 aware (µ, Ω are two bytes, one glyph each).
int width(const lv_font_t *font, const char *text) {
    lv_point_t size;
    lv_text_get_size(&size, text, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    return size.x;
}
int sign(const lv_font_t *font, const char *magnitude) { return lv_font_get_glyph_width(font, '-', uint8_t(*magnitude)); }
const char *magnitude(const char *text) { return MeterReading::negative(text) ? text + 1 : text; }
} // namespace
bool MeterReading::fits(const char *text, int available, const lv_font_t *font) {
    const char *digits = magnitude(text);
    return sign(font, digits) + width(font, digits) <= available;
}
const lv_font_t *MeterReading::font(const char *text, int available, const ReadingFonts &fonts, bool reserveSign) {
    for (unsigned i = 0; i < fonts.count; ++i) {
        const auto *face = fonts.fonts[i];
        if (reserveSign ? fits(text, available, face) : width(face, text) <= available) return face;
    }
    return fonts.fonts[fonts.count - 1];
}
void MeterReading::show(lv_obj_t *label, const char *text, const lv_font_t *font, bool reserveSign) {
    if (lv_obj_get_style_text_font(label, LV_PART_MAIN) != font) lv_obj_set_style_text_font(label, font, 0);
    const int padding = reserveSign && !negative(text) ? sign(font, text) : 0;
    if (lv_obj_get_style_pad_left(label, LV_PART_MAIN) != padding) lv_obj_set_style_pad_left(label, padding, 0);
    if (std::strcmp(lv_label_get_text(label), text)) lv_label_set_text(label, text);
}
int MeterReading::contentWidth(lv_obj_t *label) {
    return lv_obj_get_style_pad_left(label, LV_PART_MAIN) + width(lv_obj_get_style_text_font(label, LV_PART_MAIN), lv_label_get_text(label));
}
int MeterReading::unitArea(const lv_font_t *font, const char *current) {
    int widest = current ? width(font, current) : 0;
    for (const char *unit : MeterText::ReadingUnits) widest = std::max(widest, width(font, unit));
    return widest;
}
void MeterReading::showRow(lv_obj_t *reading, lv_obj_t *unit, const char *text, const ReadingFonts &fonts,
                           const lv_area_t &box, const lv_area_t &unitBadge, UnitPlacement placement, int gap, bool overload) {
    const auto *unitFont = lv_obj_get_style_text_font(unit, LV_PART_MAIN);
    const int boxWidth = lv_area_get_width(&box);
    // Every font on the largest one's baseline: a fallback size sits on the same line.
    const int baseline = box.y1 + fonts.fonts[0]->line_height - fonts.fonts[0]->base_line;
    const auto place = [baseline](lv_obj_t *label, const lv_font_t *font, int x, int w) {
        lv_obj_set_pos(label, x, baseline - (font->line_height - font->base_line));
        lv_obj_set_size(label, std::max(1, w), font->line_height);
    };
    const auto align = [](lv_obj_t *label, lv_text_align_t value) {
        if (lv_obj_get_style_text_align(label, LV_PART_MAIN) != value) lv_obj_set_style_text_align(label, value, 0);
    };
    if (overload) { // OL across the whole box, no unit beside it.
        const auto *font = MeterReading::font(text, boxWidth, fonts, false);
        align(reading, LV_TEXT_ALIGN_CENTER);
        show(reading, text, font, false);
        place(reading, font, box.x1, boxWidth);
        place(unit, unitFont, box.x2, 1);
        return;
    }
    const bool centred = placement == UnitPlacement::CentredRow;
    const bool above = placement == UnitPlacement::Above;
    const char *suffix = lv_label_get_text(unit);
    const int area = above || lv_obj_is_hidden(unit) ? 0 :
                     centred ? width(unitFont, suffix) : unitArea(unitFont, suffix);
    const int space = area ? gap : 0;
    const auto *font = MeterReading::font(text, boxWidth - space - area, fonts);
    align(reading, LV_TEXT_ALIGN_RIGHT);
    show(reading, text, font);
    const int slot = sign(font, magnitude(text));
    const int digits = contentWidth(reading), whole = digits + space + area;
    const int left = centred ? box.x1 + (boxWidth - (whole - slot)) / 2 - slot : box.x2 + 1 - whole;
    const int x = std::clamp<int>(left, box.x1, std::max<int>(box.x1, box.x2 + 1 - whole));
    place(reading, font, x, digits);
    if (above) {
        align(unit, LV_TEXT_ALIGN_RIGHT); // Its line centred in the badge (on the function sign's row).
        const int lines = unitFont->line_height, badge = lv_area_get_height(&unitBadge);
        lv_obj_set_pos(unit, unitBadge.x1, unitBadge.y1 + (badge - lines) / 2);
        lv_obj_set_size(unit, lv_area_get_width(&unitBadge), std::max(lines, 1));
    } else {
        align(unit, LV_TEXT_ALIGN_LEFT);
        place(unit, unitFont, std::min<int>(x + digits + space, box.x2), area);
    }
}
void MeterReading::release(lv_obj_t *label) {
    if (lv_obj_get_style_pad_left(label, LV_PART_MAIN)) lv_obj_set_style_pad_left(label, 0, 0);
}
void MeterReading::tubes(lv_obj_t *label) {
    lv_obj_add_event_cb(label, [](lv_event_t *event) {
        auto *self = static_cast<lv_obj_t *>(lv_event_get_current_target(event));
        const auto *font = lv_obj_get_style_text_font(self, LV_PART_MAIN);
        if (font != &openosc_nixie_80 && font != &openosc_nixie_72 && font != &openosc_nixie_64 && font != &openosc_nixie_52)
            return; // A fallback size (numeric, UI) has no cathode stack.
        lv_draw_letter_dsc_t letter;
        lv_draw_letter_dsc_init(&letter);
        letter.font = font;
        letter.unicode = 0xE000;
        letter.color = lv_obj_get_style_text_color(self, LV_PART_MAIN);
        letter.opa = UnlitOpacity;
        lv_area_t content;
        lv_obj_get_content_coords(self, &content);
        auto *layer = lv_event_get_layer(event);
        const char *text = lv_label_get_text(self);
        uint32_t index = 0; // Characters, not bytes (lv_label_get_letter_pos).
        for (const char *c = text; *c; ++c) {
            if ((uint8_t(*c) & 0xC0) == 0x80) continue; // A UTF-8 continuation byte.
            if (*c >= '0' && *c <= '9') {
                lv_point_t at;
                lv_label_get_letter_pos(self, index, &at);
                // lv_draw_letter takes the glyph's pivot, the middle of its advance on the base line.
                const lv_point_t point{content.x1 + at.x + lv_font_get_glyph_width(font, '0', 0) / 2,
                                       content.y1 + at.y + font->line_height - font->base_line};
                lv_draw_letter(layer, &letter, &point);
            }
            ++index;
        }
    }, LV_EVENT_DRAW_MAIN_BEGIN, nullptr);
}
} // namespace openosc::ui
