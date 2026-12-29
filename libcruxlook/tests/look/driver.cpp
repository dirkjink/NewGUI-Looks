// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcruxlook/crux_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/image_registry.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// The names GoogleTest looks up beside the type.
namespace ngui::test {
// NOLINTNEXTLINE(readability-identifier-naming,misc-use-internal-linkage)
void PrintTo(const Rgba8& color, std::ostream* out) {
  *out << '(' << int{color.r} << ", " << int{color.g} << ", " << int{color.b}
       << ", " << int{color.a} << ')';
}
}  // namespace ngui::test

namespace {

using namespace ngui;
using look::ColorRole;
using look::ControlState;
using look::ControlStateFlags;
using test::Rgba8;

constexpr Rgba8 rgb(std::uint32_t value) {
  return {.r = static_cast<std::uint8_t>(value >> 16U),
          .g = static_cast<std::uint8_t>(value >> 8U),
          .b = static_cast<std::uint8_t>(value),
          .a = 255};
}

constexpr gfx::Color color(std::uint32_t value) {
  const Rgba8 pixel = rgb(value);
  return gfx::Color::from_rgba8(pixel.r, pixel.g, pixel.b, 255);
}

using Drawing = std::function<void(const look::ControlLook&, look::DrawContext&,
                                   gfx::Rect&)>;

// What \a draw leaves on the window's background, width x height pixels at
// scale 1; \a draw gets the whole area as its rectangle.
test::Image drawn(float width, float height, const Drawing& draw,
                  bool dark = false) {
  const look::Palette palette = cruxlook::crux_palette(dark);
  const gfx::Rect area{0, 0, width, height};
  gfx::Canvas canvas(area);
  canvas.fill_rect(area, {.color = palette.get(ColorRole::panel_background)});
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  gfx::Rect rect = area;
  draw(*cruxlook::create_crux_look(), context, rect);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    ADD_FAILURE() << image.error().message;
    return {};
  }
  return *image;
}

// Whether two pixels are the same but for rounding.
testing::AssertionResult is_near(const Rgba8& actual, const Rgba8& expected,
                                 int tolerance = 2) {
  if (std::abs(actual.r - expected.r) <= tolerance &&
      std::abs(actual.g - expected.g) <= tolerance &&
      std::abs(actual.b - expected.b) <= tolerance) {
    return testing::AssertionSuccess();
  }
  return testing::AssertionFailure()
         << testing::PrintToString(actual) << " instead of "
         << testing::PrintToString(expected);
}

Rgba8 pixel(const gfx::Color& given) {
  const auto channel = [](float value) {
    return static_cast<std::uint8_t>(std::lround(value * 255));
  };
  return {.r = channel(given.r),
          .g = channel(given.g),
          .b = channel(given.b),
          .a = 255};
}

constexpr Rgba8 white = rgb(0xFFFFFF);
constexpr Rgba8 black = rgb(0x000000);

// The colors measured with GTK 2.6 in Debian 3.1 (docs/crux-look.md,
// "Colors").
constexpr Rgba8 paper = rgb(0xDDDDDD);
constexpr Rgba8 ink = black;
constexpr Rgba8 gray = rgb(0x555555);
constexpr Rgba8 off_line = rgb(0x636563);
constexpr Rgba8 off_face = rgb(0xCECFCE);
constexpr Rgba8 accent = rgb(0x508083);

float seen(const gfx::Color& given) {
  return (0.3F * given.r) + (0.59F * given.g) + (0.11F * given.b);
}

// The pixels of \a image from (x, y) on that are near \a wanted, a row a line.
std::string pattern(const test::Image& image, const gfx::Rect& area,
                    const Rgba8& wanted, int tolerance = 2) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      rows += is_near(image.at(x, y), wanted, tolerance) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

std::int64_t count(const std::string& rows) {
  return std::ranges::count(rows, '#');
}

// Whether the pixels of a column or row of \a image, from (x, y) on, are the
// measured ones.
testing::AssertionResult are_near(const test::Image& image, std::int32_t x,
                                  std::int32_t y, bool down,
                                  const std::vector<std::uint32_t>& measured,
                                  int tolerance = 3) {
  testing::AssertionResult result = testing::AssertionSuccess();
  for (std::size_t i = 0; i < measured.size(); i++) {
    const auto step = static_cast<std::int32_t>(i);
    const testing::AssertionResult each =
        is_near(down ? image.at(x, y + step) : image.at(x + step, y),
                rgb(measured[i]), tolerance);
    if (!each) {
      if (result) {
        result = testing::AssertionFailure();
      }
      result << "\n  pixel " << i << ": " << each.message();
    }
  }
  return result;
}

testing::AssertionResult column_is(const test::Image& image, std::int32_t x,
                                   const std::vector<std::uint32_t>& measured,
                                   int tolerance = 3) {
  return are_near(image, x, 0, true, measured, tolerance);
}

testing::AssertionResult row_is(const test::Image& image, std::int32_t y,
                                const std::vector<std::uint32_t>& measured,
                                int tolerance = 3) {
  return are_near(image, 0, y, false, measured, tolerance);
}

test::Image button(ControlStateFlags flags, bool dark = false,
                   float height = 23) {
  return drawn(
      80, height,
      [flags](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
        const gfx::Color base{};
        look.draw_button_frame(context, rect, base, base, flags);
        look.draw_button_background(context, rect, base, flags);
      },
      dark);
}

// Shapes each text as one glyph, so that its color is recorded; the default
// text system of a test has no font.
class OneGlyphText : public text::TextSystem {
 public:
  [[nodiscard]] float font_size(text::FontRole /*role*/) const override {
    return 14;
  }
  [[nodiscard]] text::FontHeight height(
      text::FontRole /*role*/) const override {
    return {.ascent = 11, .descent = 3, .leading = 0};
  }
  [[nodiscard]] float string_width(std::string_view /*text*/,
                                   text::FontRole /*role*/) const override {
    return 10;
  }
  [[nodiscard]] std::string truncate(std::string_view text, float /*width*/,
                                     text::TruncationMode /*mode*/,
                                     text::FontRole /*role*/) const override {
    return std::string(text);
  }
  [[nodiscard]] text::ShapedText shape(std::string_view /*text*/,
                                       text::FontRole /*role*/) const override {
    text::ShapedText shaped;
    shaped.font = 1;
    shaped.size_px = 14;
    shaped.glyphs.push_back(1);
    shaped.positions.emplace_back(0.0F, 0.0F);
    shaped.advance = 10;
    return shaped;
  }
};

std::vector<test::LookCall> every_call(const look::ControlLook& look) {
  std::vector<test::LookCall> calls = test::every_look_call(look);
  for (test::LookCall& call : test::every_added_look_call(look)) {
    calls.push_back(std::move(call));
  }
  return calls;
}

