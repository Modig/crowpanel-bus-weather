// Tests for text: UTF-8 decoding, Swedish glyph coverage in every UI font,
// that å/ä/ö/é/° render as their own glyphs (not '?' fallbacks), truncation
// with ellipsis and word wrapping.
#include <unity.h>

#include <string>
#include <vector>

#include "../support/pbm.h"
#include "ui/fonts/fonts.h"
#include "ui/text/text_layout.h"
#include "ui/text/utf8.h"

using ui::Font;

void setUp() {}
void tearDown() {}

namespace {

const std::vector<const Font*> kAllFonts = {
    &ui::fonts::kHeaderTitle, &ui::fonts::kHeaderInfo,    &ui::fonts::kDepartureRow,
    &ui::fonts::kFooter,      &ui::fonts::kWeatherDetail, &ui::fonts::kStripLabel,
    &ui::fonts::kStripDetail, &ui::fonts::kMessageTitle,  &ui::fonts::kMessageBody,
};
// The large temperature font only ever shows these (its å/Å are empty).
const char* const kTemperatureChars[] = {"-", "0", "1", "2", "3", "4",
                                         "5", "6", "7", "8", "9", "°"};

const char32_t kSwedish[] = {U'å', U'ä', U'ö', U'Å', U'Ä', U'Ö', U'é', U'°'};

ui::Canvas render(const Font& font, const std::string& text) {
    ui::Canvas canvas(200, 100);
    font.drawText(canvas, 10, 70, text);
    return canvas;
}

}  // namespace

static void test_utf8_decoding() {
    const std::string text = "Åäö é 4°";
    std::size_t pos = 0;
    const char32_t expected[] = {U'Å', U'ä', U'ö', U' ', U'é', U' ', U'4', U'°'};
    for (char32_t cp : expected) {
        TEST_ASSERT_EQUAL_UINT32(cp, ui::nextCodePoint(text, pos));
    }
    TEST_ASSERT_EQUAL(text.size(), pos);
    TEST_ASSERT_EQUAL(8, ui::codePointCount(text));
}

static void test_utf8_malformed_input_never_stalls() {
    const std::string broken =
        "a\xC3"
        "b\xFF\xE2\x82";  // truncated + invalid bytes
    std::size_t pos = 0;
    int count = 0;
    while (pos < broken.size()) {
        ui::nextCodePoint(broken, pos);
        ++count;
    }
    TEST_ASSERT_EQUAL(broken.size(), pos);
    TEST_ASSERT_TRUE(count >= 3);
}

static void test_every_font_has_swedish_glyphs() {
    for (const Font* font : kAllFonts) {
        for (char32_t cp : kSwedish) {
            TEST_ASSERT_TRUE(font->hasGlyph(cp));
        }
        TEST_ASSERT_TRUE(font->hasGlyph(U'?'));   // fallback for anything else
        TEST_ASSERT_FALSE(font->hasGlyph(U'€'));  // outside Latin-1
    }
}

static void test_swedish_letters_render_as_their_own_glyphs() {
    // Each must draw something, and differ from both the '?' fallback and
    // its unaccented base letter.
    const std::pair<const char*, const char*> pairs[] = {{"å", "a"}, {"ä", "a"}, {"ö", "o"},
                                                         {"Å", "A"}, {"Ä", "A"}, {"Ö", "O"},
                                                         {"é", "e"}, {"°", "o"}};
    for (const Font* font : kAllFonts) {
        const ui::Canvas fallback = render(*font, "?");
        const ui::Canvas blank(200, 100);
        for (const auto& [letter, base] : pairs) {
            const ui::Canvas drawn = render(*font, letter);
            TEST_ASSERT_FALSE_MESSAGE(drawn == blank, letter);
            TEST_ASSERT_FALSE_MESSAGE(drawn == fallback, letter);
            TEST_ASSERT_FALSE_MESSAGE(drawn == render(*font, base), letter);
        }
    }
}

static void test_temperature_font_draws_temperatures() {
    const Font& font = ui::fonts::kTemperatureLarge;
    const ui::Canvas blank(200, 100);
    for (const char* c : kTemperatureChars) {
        TEST_ASSERT_FALSE_MESSAGE(render(font, c) == blank, c);
        TEST_ASSERT_FALSE_MESSAGE(render(font, c) == render(font, "?"), c);
    }
}

static void test_unknown_characters_use_fallback() {
    const Font& font = ui::fonts::kFooter;
    TEST_ASSERT_TRUE(render(font, "€") == render(font, "?"));
    TEST_ASSERT_EQUAL(font.textWidth("?"), font.textWidth("€"));
}

