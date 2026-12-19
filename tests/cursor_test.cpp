#include "check.h"
#include "../src/cursor.h"

#include <algorithm>

TEST(cursor_tip_is_at_the_mouse) {
    // The top-left pixel is the hotspot: it must sit exactly on the mouse position.
    std::vector<CursorPixel> px = CursorPixels({ 100, 50 });
    CHECK(!px.empty());
    bool tipFound = false;
    for (const CursorPixel& p : px) {
        CHECK(p.rect.x >= 100 && p.rect.y >= 50);  // nothing drawn above/left of the tip
        if (p.rect.x == 100 && p.rect.y == 50) tipFound = true;
    }
    CHECK(tipFound);
}

TEST(cursor_pixels_are_scaled_squares) {
    for (const CursorPixel& p : CursorPixels({ 0, 0 })) {
        CHECK_NEAR(p.rect.width, CURSOR_SCALE);
        CHECK_NEAR(p.rect.height, CURSOR_SCALE);
    }
}

TEST(cursor_has_outline_and_fill) {
    int outline = 0, fill = 0;
    for (const CursorPixel& p : CursorPixels({ 0, 0 })) (p.outline ? outline : fill)++;
    CHECK(outline > 0);
    CHECK(fill > 0);
}

TEST(cursor_is_small) {
    float bottom = 0;
    for (const CursorPixel& p : CursorPixels({ 0, 0 })) bottom = std::max(bottom, p.rect.y + p.rect.height);
    CHECK(bottom <= 36.0f);  // at most ~36 px tall on screen
}