TEST(CruxLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_crux_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "crux", the name
  //   "Crux" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(cruxlook::register_crux_look(registry).has_value());
  const auto again = cruxlook::register_crux_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(cruxlook::crux_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "crux");
  EXPECT_EQ(info.display_name, "Crux");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(CruxLookTest, HasTheColorsOfEazel) {
  // What is tested: crux_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = cruxlook::crux_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = panel_text, .expected = black},
        Role{.role = document_background, .expected = white},
        Role{.role = list_background, .expected = white},
        Role{.role = list_selected_background, .expected = accent},
        Role{.role = list_selected_item_text, .expected = black},
        Role{.role = menu_selected_background, .expected = accent},
        Role{.role = menu_selected_item_text, .expected = white},
        Role{.role = window_tab, .expected = accent},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_text, .expected = white},
        Role{.role = window_border, .expected = black},
        Role{.role = window_inactive_border, .expected = rgb(0x666666)},
        Role{.role = status_bar, .expected = accent},
        Role{.role = tool_tip_background, .expected = paper},
        Role{.role = tool_tip_text, .expected = black}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = cruxlook::crux_palette(dark);
    for (const Pair& pair :
         {Pair{.text = panel_text, .below = panel_background},
          Pair{.text = document_text, .below = document_background},
          Pair{.text = menu_item_text, .below = menu_background},
          Pair{.text = menu_item_text, .below = panel_background},
          Pair{.text = menu_selected_item_text,
               .below = menu_selected_background},
          Pair{.text = list_item_text, .below = list_background},
          Pair{.text = list_selected_item_text,
               .below = list_selected_background},
          Pair{.text = window_text, .below = window_tab},
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.4F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        cruxlook::create_crux_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(CruxLookTest, FollowsTheAccent) {
  // What is tested: crux_palette() with a green, a yellow, a dark blue and an
  //   invalid accent, in both variants.
  // Success criteria: title bars, thumbs and what is chosen are the accent;
  //   windows keep their color; text on it can be read; the title on yellow is
  //   black; the invalid color (a NaN) gives the look's own.
  // Why it matters: the theme writes the title in white and lists in black
  //   whatever the accent is; a NaN would draw nothing.
  for (const bool dark : {false, true}) {
    for (const std::uint32_t given : {0x4E9A06U, 0xFFE000U, 0x202080U}) {
      SCOPED_TRACE(testing::Message() << dark << ' ' << given);
      const gfx::Color wanted = color(given);
      const look::Palette palette = cruxlook::crux_palette(dark, wanted);
      for (const ColorRole role :
           {ColorRole::status_bar, ColorRole::window_tab,
            ColorRole::keyboard_navigation, ColorRole::list_selected_background,
            ColorRole::menu_selected_background}) {
        EXPECT_EQ(palette.get(role), wanted) << static_cast<int>(role);
      }
      EXPECT_EQ(palette.get(ColorRole::panel_background),
                cruxlook::crux_palette(dark).get(ColorRole::panel_background));
      for (const ColorRole role :
           {ColorRole::list_selected_item_text,
            ColorRole::menu_selected_item_text, ColorRole::window_text}) {
        EXPECT_GT(std::fabs(seen(wanted) - seen(palette.get(role))), 0.4F)
            << static_cast<int>(role);
      }
    }
  }
  EXPECT_EQ(cruxlook::crux_palette(false, color(0xFFE000))
                .get(ColorRole::window_text),
            color(0x000000));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(cruxlook::crux_palette(false, broken).get(ColorRole::window_tab),
            color(0x508083));
}

TEST(CruxLookTest, DrawsButtonsAsMeasured) {
  // What is tested: every pixel from above to below in the middle of a button
  //   of 80 x 23, in every state, one of 25 as the default one, and rows with
  //   the left and right edges.
  // Success criteria: the measured colors within 4 of 255: a sheet of metal in
  //   a black line without its corners, light above and at the left and with a
  //   shade below; lighter under the mouse, darker when pressed, and on, with
  //   the light below; flat when disabled; a second black line around the
  //   default one; the focus is a line in the accent around a smaller button.
  // Why it matters: neighboring pixels differ by one or two steps; only numbers
  //   show whether they are the original's.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::vector<std::uint32_t> measured;
  };
  for (const Case& check :
       {Case{.name = "rest",
             .flags = {},
             .measured = {0x000000, 0xFFFFFF, 0xDDDDDD, 0xE6E6E6, 0xE3E3E3,
                          0xE0E0E0, 0xDDDDDD, 0xDADADA, 0xD7D7D7, 0xD4D4D4,
                          0xD1D1D1, 0xCECECE, 0xCBCBCB, 0xC8C8C8, 0xC5C5C5,
                          0xC2C2C2, 0xBFBFBF, 0xBCBCBC, 0xB9B9B9, 0xB6B6B6,
                          0xB3B3B3, 0x9B9B9B, 0x000000}},
        Case{.name = "hover",
             .flags = ControlState::hover,
             .measured = {0x000000, 0xFFFFFF, 0xEEEEEE, 0xF7F7F7, 0xF4F4F4,
                          0xF1F1F1, 0xEEEEEE, 0xEBEBEB, 0xE8E8E8, 0xE5E5E5,
                          0xE2E2E2, 0xDFDFDF, 0xDCDCDC, 0xD9D9D9, 0xD6D6D6,
                          0xD3D3D3, 0xD0D0D0, 0xCDCDCD, 0xCACACA, 0xC7C7C7,
                          0xC4C4C4, 0xA7A7A7, 0x000000}},
        Case{.name = "pressed",
             .flags = ControlState::clicked,
             .measured = {0x000000, 0xF4F4F4, 0xBBBBBB, 0xC3C3C3, 0xC0C0C0,
                          0xBDBDBD, 0xBABABA, 0xB8B8B8, 0xB5B5B5, 0xB2B2B2,
                          0xAFAFAF, 0xACACAC, 0xA9A9A9, 0xA6A6A6, 0xA3A3A3,
                          0xA0A0A0, 0x9D9D9D, 0x9A9A9A, 0x979797, 0x949494,
                          0x919191, 0x838383, 0x000000}},
        Case{.name = "on",
             .flags = ControlState::activated,
             .measured = {0x000000, 0x838383, 0xBBBBBB, 0xC3C3C3, 0xC0C0C0,
                          0xBDBDBD, 0xBABABA, 0xB8B8B8, 0xB5B5B5, 0xB2B2B2,
                          0xAFAFAF, 0xACACAC, 0xA9A9A9, 0xA6A6A6, 0xA3A3A3,
                          0xA0A0A0, 0x9D9D9D, 0x9A9A9A, 0x979797, 0x949494,
                          0x919191, 0xF4F4F4, 0x000000}},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .measured = {0x636563, 0xCECFCE, 0xCECFCE, 0xCECFCE, 0xCECFCE,
                          0xCECFCE, 0xCECFCE, 0xCECFCE, 0xCECFCE, 0xCECFCE,
                          0xCECFCE, 0xCECFCE, 0xCECFCE, 0xCECFCE, 0xCECFCE,
                          0xCECFCE, 0xCECFCE, 0xCECFCE, 0xCECFCE, 0xCECFCE,
                          0xCECFCE, 0x636563, 0xCECFCE}},
        Case{.name = "focus",
             .flags = ControlState::focused,
             .measured = {0x508083, 0x000000, 0xFFFFFF, 0xDDDDDD, 0xE5E5E5,
                          0xE1E1E1, 0xDEDEDE, 0xDBDBDB, 0xD8D8D8, 0xD4D4D4,
                          0xD1D1D1, 0xCECECE, 0xCBCBCB, 0xC7C7C7, 0xC4C4C4,
                          0xC1C1C1, 0xBEBEBE, 0xBABABA, 0xB7B7B7, 0xB4B4B4,
                          0x9B9B9B, 0x000000, 0x508083}},
        Case{.name = "default",
             .flags = ControlState::default_button,
             .measured = {0x000000, 0x000000, 0xFFFFFF, 0xDDDDDD, 0xE6E6E6,
                          0xE3E3E3, 0xE0E0E0, 0xDDDDDD, 0xDADADA, 0xD7D7D7,
                          0xD4D4D4, 0xD1D1D1, 0xCECECE, 0xCBCBCB, 0xC8C8C8,
                          0xC5C5C5, 0xC2C2C2, 0xBFBFBF, 0xBCBCBC, 0xB9B9B9,
                          0xB6B6B6, 0xB3B3B3, 0x9B9B9B, 0x000000, 0x000000}}}) {
    SCOPED_TRACE(check.name);
    const auto height = static_cast<float>(check.measured.size());
    EXPECT_TRUE(
        column_is(button(check.flags, false, height), 20, check.measured, 4));
  }
  const test::Image rest = button({});
  EXPECT_TRUE(
      row_is(rest, 11, {0x000000, 0xFFFFFF, 0xDDDDDD, 0xCECECE, 0xCECECE}, 4));
  EXPECT_TRUE(are_near(
      rest, 74, 11, false,
      {0xCECECE, 0xCECECE, 0xCECECE, 0xCECECE, 0x9B9B9B, 0x000000}, 4));
  EXPECT_TRUE(is_near(rest.at(0, 0), paper));
  EXPECT_TRUE(is_near(rest.at(1, 0), black));
  EXPECT_TRUE(is_near(rest.at(0, 1), black));
}

TEST(CruxLookTest, RingsTheFocus) {
  // What is tested: the outer pixels of a button with the focus, in both
  //   variants, and of a disabled one that has it.
  // Success criteria: all around the accent, which can be told from the window;
  //   none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image = button(ControlState::focused, dark);
    EXPECT_EQ(count(pattern(image, {0, 0, 80, 1}, accent)), 80);
    EXPECT_EQ(count(pattern(image, {0, 22, 80, 23}, accent)), 80);
    EXPECT_EQ(count(pattern(image, {0, 0, 1, 23}, accent)), 23);
    EXPECT_EQ(count(pattern(image, {79, 0, 80, 23}, accent)), 23);
    EXPECT_GT(std::abs(accent.g - button({}, dark).at(0, 0).g), 50);
  }
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {0, 0, 80, 23}, accent)), 0);
}

