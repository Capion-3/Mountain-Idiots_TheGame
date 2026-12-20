#include "check.h"
#include "../src/font.h"

TEST(ui_font_scale_is_whole_numbers) {
    CHECK(UIScale(18) == 2);   // body text
    CHECK(UIScale(32) == 3);   // headings, buttons
    CHECK(UIScale(64) == 6);   // titles
    CHECK(UIScale(8) == 2);   // never smaller than 2x: readable
}

TEST(ui_font_measures_from_its_own_glyph_widths) {
    CHECK(LoadUIFontMetrics("assets/ui/font.txt"));
    // Bold glyphs with a 1-pixel outline that neighbours share: A is 8 wide, I is 6,
    // so "AI" = 7 + 5 + 1 = 13 art pixels, at 2x = 26
    CHECK(MeasureUI("AI", 18) == 26);
    CHECK(MeasureUI("ai", 18) == 26);   // lowercase uses the capitals
    CHECK(MeasureUI("", 18) == 0);
}