static void test_glyph_shape_of_a_ring() {
    // "Å" has a ring above the "A": the rows above the cap height are not empty.
    const Font& font = ui::fonts::kDepartureRow;
    const ui::Canvas withRing = render(font, "Å");
    const ui::Canvas plain = render(font, "A");
    int extraPixelsAboveCap = 0;
    for (int y = 0; y < 70 - font.ascent(); ++y) {
        for (int x = 0; x < 200; ++x) {
            extraPixelsAboveCap +=
                withRing.pixel(x, y) == ui::Color::Black && plain.pixel(x, y) == ui::Color::White;
        }
    }
    TEST_ASSERT_TRUE(extraPixelsAboveCap > 10);
}

static void test_metrics() {
    const Font& row = ui::fonts::kDepartureRow;
    TEST_ASSERT_EQUAL(25, row.ascent());
    TEST_ASSERT_EQUAL(7, row.descent());
    TEST_ASSERT_EQUAL(32, row.lineHeight());
    TEST_ASSERT_EQUAL(0, row.textWidth(""));
    TEST_ASSERT_EQUAL(row.textWidth("54") + row.textWidth("1"), row.textWidth("541"));
}

static void test_truncate_fits_unchanged() {
    const Font& font = ui::fonts::kDepartureRow;
    const std::string text = "Vällingby";
    TEST_ASSERT_EQUAL_STRING("Vällingby",
                             ui::truncateToWidth(font, text, font.textWidth(text)).c_str());
}

static void test_truncate_adds_ellipsis_within_width() {
    const Font& font = ui::fonts::kDepartureRow;
    const std::string text = "Hägersten via Älvsjö, Östberga och Årsta";
    for (int width : {80, 150, 300, 450}) {
        const std::string cut = ui::truncateToWidth(font, text, width);
        TEST_ASSERT_TRUE(font.textWidth(cut) <= width);
        TEST_ASSERT_EQUAL_STRING("...", cut.substr(cut.size() - 3).c_str());
    }
}

static void test_truncate_never_splits_swedish_letters() {
    const Font& font = ui::fonts::kDepartureRow;
    const std::string text = "ÅÅÅÅÅÅÅÅÅÅÅÅ";
    for (int width = 30; width < font.textWidth(text); width += 3) {
        const std::string cut = ui::truncateToWidth(font, text, width);
        const std::string body = cut.substr(0, cut.size() - 3);
        TEST_ASSERT_EQUAL(0, body.size() % 2);  // "Å" is two bytes in UTF-8
        std::size_t pos = 0;
        while (pos < body.size()) {
            TEST_ASSERT_EQUAL_UINT32(U'Å', ui::nextCodePoint(body, pos));
        }
    }
}

static void test_truncate_drops_trailing_space_and_handles_tiny_width() {
    const Font& font = ui::fonts::kDepartureRow;
    const std::string text = "Kista centrum";
    const int width = font.textWidth("Kista ...") + 1;
    TEST_ASSERT_EQUAL_STRING("Kista...", ui::truncateToWidth(font, text, width).c_str());
    TEST_ASSERT_EQUAL_STRING("", ui::truncateToWidth(font, text, 3).c_str());
}

static void test_word_wrap() {
    const Font& font = ui::fonts::kMessageBody;
    const std::string text = "Anslut till Wi-Fi BusDisplay-Setup och öppna 192.168.4.1";
    const auto lines = ui::wrapWords(font, text, 300);
    TEST_ASSERT_TRUE(lines.size() >= 2);
    std::string joined;
    for (const std::string& line : lines) {
        TEST_ASSERT_TRUE(font.textWidth(line) <= 300);
        joined += (joined.empty() ? "" : " ") + line;
    }
    TEST_ASSERT_EQUAL_STRING(text.c_str(), joined.c_str());
    TEST_ASSERT_EQUAL(1, ui::wrapWords(font, text, 2000).size());
    TEST_ASSERT_EQUAL(0, ui::wrapWords(font, "   ", 100).size());
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_utf8_decoding);
    RUN_TEST(test_utf8_malformed_input_never_stalls);
    RUN_TEST(test_every_font_has_swedish_glyphs);
    RUN_TEST(test_swedish_letters_render_as_their_own_glyphs);
    RUN_TEST(test_temperature_font_draws_temperatures);
    RUN_TEST(test_unknown_characters_use_fallback);
    RUN_TEST(test_glyph_shape_of_a_ring);
    RUN_TEST(test_metrics);
    RUN_TEST(test_truncate_fits_unchanged);
    RUN_TEST(test_truncate_adds_ellipsis_within_width);
    RUN_TEST(test_truncate_never_splits_swedish_letters);
    RUN_TEST(test_truncate_drops_trailing_space_and_handles_tiny_width);
    RUN_TEST(test_word_wrap);
    return UNITY_END();
}