TEST(CruxLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button's black
  //   line, and under the mouse its light surface.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  const test::Image hot = button(flat | ControlState::hover);
  EXPECT_TRUE(column_is(
      hot, 40, {0x000000, 0xFFFFFF, 0xEEEEEE, 0xF7F7F7, 0xF4F4F4, 0xF1F1F1,
                0xEEEEEE, 0xEBEBEB, 0xE8E8E8, 0xE5E5E5, 0xE2E2E2, 0xDFDFDF,
                0xDCDCDC, 0xD9D9D9, 0xD6D6D6, 0xD3D3D3, 0xD0D0D0, 0xCDCDCD,
                0xCACACA, 0xC7C7C7, 0xC4C4C4, 0xA7A7A7, 0x000000},
      4));
  for (const ControlState state :
       {ControlState::clicked, ControlState::activated}) {
    EXPECT_TRUE(is_near(button(flat | state).at(40, 0), black));
  }
}

TEST(CruxLookTest, EtchesDisabledLabels) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on and disabled.
  // Success criteria: once in the text's color; disabled twice, first in white
  //   a pixel to the lower right and over it in gray, as measured.
  // Why it matters: drawn in the other order the gray would lie under the
  //   white and could not be read.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags) {
    const look::Palette palette = cruxlook::crux_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    cruxlook::create_crux_look()->draw_label(
        context, "Look", area, {}, flags | ControlState::is_control,
        layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                          .vertical = layout::VerticalAlignment::middle},
        &given);
    std::vector<Written> written;
    const gfx::DisplayListRef list = canvas.finish();
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        const auto& run = operation.as<gfx::GlyphRunRecord>();
        written.push_back({.color = pixel(run.color), .origin = run.origin});
      }
    }
    return written;
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
    const std::vector<Written> once = label(flags);
    ASSERT_EQ(once.size(), 1U);
    EXPECT_TRUE(is_near(once.front().color, ink));
  }
  const std::vector<Written> twice = label(ControlState::disabled);
  ASSERT_EQ(twice.size(), 2U);
  EXPECT_TRUE(is_near(twice.front().color, white));
  EXPECT_TRUE(is_near(twice.back().color, gray));
  EXPECT_FLOAT_EQ(twice.front().origin.x, twice.back().origin.x + 1);
  EXPECT_FLOAT_EQ(twice.front().origin.y, twice.back().origin.y + 1);
}

test::Image mark(bool radio, ControlStateFlags flags, bool dark = false) {
  return drawn(
      16, 16,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        if (radio) {
          look.draw_radio_button(context, rect, {}, flags);
        } else {
          look.draw_check_box(context, rect, {}, flags);
        }
      },
      dark);
}

TEST(CruxLookTest, DrawsMarksAsMeasured) {
  // What is tested: check boxes and radio buttons of 16 x 16 off, on, under the
  //   mouse, pressed and disabled, a check box between on and off, and both
  //   variants.
  // Success criteria: the measured box of 12 x 12 within 8 of 255 and the
  //   measured pixels of the tick; the ball is light at its upper left, and on
  //   it is a dent, dark there, with a black dot; between on and off there is a
  //   bar; a pressed mark differs from one at rest.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  const ControlStateFlags on = ControlState::activated;
  constexpr int tolerance = 8;
  const test::Image off = mark(false, {});
  EXPECT_TRUE(
      are_near(off, 6, 2, true,
               {0x000000, 0xFFFFFF, 0xDFE0DF, 0xDBDCDB, 0xD5D7D5, 0xCFD0CF,
                0xC9CAC8, 0xC2C3C3, 0xBCBDBC, 0xACADAC, 0x7E7F7E, 0x000000},
               tolerance));
  EXPECT_TRUE(
      are_near(off, 2, 8, false,
               {0x000000, 0xFFFFFF, 0xC9C9C8, 0xC9CAC9, 0xC9CAC8, 0xC9CAC8,
                0xC9C9C8, 0xC9CAC9, 0xC9CAC8, 0xC9CAC8, 0x7E7F7E, 0x000000},
               tolerance));
  EXPECT_TRUE(is_near(off.at(1, 8), paper));
  const test::Image hot = mark(false, ControlState::hover);
  EXPECT_TRUE(
      are_near(hot, 6, 2, true,
               {0x000000, 0xFFFFFF, 0xEFEFEF, 0xEDEDED, 0xEAEBEA, 0xE7E7E7,
                0xE4E4E4, 0xE1E1E0, 0xDEDEDD, 0xD5D6D5, 0xBEBFBE, 0x000000},
               tolerance));
  const test::Image disabled = mark(false, on | ControlState::disabled);
  EXPECT_TRUE(
      are_near(disabled, 2, 3, false,
               {0x636563, 0xCFD0CF, 0xCFD0CF, 0xCFD0CF, 0xCFD0CF, 0xCFD0CF,
                0xCFD0CF, 0xCFD0CF, 0xCFD0CF, 0xCFD0CF, 0xCFD0CF, 0x636563},
               tolerance));

  // the tick: what is black in the original is far darker than the rest
  const std::string measured =
      "..........\n"
      "........#.\n"
      ".......###\n"
      "..#...###.\n"
      ".###.###..\n"
      "..#####...\n"
      "...###....\n"
      "....#.....\n"
      "..........\n"
      "..........\n";
  const test::Image checked = mark(false, on);
  std::string tick;
  for (std::int32_t y = 0; y < 10; y++) {
    for (std::int32_t x = 0; x < 10; x++) {
      tick += checked.at(x + 3, y + 3).g < 0x48 ? '#' : '.';
    }
    tick += '\n';
  }
  EXPECT_EQ(tick, measured);

  struct Place {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::uint32_t color = 0;
  };
  constexpr int round_tolerance = 26;
  const test::Image ball = mark(true, {});
  for (const Place& place :
       std::vector<Place>{{.x = 5, .y = 5, .color = 0xF0F0F0},
                          {.x = 8, .y = 5, .color = 0xE0E1E0},
                          {.x = 10, .y = 4, .color = 0xCACACA},
                          {.x = 7, .y = 8, .color = 0xC2C2C2},
                          {.x = 10, .y = 10, .color = 0x898989},
                          {.x = 5, .y = 8, .color = 0xD7D8D7},
                          {.x = 8, .y = 11, .color = 0x8A8B8A},
                          {.x = 11, .y = 8, .color = 0x979797}}) {
    EXPECT_TRUE(
        is_near(ball.at(place.x, place.y), rgb(place.color), round_tolerance))
        << place.x << ' ' << place.y;
  }
  const test::Image dent = mark(true, on);
  for (const Place& place :
       std::vector<Place>{{.x = 5, .y = 5, .color = 0x575757},
                          {.x = 8, .y = 5, .color = 0x1D1C1C},
                          {.x = 7, .y = 7, .color = 0x222222},
                          {.x = 11, .y = 10, .color = 0xA4A4A4},
                          {.x = 5, .y = 8, .color = 0x1E1D1D},
                          {.x = 9, .y = 11, .color = 0xA7A7A7},
                          {.x = 12, .y = 8, .color = 0x919191}}) {
    EXPECT_TRUE(
        is_near(dent.at(place.x, place.y), rgb(place.color), round_tolerance))
        << place.x << ' ' << place.y;
  }

  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_EQ(count(pattern(mixed, {4, 4, 12, 12}, black)), 12);
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    EXPECT_LT(mark(radio, ControlState::clicked).at(6, 6).g,
              mark(radio, {}).at(6, 6).g - 20);
    // in the dark the marks can be told apart too
    const auto bright = [radio](ControlStateFlags flags) {
      const test::Image image = mark(radio, flags, true);
      int pixels = 0;
      for (std::int32_t i = 0; i < 16 * 16; i++) {
        pixels += image.at(i % 16, i / 16).g > 0xA0 ? 1 : 0;
      }
      return pixels;
    };
    EXPECT_EQ(bright({}), 0);
    EXPECT_GT(bright(on), 10);
  }
}

