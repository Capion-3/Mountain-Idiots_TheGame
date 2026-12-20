#include "check.h"
#include "../src/font.h"

TEST(ui_font_scale_is_whole_numbers) {
    CHECK(UIScale(18) == 2);
    CHECK(UIScale(32) == 4);
    CHECK(UIScale(64) == 7);
    CHECK(UIScale(8) == 2);   // never smaller than 2x: readable
}

TEST(ui_font_measures_from_its_own_glyph_widths) {
    CHECK(LoadUIFontMetrics("assets/ui/font.txt"));
    // A (5) + gap (1) + I (3) = 9 art pixels, at 2x = 18
    CHECK(MeasureUI("AI", 18) == 18);
    CHECK(MeasureUI("ai", 18) == 18);   // lowercase uses the capitals
    CHECK(MeasureUI("", 18) == 0);
}