TEST(CruxLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: two pixels in the accent on every side of the mark, as
  //   measured; the mark itself stays as it is.
  // Why it matters: one could not find the focus without it.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        // the outer pixels of a ring are smooth, as in the original
        constexpr int smooth = 14;
        EXPECT_TRUE(is_near(with.at(8, 0), accent, smooth));
        EXPECT_TRUE(is_near(with.at(8, 1), accent));
        EXPECT_TRUE(is_near(with.at(0, 8), accent, smooth));
        EXPECT_TRUE(is_near(with.at(14, 8), accent));
        EXPECT_EQ(with.at(8, 8), without.at(8, 8));
      }
    }
  }
}

TEST(CruxLookTest, DrawsTheIconOfAToolButton) {
  // What is tested: a flat button of 30 x 30 with an icon of 20 x 20 and no
  //   label, as in a tool bar: its frame, background and label drawn by the
  //   linked look.
  // Success criteria: the icon's red in the middle, the window's color at the
  //   edge.
  // Why it matters: such a button has nothing but its icon; a look that leaves
  //   it out shows an empty tool bar.
  const std::vector<std::uint8_t> red = [] {
    std::vector<std::uint8_t> bytes;
    for (int i = 0; i < 20 * 20; i++) {
      bytes.insert(bytes.end(), {255, 0, 0, 255});
    }
    return bytes;
  }();
  gfx::ImageRegistry& images = gfx::ImageRegistry::get_default();
  const auto icon =
      images.add({.width = 20, .height = 20, .stride = 80, .bytes = red});
  if (!icon.has_value()) {
    FAIL() << icon.error().message;
  }
  const test::Image tool = drawn(
      30, 30,
      [&icon](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
        const gfx::Color base{};
        const ControlStateFlags flat = ControlState::flat;
        look.draw_button_frame(context, rect, base, base, flat);
        look.draw_button_background(context, rect, base, flat);
        look.draw_label(
            context, "", *icon, rect, base, flat,
            layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                              .vertical = layout::VerticalAlignment::middle});
      });
  EXPECT_TRUE(is_near(tool.at(15, 15), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(tool.at(1, 1), paper));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(CruxLookTest, SwitchesMoveTheirButton) {
  // What is tested: a switch of 40 x 19, off, on, on but disabled, and with the
  //   focus.
  // Success criteria: off, the button is in the left half and the groove gray;
  //   on, it is in the right one and the rest has the accent; no accent when
  //   disabled; the focus is a line around it.
  // Why it matters: NewGUI has this control and GTK 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 19,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const auto is_colored = [](const Rgba8& pixel) {
    return pixel.g > pixel.r + 25;
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_GT(toggle({}).at(10, 4).g, 0xDC);
  EXPECT_TRUE(is_near(toggle({}).at(30, 9), rgb(0xC8C8C8), 6));
  EXPECT_GT(toggle(on).at(30, 4).g, 0xDC);
  EXPECT_TRUE(is_colored(toggle(on).at(10, 5)));
  EXPECT_TRUE(is_colored(toggle(on).at(10, 13)));
  EXPECT_FALSE(is_colored(toggle(on | ControlState::disabled).at(10, 9)));
  EXPECT_TRUE(is_near(toggle(ControlState::focused).at(20, 0), accent));
}

TEST(CruxLookTest, FillsProgressBars) {
  // What is tested: every pixel from above to below of a progress bar of
  //   90 x 20 at 40 percent, in the filled part and in the empty one, a row of
  //   it, and one in a color of the application.
  // Success criteria: the measured colors within 9 of 255: a bar that gets
  //   darker downwards in a sunk groove, with a black line at its end; the
  //   application's color takes the place of the accent.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](std::uint32_t bar) {
    return drawn(90, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar), 36);
                 });
  };
  const test::Image image = progress(0x508083);
  constexpr int tolerance = 9;
  EXPECT_TRUE(column_is(
      image, 15,
      {0xADADAD, 0x000000, 0x85A7A9, 0x588689, 0x538285, 0x538285, 0x4D7B7E,
       0x487477, 0x456E71, 0x3F6668, 0x3A5E60, 0x365759, 0x365759, 0x325052,
       0x2E4A4C, 0x2B4546, 0x2A4344, 0x1C2D2E, 0x000000, 0xE7E7E7},
      tolerance));
  EXPECT_TRUE(column_is(
      image, 60,
      {0xADADAD, 0x000000, 0x7F7F7F, 0xA8A8A8, 0xC3C3C3, 0xCBCBCB, 0xCBCBCB,
       0xCCCCCC, 0xCCCCCC, 0xCCCCCC, 0xCCCCCC, 0xCCCCCC, 0xCCCCCC, 0xCCCCCC,
       0xCCCCCC, 0xCCCCCC, 0xCCCCCC, 0xC3C3C3, 0x000000, 0xE7E7E7},
      tolerance));
  EXPECT_TRUE(
      row_is(image, 9,
             {0xADADAD, 0x000000, 0x799EA0, 0x4D7B7E, 0x446D6F, 0x3F6668}, 12));
  EXPECT_TRUE(is_near(image.at(35, 9), black));
  EXPECT_GT(image.at(37, 9).g, 0x90);
  EXPECT_TRUE(
      are_near(image, 87, 9, false, {0xC3C3C3, 0x000000, 0xE7E7E7}, tolerance));
  // the green measured in the theme's own way of changing its accent
  EXPECT_TRUE(is_near(progress(0x4E9A06).at(15, 9), rgb(0x3E7B04), 12));
}

TEST(CruxLookTest, DrawsSliders) {
  // What is tested: a slider's bar in a view of 100 x 30, in both directions,
  //   with the look's colors and with the application's; the size of the thumb,
  //   and every pixel from above to below of the thumb at rest, with the focus
  //   and disabled.
  // Success criteria: the measured tube of 9 and its shadow within 26 of 255,
  //   which has a color only if the application gives one, from below when
  //   upright; a thumb of 16 x 11 at a font of 12, in the accent, with room for
  //   the focus of 2 around it; no accent when disabled.
  // Why it matters: the thumb is what one takes, and it shows the value.
  const auto slider = [](layout::Orientation orientation, bool filled,
                         ControlStateFlags flags = {}) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(
        level ? 100 : 30, level ? 30 : 100,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& /*rect*/) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(
              context,
              level ? gfx::Rect{0, 12, 100, 19} : gfx::Rect{12, 0, 19, 100}, {},
              filled ? color(0x00C000) : bar, bar, 0.4F, flags, orientation);
        });
  };
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  constexpr int rough = 26;
  const test::Image own = slider(across, false);
  EXPECT_TRUE(are_near(
      own, 20, 10, true,
      {0xDDDDDD, 0x000000, 0xDEE2DE, 0xFFFFFF, 0xFFFFFF, 0xDEE2DE, 0xACAEAC,
       0xACAEAC, 0x7B7D7B, 0x000000, 0x9EA09E, 0x9EA09E, 0xC7C6C7},
      rough));
  EXPECT_TRUE(are_near(
      slider(upright, false), 10, 40, false,
      {0xDDDDDD, 0x000000, 0xDEE2DE, 0xFFFFFF, 0xFFFFFF, 0xDEE2DE, 0xACAEAC,
       0xACAEAC, 0x7B7D7B, 0x000000, 0x9EA09E, 0x9EA09E, 0xC7C6C7},
      rough));
  EXPECT_EQ(own.at(20, 15), own.at(60, 15));
  const test::Image colored = slider(across, true);
  EXPECT_GT(colored.at(20, 15).g, colored.at(20, 15).r + 80);
  EXPECT_EQ(colored.at(60, 15), own.at(60, 15));
  const test::Image tall = slider(upright, true);
  EXPECT_GT(tall.at(15, 80).g, tall.at(15, 80).r + 80);
  EXPECT_LT(tall.at(15, 40).g, tall.at(15, 40).r + 40);
  const test::Image disabled = slider(across, true, ControlState::disabled);
  EXPECT_LT(disabled.at(20, 15).g, disabled.at(20, 15).r + 40);

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = cruxlook::create_crux_look();
  const gfx::Size size{std::round(20 * factor), std::round(15 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags) {
    return drawn(20, 15,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags, across);
                 });
  };
  const test::Image rest = thumb({});
  EXPECT_TRUE(
      are_near(rest, 10, 2, true,
               {0x000000, 0x97B4B6, 0xBED0D1, 0x97B4B6, 0x6A9395, 0x538285,
                0x4A7679, 0x3D6264, 0x2E4A4C, 0x1F3233, 0x000000},
               rough));
  EXPECT_TRUE(is_near(rest.at(10, 1), paper));
  EXPECT_TRUE(is_near(rest.at(2, 7), black));
  EXPECT_TRUE(is_near(rest.at(17, 7), black));
  // the light line near its beginning and the dark one near its end
  EXPECT_GT(rest.at(4, 7).g, rest.at(10, 7).g + 20);
  EXPECT_LT(rest.at(15, 7).g, rest.at(10, 7).g - 20);
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(10, 0), accent));
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(0, 7), accent));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(10, 2), off_line));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(10, 7), off_face));
}

TEST(CruxLookTest, TabsOpenToTheirPage) {
  // What is tested: every pixel across the selected and another tab, 27 deep
  //   with the page's two lines, at each side of a tab view.
  // Success criteria: the measured colors within 14 of 255: the selected one is
  //   two pixels higher and has no line towards the page; the other is dark and
  //   stands on the page's black line; tabs above and at the left are light at
  //   their outer side, the others dark, and there the page throws a shadow.
  // Why it matters: tabs can be at any side of their page; a line in between
  //   would cut the selected tab from what it belongs to.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(27, 27,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     gfx::Rect bar = rect;
                     look.draw_tab_frame(context, bar, {}, {},
                                         look::all_borders, BorderStyle::fancy,
                                         side);
                     if (selected) {
                       look.draw_active_tab(context, rect, {}, {},
                                            look::all_borders, side);
                     } else {
                       look.draw_inactive_tab(context, rect, {}, {},
                                              look::all_borders, side);
                     }
                   });
    };
    const bool far =
        side == look::Border::bottom || side == look::Border::right;
    // the pixels from the bar's outer edge on, in the middle of the tab
    const auto expect = [side, far](
                            const test::Image& image,
                            const std::vector<std::uint32_t>& measured) {
      for (std::size_t i = 0; i < measured.size(); i++) {
        const auto depth = static_cast<std::int32_t>(i);
        const std::int32_t at = far ? 26 - depth : depth;
        const bool level =
            side == look::Border::top || side == look::Border::bottom;
        EXPECT_TRUE(is_near(level ? image.at(13, at) : image.at(at, 13),
                            rgb(measured[i]), 14))
            << depth;
      }
    };
    if (far) {
      expect(
          tab(true),
          {0x000000, 0x9F9F9F, 0xA4A4A4, 0xACABAC, 0xB5B4B5, 0xC7C8C7, 0xD1D0D0,
           0xD8D8D8, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD,
           0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD,
           0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD});
      expect(
          tab(false),
          {0xDDDDDD, 0xDDDDDD, 0x000000, 0x6B6B6B, 0x717171, 0x7A797A, 0x838383,
           0x8D8E8E, 0x969697, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C,
           0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9B9B9B, 0x989898, 0x929292, 0x888888,
           0x7C7C7C, 0x6B6B6B, 0x585858, 0x444444, 0x000000, 0x9B9B9B});
    } else {
      expect(
          tab(true),
          {0x000000, 0xFFFFFF, 0xFFFFFF, 0xF9FAFA, 0xF2F2F3, 0xEAE9E9, 0xE2E2E2,
           0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD,
           0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD,
           0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD});
      expect(
          tab(false),
          {0xDDDDDD, 0xDDDDDD, 0x000000, 0xCBCBCB, 0xC6C6C6, 0xC0C0C0, 0xB7B7B8,
           0xAFB0AF, 0xA8A7A7, 0xA1A1A0, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C,
           0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C, 0x9C9C9C,
           0x9B9B9B, 0x989898, 0x919191, 0x868686, 0x000000, 0xFFFFFF});
    }
  }
}

TEST(CruxLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 15 x 150 and one of 150 x 15 with a thumb
  //   from 43 to 80, at rest, under the mouse and with nothing to scroll; a
  //   button at rest, under the mouse and pressed.
  // Success criteria: across the bar the measured rails and thumb within 14 of
  //   255; the thumb has two grooves in its middle and gets lighter under the
  //   mouse; with nothing to scroll it takes all between the buttons; the
  //   buttons throw a shadow on the rails; the arrow is black.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 150, upright ? 150 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 43, 14, 80} : gfx::Rect{43, 1, 80, 14};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  constexpr int tolerance = 14;
  const auto expect_across = [&](ControlStateFlags flags, std::int32_t along,
                                 const std::vector<std::uint32_t>& measured) {
    SCOPED_TRACE(along);
    EXPECT_TRUE(row_is(bar(layout::Orientation::vertical, flags), along,
                       measured, tolerance));
    EXPECT_TRUE(column_is(bar(layout::Orientation::horizontal, flags), along,
                          measured, tolerance));
  };
  expect_across({}, 35,
                {0x929392, 0x000000, 0xD4D3D4, 0xB8B7B7, 0xB8B7B7, 0x838483,
                 0x555454, 0x666666, 0x767676, 0xC8C7C8, 0xB4B3B3, 0xB7B6B6,
                 0x838483, 0x000000, 0xDDDDDD});
  expect_across({}, 50,
                {0x929392, 0x000000, 0x8BABAD, 0x5C898C, 0x608C8F, 0x5C898C,
                 0x578588, 0x518184, 0x4D7C7F, 0x4A7679, 0x467073, 0x436B6D,
                 0x2B4647, 0x000000, 0xDDDDDD});
  expect_across(ControlState::hover, 50,
                {0x929392, 0x000000, 0xD8E3E3, 0x9AB6B8, 0x9EB9BA, 0x9AB6B8,
                 0x92B0B2, 0x8BABAD, 0x81A4A6, 0x769C9E, 0x6B9496, 0x638E91,
                 0x3A5D5F, 0x000000, 0xDDDDDD});
  // the shadow of the button above
  expect_across({}, 14,
                {0x929392, 0x000000, 0x646364, 0x565656, 0x565656, 0x3E3E3E,
                 0x282828, 0x303030, 0x383838, 0x5E5E5E, 0x545454, 0x565555,
                 0x3E3E3E, 0x000000, 0xDDDDDD});
  const test::Image rest = bar(layout::Orientation::vertical, {});
  // the two grooves
  EXPECT_LT(rest.at(8, 58).g, 0x40);
  EXPECT_LT(rest.at(8, 62).g, 0x40);
  EXPECT_GT(rest.at(8, 60).g, 0x80);
  const test::Image idle =
      bar(layout::Orientation::vertical, ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(7, 13), black));
  EXPECT_TRUE(is_near(idle.at(4, 30), rgb(0x608C8F), tolerance));
  EXPECT_TRUE(is_near(idle.at(4, 120), rgb(0x608C8F), tolerance));
  EXPECT_TRUE(is_near(idle.at(7, 136), black));
  EXPECT_TRUE(cruxlook::create_crux_look()->has_scroll_bar_arrows());

  const auto end = [](ControlStateFlags flags, bool down,
                      layout::Orientation orientation =
                          layout::Orientation::vertical) {
    return drawn(15, 15,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& /*rect*/) {
                   look.draw_scroll_bar_button(
                       context, {1, 1, 14, 14}, {}, {}, flags,
                       orientation == layout::Orientation::vertical
                           ? look::ArrowDirection::up
                           : look::ArrowDirection::left,
                       orientation, down);
                 });
  };
  const test::Image button = end({}, false);
  // like the rails it gets darker across the bar, not along it
  constexpr int rough = 18;
  const std::vector<std::uint32_t> across{
      0x000000, 0xE4E4E3, 0xDDDDDD, 0xDDDDDD, 0xD6D5D6, 0xCDCDCE, 0xC5C4C4,
      0xBCBBBB, 0xB4B2B2, 0xABAAAA, 0xABAAAA, 0xA4A3A2, 0x000000};
  EXPECT_TRUE(are_near(button, 1, 11, false, across, rough));
  EXPECT_TRUE(are_near(
      button, 2, 1, true,
      {0x000000, 0xF3F3F3, 0xE4E3E4, 0xE3E3E4, 0xE3E3E3, 0xE4E3E4, 0xE3E3E4,
       0xE4E3E3, 0xE4E4E4, 0xE3E3E4, 0xE4E4E3, 0xA9A8A9, 0x000000},
      rough));
  EXPECT_TRUE(are_near(
      end({}, false, layout::Orientation::horizontal), 11, 1, true,
      {0x000000, 0xF5F5F5, 0xE3E3E4, 0xDEDDDD, 0xD6D6D6, 0xCECECD, 0xC5C4C5,
       0xBCBBBC, 0xB3B2B2, 0xABAAAB, 0xA3A2A2, 0x747474, 0x000000},
      rough));
  EXPECT_TRUE(is_near(button.at(7, 9), black, 10));
  EXPECT_TRUE(is_near(button.at(7, 7), black, 60));
  EXPECT_GT(end(ControlState::hover, false).at(3, 3).g, 0xF0);
  EXPECT_LT(end({}, true).at(3, 3).g, button.at(3, 3).g - 15);
  // the original's arrow stays black with nothing to scroll
  EXPECT_EQ(end(ControlState::disabled, false).at(7, 9), button.at(7, 9));
}

TEST(CruxLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; a menu of 66 x 70
  //   with a selected item of 17, the marks of items and the arrow of one with
  //   a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the measured colors within 6 of 255: the bar is a sheet
  //   of metal, whose lower black line NewGUI draws; the item is a bar in the
  //   accent with dark lines above and below; a light line in the menu at the
  //   left and a shade at the right; mark and arrow have the color of the text
  //   beside them; no shadow.
  // Why it matters: the selected item is what a click chooses; an arrow in the
  //   color of the item would vanish.
  constexpr int tolerance = 6;
  const test::Image bar =
      drawn(60, 24,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 3, 35, 22};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_TRUE(column_is(
      bar, 50, {0x000000, 0xFFFFFF, 0xDDDDDD, 0xE6E6E6, 0xE4E4E4, 0xE1E1E1,
                0xDEDEDE, 0xDBDBDB, 0xD9D9D9, 0xD6D6D6, 0xD3D3D3, 0xD0D0D0,
                0xCECECE, 0xCBCBCB, 0xC8C8C8, 0xC5C5C5, 0xC3C3C3, 0xC0C0C0,
                0xBDBDBD, 0xBBBBBB, 0xB8B8B8, 0xB5B5B5, 0xB2B2B2, 0x9B9B9B},
      tolerance));
  EXPECT_TRUE(is_near(bar.at(20, 3), rgb(0x284041), tolerance));
  EXPECT_TRUE(is_near(bar.at(20, 11), accent));

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      66, 70,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        const gfx::Color selected =
            context.palette.get(ColorRole::menu_selected_item_text);
        look.draw_menu_background(context, rect, {}, {});
        EXPECT_EQ(rect, (gfx::Rect{1, 1, 65, 69}));
        gfx::Rect item{0, 2, 66, 19};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        gfx::Rect arrow{44, 2, 60, 19};
        look.draw_arrow_shape(context, arrow, selected,
                              look::ArrowDirection::right, {}, menu_tint);
        look.draw_menu_item_mark(context, {0, 40, 30, 57}, text, {});
      });
  EXPECT_TRUE(row_is(menu, 35, {0xFFFFFF, 0xDDDDDD}));
  EXPECT_TRUE(are_near(menu, 64, 35, false, {0xDDDDDD, 0x9B9B9B}));
  EXPECT_TRUE(
      are_near(menu, 35, 2, true,
               {0x284041, 0x355557, 0x426B6D, 0x508083, 0x508083, 0x508083,
                0x508083, 0x508083, 0x508083, 0x508083, 0x508083, 0x508083,
                0x508083, 0x508083, 0x508083, 0x456F71, 0x3A5E60},
               tolerance));
  EXPECT_TRUE(row_is(menu, 10, {0xFFFFFF, 0xDDDDDD, 0x508083}));
  int arrow_pixels = 0;
  for (std::int32_t i = 0; i < 16 * 15; i++) {
    arrow_pixels += menu.at(44 + (i % 16), 3 + (i / 16)).r > 0xC0 ? 1 : 0;
  }
  EXPECT_GE(arrow_pixels, 8);
  int mark_pixels = 0;
  for (std::int32_t i = 0; i < 14 * 14; i++) {
    mark_pixels += menu.at(6 + (i % 14), 42 + (i / 14)).g < 0x60 ? 1 : 0;
  }
  EXPECT_GE(mark_pixels, 15);
  EXPECT_EQ(cruxlook::create_crux_look()->menu_bar_item_text_color(
                cruxlook::crux_palette(false)),
            color(0xFFFFFF));
  EXPECT_EQ(cruxlook::create_crux_look()->menu_shadow_insets(), look::Insets{});
}

TEST(CruxLookTest, DropDownsHaveTwoArrows) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 23 at rest, with
  //   the focus, under the mouse and disabled: every pixel from above to below,
  //   and what is at its right.
  // Success criteria: a button's surface within 4 of 255; the measured pixels
  //   of the short line and of the two arrows; the focus gives it a line in the
  //   accent; gray arrows when disabled.
  // Why it matters: NewGUI draws it in two parts, and the gradient must not
  //   break between them; the sign tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 23,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // the bar knows nothing of the focus
                   ControlStateFlags bar = flags;
                   bar.set(ControlState::focused, false);
                   look.draw_menu_field_background(context, rect, base, true,
                                                   bar);
                 });
  };
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const test::Image rest = field({});
  EXPECT_TRUE(column_is(
      rest, 45, {0x000000, 0xFFFFFF, 0xDDDDDD, 0xE6E6E6, 0xE3E3E3, 0xE0E0E0,
                 0xDDDDDD, 0xDADADA, 0xD7D7D7, 0xD4D4D4, 0xD1D1D1, 0xCECECE,
                 0xCBCBCB, 0xC8C8C8, 0xC5C5C5, 0xC2C2C2, 0xBFBFBF, 0xBCBCBC,
                 0xB9B9B9, 0xB6B6B6, 0xB3B3B3, 0x9B9B9B, 0x000000},
      4));
  EXPECT_TRUE(
      column_is(field(ControlState::hover), 45,
                {0x000000, 0xFFFFFF, 0xEEEEEE, 0xF7F7F7, 0xF4F4F4, 0xF1F1F1,
                 0xEEEEEE, 0xEBEBEB, 0xE8E8E8, 0xE5E5E5, 0xE2E2E2, 0xDFDFDF,
                 0xDCDCDC, 0xD9D9D9, 0xD6D6D6, 0xD3D3D3, 0xD0D0D0, 0xCDCDCD,
                 0xCACACA, 0xC7C7C7, 0xC4C4C4, 0xA7A7A7, 0x000000},
                4));
  EXPECT_TRUE(are_near(rest, 57, 11, false,
                       {0xCECECE, 0xCECECE, 0x9B9B9B, 0xFFFFFF, 0xCECECE}, 4));
  EXPECT_TRUE(is_near(rest.at(59, 7), rgb(0xDADADA), 4));
  EXPECT_TRUE(is_near(rest.at(59, 15), rgb(0xC2C2C2), 4));
  // the arrows, of which the slanting edges are smooth here
  const std::string measured =
      ".........\n"
      "....#....\n"
      "...###...\n"
      "..#####..\n"
      ".#######.\n"
      ".........\n"
      ".........\n"
      ".#######.\n"
      "..#####..\n"
      "...###...\n"
      "....#....\n"
      ".........\n";
  std::string arrows;
  for (std::int32_t y = 5; y < 17; y++) {
    for (std::int32_t x = 65; x < 74; x++) {
      arrows += rest.at(x, y).g < 0x70 ? '#' : '.';
    }
    arrows += '\n';
  }
  EXPECT_EQ(arrows, measured);
  EXPECT_TRUE(is_near(field(ControlState::focused).at(20, 0), accent));
  EXPECT_TRUE(is_near(field(ControlState::focused).at(20, 1), black));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(20, 0), off_line));
  EXPECT_EQ(count(pattern(disabled, {60, 3, 77, 20}, ink)), 0);
  EXPECT_GT(count(pattern(disabled, {60, 3, 77, 20}, gray)), 12);
}

TEST(CruxLookTest, SpinnerButtonsLieInTheField) {
  // What is tested: a spinner's button of 20 x 21 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled.
  // Success criteria: a sheet of metal behind the field's black line, whose
  //   light and shade are the measured ones within 6 of 255; both ways of
  //   pressing it make it darker; the sign's area is right of the line.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect area{};
  const auto spinner = [&area](ControlStateFlags flags) {
    return drawn(20, 21,
                 [flags, &area](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   area = rect;
                 });
  };
  const test::Image rest = spinner({});
  EXPECT_TRUE(row_is(rest, 10, {0x000000, 0xFFFFFF, 0xD3D3D3}, 6));
  EXPECT_TRUE(is_near(rest.at(10, 1), rgb(0xE8E8E8), 6));
  EXPECT_TRUE(is_near(rest.at(10, 19), rgb(0xB8B8B8), 6));
  EXPECT_TRUE(is_near(rest.at(10, 20), rgb(0x9B9B9B), 6));
  EXPECT_EQ(area, (gfx::Rect{1, 0, 20, 21}));
  EXPECT_GT(spinner(ControlState::hover).at(10, 10).g, rest.at(10, 10).g);
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    EXPECT_LT(spinner(held).at(10, 10).g, rest.at(10, 10).g - 15);
  }
  EXPECT_TRUE(is_near(spinner(ControlState::disabled).at(0, 10), off_line));
}

TEST(CruxLookTest, FramesTextFields) {
  // What is tested: the pixels at the edges of a text field of 80 x 25 in its
  //   states and both variants, and the backgrounds the look names for its text
  //   and for selected text.
  // Success criteria: the measured ones: a black line, sunk into the window by
  //   a shade above and light below; two lines in the accent around it with the
  //   focus; gray lines when disabled; red when invalid; the background named
  //   is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = cruxlook::create_crux_look();
  const auto field = [](ControlStateFlags flags, bool dark = false) {
    return drawn(
        80, 25,
        [flags](const look::ControlLook& given, look::DrawContext& context,
                gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {}, flags);
        },
        dark);
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    const test::Image rest = field(flags);
    EXPECT_TRUE(column_is(
        rest, 40,
        {0x9B9B9B, 0x000000, 0xCDCDCD, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF,
         0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF,
         0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF,
         0xFFFFFF, 0xFFFFFF, 0x000000, 0xFFFFFF}));
    EXPECT_TRUE(row_is(rest, 12, {0x9B9B9B, 0x000000, 0xCDCDCD, 0xFFFFFF}));
    EXPECT_TRUE(are_near(rest, 76, 12, false,
                         {0xFFFFFF, 0xFFFFFF, 0x000000, 0xFFFFFF}));
  }
  const test::Image focused = field(ControlState::focused);
  EXPECT_TRUE(column_is(
      focused, 40,
      {0x508083, 0x508083, 0x000000, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF,
       0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF,
       0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF,
       0xFFFFFF, 0x000000, 0x508083, 0x508083}));
  EXPECT_TRUE(row_is(focused, 12, {0x508083, 0x508083, 0x000000, 0xFFFFFF}));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(column_is(
      disabled, 40,
      {0x636563, 0xCECFCE, 0xCECFCE, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD,
       0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD,
       0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD, 0xDDDDDD,
       0xDDDDDD, 0xCECFCE, 0x636563, 0xCECFCE}));
  const look::Palette light = cruxlook::crux_palette(false);
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::disabled)}) {
    const auto background = look->text_control_background(light, {}, flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), field(flags).at(40, 12)));
  }
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image invalid = field(ControlState::invalid, dark);
    EXPECT_GT(invalid.at(40, 0).r, invalid.at(40, 0).b + 80);
    EXPECT_GT(invalid.at(40, 1).r, invalid.at(40, 1).b + 80);
    const look::Palette palette = cruxlook::crux_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(CruxLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a group has a line cut into the window, dark and light,
  //   and room within; a list has a line, which with the focus takes the
  //   accent.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the accent one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(row_is(group, 20, {0x9B9B9B, 0xFFFFFF, 0xDDDDDD}));
  EXPECT_TRUE(are_near(group, 57, 20, false, {0xDDDDDD, 0x9B9B9B, 0xFFFFFF}));
  EXPECT_TRUE(are_near(group, 30, 37, true, {0xDDDDDD, 0x9B9B9B, 0xFFFFFF}));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);

  const auto list = [](ControlStateFlags flags) {
    return drawn(60, 40,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_scroll_view_frame(context, rect, {}, {}, {},
                                               BorderStyle::fancy, flags);
                 });
  };
  EXPECT_TRUE(is_near(list({}).at(30, 0), black));
  EXPECT_TRUE(is_near(list(ControlState::focused).at(30, 0), accent));
}

TEST(CruxLookTest, SplittersHaveDots) {
  // What is tested: the splitter of a split view beside each other, 9 x 80 and
  //   7 x 80, and of one above each other, 80 x 9; one of a single pixel.
  // Success criteria: across the splitter the measured pixels, without the
  //   outer two where there is no room; in the middle five dark pixels with a
  //   light one behind each; nothing is drawn beyond a pixel.
  // Why it matters: the dots are all that shows that one can take it.
  const auto splitter = [](float width, float height) {
    return drawn(width, height,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_splitter(
                       context, rect,
                       context.palette.get(ColorRole::panel_background),
                       width < height ? layout::Orientation::horizontal
                                      : layout::Orientation::vertical);
                 });
  };
  const test::Image wide = splitter(9, 80);
  EXPECT_TRUE(row_is(wide, 47,
                     {0xFFFFFF, 0x000000, 0xC6C6C6, 0xC6C6C6, 0xC6C6C6,
                      0xC6C6C6, 0xC6C6C6, 0x000000, 0x9B9B9B},
                     6));
  EXPECT_TRUE(is_near(wide.at(4, 10), rgb(0xE6E6E6), 12));
  EXPECT_TRUE(is_near(wide.at(4, 70), rgb(0xB3B3B3), 12));
  const std::vector<std::uint32_t> dots{0x9B9B9B, 0xFFFFFF, 0x9B9B9B, 0xFFFFFF,
                                        0x9B9B9B, 0xFFFFFF, 0x9B9B9B, 0xFFFFFF,
                                        0x9B9B9B, 0xFFFFFF};
  EXPECT_TRUE(are_near(wide, 4, 35, true, dots));
  EXPECT_TRUE(are_near(splitter(80, 9), 35, 4, false, dots));
  const test::Image narrow = splitter(7, 80);
  EXPECT_TRUE(is_near(narrow.at(0, 20), black));
  EXPECT_TRUE(is_near(narrow.at(6, 20), black));
  EXPECT_TRUE(are_near(narrow, 3, 35, true, dots));
  EXPECT_EQ(count(pattern(splitter(1, 80), {0, 0, 1, 80}, black)), 80);
}

TEST(CruxLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = cruxlook::create_crux_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(cruxlook::crux_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(cruxlook::crux_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(CruxLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   triangle of a closed and an open row.
  // Success criteria: the accent from edge to edge; the mouse marks nothing;
  // the
  //   text stays black on it, as in the original; the measured column title
  //   within 4 of 255; the triangles have a black outline and are white inside.
  // Why it matters: the selection is what the next command acts on.
  const auto look = cruxlook::create_crux_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = cruxlook::crux_palette(dark);
    for (const look::ListKind kind :
         {look::ListKind::list, look::ListKind::outline,
          look::ListKind::columns, look::ListKind::sidebar_list,
          look::ListKind::sidebar_outline}) {
      SCOPED_TRACE(testing::Message()
                   << dark << ", " << static_cast<int>(kind));
      const auto row = [&](ControlStateFlags flags) {
        return drawn(
            100, 21,
            [kind, flags](const look::ControlLook& given,
                          look::DrawContext& context, gfx::Rect& rect) {
              given.draw_list_row(context, rect, {}, flags, kind);
            },
            dark);
      };
      if (!dark) {
        EXPECT_TRUE(is_near(row(selected).at(0, 0), accent));
        EXPECT_TRUE(is_near(row(selected).at(99, 20), accent));
      }
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(dark ? 0xFFFFFF : 0x000000));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E6 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x262626 : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(60, 22,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  EXPECT_TRUE(column_is(
      title({}), 30,
      {0xFFFFFF, 0xDDDDDD, 0xE6E6E6, 0xE3E3E3, 0xE0E0E0, 0xDDDDDD, 0xDADADA,
       0xD7D7D7, 0xD4D4D4, 0xD1D1D1, 0xCECECE, 0xCBCBCB, 0xC8C8C8, 0xC5C5C5,
       0xC2C2C2, 0xBFBFBF, 0xBCBCBC, 0xB9B9B9, 0xB6B6B6, 0xB3B3B3, 0x9B9B9B},
      4));
  EXPECT_TRUE(column_is(
      title(ControlState::hover), 30,
      {0xFFFFFF, 0xEEEEEE, 0xF7F7F7, 0xF4F4F4, 0xF1F1F1, 0xEEEEEE, 0xEBEBEB,
       0xE8E8E8, 0xE5E5E5, 0xE2E2E2, 0xDFDFDF, 0xDCDCDC, 0xD9D9D9, 0xD6D6D6,
       0xD3D3D3, 0xD0D0D0, 0xCDCDCD, 0xCACACA, 0xC7C7C7, 0xC4C4C4, 0xA7A7A7},
      4));
  EXPECT_TRUE(column_is(title(ControlState::clicked), 30,
                        {0x838383, 0xBBBBBB, 0xC3C3C3}, 5));
  for (const bool open : {false, true}) {
    const test::Image latch =
        drawn(21, 21,
              [open](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                given.draw_list_latch(context, rect, {}, open, {},
                                      look::ListKind::outline);
              });
    const std::string outline = pattern(latch, {0, 0, 21, 21}, ink);
    EXPECT_GT(count(outline), 6) << outline;
    EXPECT_TRUE(is_near(latch.at(open ? 10 : 9, open ? 9 : 10), white));
  }
}

TEST(CruxLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons and
  //   drop-downs and at least 10 for text fields, as measured; the marks and
  //   the switch are 16 and 40 x 19 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = cruxlook::create_crux_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 8);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 10);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(19 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(CruxLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = cruxlook::create_crux_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = cruxlook::crux_palette(false);
  for (const test::LookCall& call : every_call(*look)) {
    for (const ControlState state :
         {ControlState::focused, ControlState::clicked, ControlState::activated,
          ControlState::hover, ControlState::disabled,
          ControlState::default_button}) {
      for (const gfx::Rect& given : rects) {
        SCOPED_TRACE(std::string(call.name) + " state " +
                     std::to_string(static_cast<unsigned>(state)) + " x0 " +
                     std::to_string(given.x0) + " x1 " +
                     std::to_string(given.x1));
        gfx::Canvas canvas({0, 0, 100, 40});
        look::DrawContext context{.canvas = canvas,
                                  .caps = caps,
                                  .palette = palette,
                                  .text = text::TextSystem::get_default(),
                                  .scale = 1};
        gfx::Rect rect = given;
        call.draw(context, rect, state);
        EXPECT_EQ(canvas.discarded_operations(), 0U);
      }
    }
  }
}

}  // namespace
