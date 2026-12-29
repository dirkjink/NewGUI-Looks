// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libhumanlook/human_look.hpp>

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
  const look::Palette palette = humanlook::human_palette(dark);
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
  draw(*humanlook::create_human_look(), context, rect);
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

// The colors measured with GTK 2.12 in Ubuntu 8.04 (docs/human-look.md,
// "Colors" and "Tones").
constexpr Rgba8 paper = rgb(0xEFEBE7);
constexpr Rgba8 ink = rgb(0x101010);
constexpr Rgba8 gray = rgb(0xB1A598);
constexpr Rgba8 button_line = rgb(0x736A60);
constexpr Rgba8 line = rgb(0x81756A);
constexpr Rgba8 off_line = rgb(0xB1A598);
constexpr Rgba8 list_line = rgb(0xAA9C8F);
constexpr Rgba8 accent_line = rgb(0x8F4B1E);
constexpr Rgba8 glow = rgb(0xFFB17C);
constexpr Rgba8 lane = rgb(0xCBC1B7);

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

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 27,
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

TEST(HumanLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_human_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "human", the name
  //   "Human" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(humanlook::register_human_look(registry).has_value());
  const auto again = humanlook::register_human_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(humanlook::human_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "human");
  EXPECT_EQ(info.display_name, "Human");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(HumanLookTest, HasTheColorsOfUbuntu) {
  // What is tested: human_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = humanlook::human_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = rgb(0xF7F5F3)},
        Role{.role = panel_text, .expected = ink},
        Role{.role = document_background, .expected = white},
        Role{.role = list_background, .expected = rgb(0xFAF9F7)},
        Role{.role = list_selected_background, .expected = rgb(0xFFD799)},
        Role{.role = list_selected_item_text, .expected = black},
        Role{.role = menu_selected_background, .expected = rgb(0xFFD799)},
        Role{.role = window_tab, .expected = rgb(0xCC863E)},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_tab, .expected = paper},
        Role{.role = window_inactive_text, .expected = rgb(0x3C3B3A)},
        Role{.role = window_border, .expected = rgb(0x3D3A38)},
        Role{.role = status_bar, .expected = rgb(0xFF6D0C)},
        Role{.role = tool_tip_background, .expected = rgb(0xF5F5B5)},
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
    const look::Palette palette = humanlook::human_palette(dark);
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
        humanlook::create_human_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(HumanLookTest, FollowsTheAccent) {
  // What is tested: human_palette() with a green, a yellow and an invalid
  //   accent, in both variants.
  // Success criteria: title bars and marks are the accent; what is chosen has a
  //   tone of it that the text can be read on; windows keep their color; the
  //   title on yellow is black; the invalid color (a NaN) gives the look's own.
  // Why it matters: the theme has a color of its own for each of the three, but
  //   a system has one accent; a NaN would draw nothing.
  for (const bool dark : {false, true}) {
    for (const std::uint32_t given : {0x4E9A06U, 0xFFE000U, 0x202080U}) {
      SCOPED_TRACE(testing::Message() << dark << ' ' << given);
      const gfx::Color accent = color(given);
      const look::Palette palette = humanlook::human_palette(dark, accent);
      for (const ColorRole role : {ColorRole::status_bar, ColorRole::window_tab,
                                   ColorRole::keyboard_navigation}) {
        EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
      }
      EXPECT_NE(palette.get(ColorRole::list_selected_background), accent);
      EXPECT_EQ(
          palette.get(ColorRole::panel_background),
          humanlook::human_palette(dark).get(ColorRole::panel_background));
      EXPECT_GT(
          std::fabs(seen(palette.get(ColorRole::list_selected_background)) -
                    seen(palette.get(ColorRole::list_selected_item_text))),
          0.4F);
    }
  }
  EXPECT_EQ(humanlook::human_palette(false, color(0xFFE000))
                .get(ColorRole::window_text),
            color(0x000000));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(humanlook::human_palette(false, broken).get(ColorRole::window_tab),
            color(0xCC863E));
}

TEST(HumanLookTest, DrawsButtonsAsMeasured) {
  // What is tested: every pixel from above to below in the middle of a button
  //   of 80 x 27, in every state, and the corner of one at rest.
  // Success criteria: the measured colors within 3 of 255: a surface that
  //   breaks in the middle like glass; a shadow below it; the accent around it
  //   under the mouse; pressed or on, darker, with a shade above and light
  //   below; two lines in the accent inside a default button.
  // Why it matters: neighboring pixels differ by one or two steps; only numbers
  //   show whether they are the original's.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::vector<std::uint32_t> measured;
  };
  const std::vector<std::uint32_t> held{
      0xE6E2DE, 0x736A60, 0xD2CCC6, 0xD9D3CD, 0xDFD9D3, 0xE3DCD5, 0xE2DBD5,
      0xE2DBD4, 0xE1DAD4, 0xE1DAD3, 0xE0D9D2, 0xE0D9D2, 0xDFD8D1, 0xDFD8D1,
      0xD8D0C7, 0xD9D1C8, 0xDAD2C9, 0xDAD2CA, 0xDBD3CB, 0xDCD4CC, 0xDDD6CE,
      0xDED7D0, 0xDED6CF, 0xDDD5CE, 0xDCD4CC, 0x736A60, 0xF7F5F3};
  for (const Case& check :
       {Case{.name = "rest",
             .flags = {},
             .measured = {0xEFEBE7, 0x736A60, 0xF8F6F4, 0xF8F6F3, 0xF7F5F3,
                          0xF7F4F2, 0xF6F4F1, 0xF6F3F1, 0xF5F3F0, 0xF5F2EF,
                          0xF4F1EF, 0xF4F1EE, 0xF3F0ED, 0xF3F0ED, 0xECE7E2,
                          0xEDE8E3, 0xEDE9E4, 0xEEE9E5, 0xEEEAE6, 0xEFEBE7,
                          0xF1EDEA, 0xF2EFEC, 0xF1EEEB, 0xF0EDE9, 0xEFEBE7,
                          0x736A60, 0xD8D4D0}},
        Case{.name = "hover",
             .flags = ControlState::hover,
             .measured = {0xFFB17C, 0x8F4B1E, 0xFCFBFA, 0xFCFBF9, 0xFBFAF9,
                          0xFBF9F8, 0xFAF9F7, 0xFAF8F7, 0xF9F8F6, 0xF9F7F5,
                          0xF8F6F5, 0xF8F6F4, 0xF7F5F3, 0xF7F5F3, 0xEFEBE8,
                          0xF0ECE9, 0xF1EDEA, 0xF1EEEB, 0xF2EFEC, 0xF3F0ED,
                          0xF5F2F0, 0xF6F4F2, 0xF5F3F1, 0xF4F2EF, 0xF3F0ED,
                          0x8F4B1E, 0xE6A070}},
        Case{.name = "pressed",
             .flags = ControlState::clicked,
             .measured = held},
        Case{.name = "on", .flags = ControlState::activated, .measured = held},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .measured = {0xEFEBE7, 0xB1A598, 0xF0EDE9, 0xF0EDE9, 0xF0ECE8,
                          0xEFECE8, 0xEFECE8, 0xEFEBE7, 0xEEEBE7, 0xEEEAE6,
                          0xEEEAE6, 0xEDE9E5, 0xEDE9E5, 0xEDE9E5, 0xEAE4DF,
                          0xEAE5E0, 0xEBE5E0, 0xEBE6E1, 0xEBE6E1, 0xECE7E2,
                          0xECE8E3, 0xECE8E4, 0xECE8E4, 0xECE7E3, 0xECE7E2,
                          0xB1A598, 0xD8D4D0}},
        Case{.name = "default",
             .flags = ControlState::default_button,
             .measured = {0xEFEBE7, 0x8F4B1E, 0xFFB17C, 0xFFB17C, 0xF7F5F3,
                          0xF7F4F2, 0xF6F4F1, 0xF6F3F1, 0xF5F3F0, 0xF5F2EF,
                          0xF4F1EF, 0xF4F1EE, 0xF3F0ED, 0xF3F0ED, 0xECE7E2,
                          0xEDE8E3, 0xEDE9E4, 0xEEE9E5, 0xEEEAE6, 0xEFEBE7,
                          0xF1EDEA, 0xF2EFEC, 0xF1EEEB, 0xFFB17C, 0xFF7519,
                          0x8F4B1E}}}) {
    SCOPED_TRACE(check.name);
    EXPECT_TRUE(column_is(button(check.flags), 40, check.measured));
  }
  const test::Image rest = button({});
  EXPECT_TRUE(row_is(rest, 9, {0xEFEBE7, 0x736A60, 0xF5F3F0, 0xF5F3F0}));
  EXPECT_TRUE(
      row_is(rest, 1,
             {0xEFEBE7, 0xEFEBE7, 0xC9C3BD, 0x8D847B, 0x766E63, 0x736A60}, 16));
}

TEST(HumanLookTest, DotsTheFocus) {
  // What is tested: the row and column 4 from the edges of a button with the
  //   focus, in both variants, and of a disabled one that has it.
  // Success criteria: every other pixel has the text's color, as measured, and
  //   can be told from the surface; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image = button(ControlState::focused, dark);
    const Rgba8 dot = dark ? rgb(0xE6E6E6) : ink;
    const Rgba8 face = image.at(40, 13);
    EXPECT_GT(std::abs(dot.g - face.g), 30);
    EXPECT_EQ(pattern(image, {4, 4, 14, 5}, dot), "#.#.#.#.#.\n");
    EXPECT_EQ(pattern(image, {4, 4, 5, 10}, dot), "#\n.\n#\n.\n#\n.\n");
  }
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {4, 4, 76, 23}, ink)), 0);
}

TEST(HumanLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button's line, in
  //   the accent under the mouse.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 1), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 1), paper));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 1), accent_line));
  for (const ControlState state :
       {ControlState::clicked, ControlState::activated}) {
    EXPECT_TRUE(is_near(button(flat | state).at(40, 1), button_line));
  }
}

TEST(HumanLookTest, EtchesDisabledLabels) {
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
    const look::Palette palette = humanlook::human_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    humanlook::create_human_look()->draw_label(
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
      14, 14,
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

TEST(HumanLookTest, ChecksInOrange) {
  // What is tested: check boxes and radio buttons of 14 x 14 off, on, under the
  //   mouse, pressed and disabled, a check box between on and off, and both
  //   variants.
  // Success criteria: the measured line, light rim, slanting gradient and
  //   shadow; on, the accent with a black mark that reaches over the line;
  //   between on and off a black bar; pressed, the accent without a mark; the
  //   radio button's ball is lighter at its upper left.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  const ControlStateFlags on = ControlState::activated;
  const test::Image off = mark(false, {});
  EXPECT_TRUE(row_is(
      off, 6,
      {0xEFEBE7, 0x666666, 0xFCFCFC, 0xF8F8F8, 0xF6F6F6, 0xF4F4F4, 0xF2F2F2,
       0xF0F0F0, 0xEEEEEE, 0xECECEC, 0xEAEAEA, 0xF1F1F1, 0x666666, 0xBFBCB9},
      4));
  EXPECT_TRUE(is_near(off.at(6, 13), rgb(0xBFBCB9)));
  EXPECT_TRUE(is_near(off.at(6, 0), paper));
  const test::Image checked = mark(false, on);
  EXPECT_TRUE(is_near(checked.at(1, 6), rgb(0x874A21), 4));
  EXPECT_TRUE(is_near(checked.at(3, 3), rgb(0xFFAD76), 10));
  EXPECT_TRUE(is_near(checked.at(10, 10), rgb(0xF57824), 10));
  // the tick, from the measured pixels that are all black or not at all
  for (const auto& [x, y] : std::vector<std::pair<std::int32_t, std::int32_t>>{
           {9, 4}, {4, 6}, {8, 6}, {5, 7}, {6, 8}, {7, 8}, {7, 9}}) {
    EXPECT_LT(checked.at(x, y).r, 0x40) << x << ' ' << y;
  }
  for (const auto& [x, y] : std::vector<std::pair<std::int32_t, std::int32_t>>{
           {5, 4}, {6, 5}, {3, 9}, {10, 7}, {10, 10}}) {
    EXPECT_GT(checked.at(x, y).r, 0xD0) << x << ' ' << y;
  }
  EXPECT_LT(checked.at(11, 1).r, 0x50);
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_EQ(pattern(mixed, {2, 5, 12, 9}, black),
            "..........\n"
            "..######..\n"
            "..######..\n"
            "..........\n");
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    const test::Image hot = mark(radio, ControlState::hover);
    EXPECT_GT(hot.at(6, 1).r, hot.at(6, 1).b + 60);
    const test::Image held = mark(radio, ControlState::clicked);
    EXPECT_GT(held.at(6, 6).r, held.at(6, 6).b + 150);
    const test::Image disabled = mark(radio, ControlState::disabled);
    EXPECT_TRUE(is_near(disabled.at(6, 6), paper, 3));
    // in the dark the marks can be told apart too
    const Rgba8 empty = mark(radio, {}, true).at(6, 3);
    EXPECT_GT(mark(radio, on, true).at(6, 3).r, empty.r + 80);
  }
  EXPECT_TRUE(is_near(mark(false, ControlState::disabled).at(1, 6), lane));
  const test::Image dot = mark(true, on);
  EXPECT_LT(dot.at(6, 6).r, 0x60);
  EXPECT_GT(dot.at(5, 5).r, dot.at(8, 8).r + 10);
  EXPECT_GT(dot.at(6, 3).r, 0xD0);
}

TEST(HumanLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than eight pixels inside the line differ clearly.
  // Why it matters: in the theme the dots are around the label, which NewGUI
  // draws
  //   without the look; without a sign in the box one would not find the focus.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < 14 * 14; i++) {
          const int step = std::abs(with.at(i % 14, i / 14).g -
                                    without.at(i % 14, i / 14).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 8) << dark << radio;
      }
    }
  }
}

TEST(HumanLookTest, DrawsTheIconOfAToolButton) {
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

TEST(HumanLookTest, SwitchesMoveTheirButton) {
  // What is tested: a switch of 40 x 19, off, on, and on but disabled.
  // Success criteria: off, the button is in the left half and the groove gray;
  //   on, it is in the right one and the rest has the accent; no accent when
  //   disabled.
  // Why it matters: NewGUI has this control and GTK 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 19,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const auto is_orange = [](const Rgba8& pixel) {
    return pixel.r > pixel.b + 80;
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_GT(toggle({}).at(10, 5).g, 0xE8);
  EXPECT_TRUE(is_near(toggle({}).at(30, 9), lane, 4));
  EXPECT_GT(toggle(on).at(30, 5).g, 0xE8);
  EXPECT_TRUE(is_orange(toggle(on).at(10, 5)));
  EXPECT_TRUE(is_orange(toggle(on).at(10, 13)));
  EXPECT_FALSE(is_orange(toggle(on | ControlState::disabled).at(10, 9)));
}

TEST(HumanLookTest, FillsProgressBarsInBlocks) {
  // What is tested: every pixel from above to below of a progress bar of
  //   90 x 20 at 40 percent, in the filled part and in the empty one, a row of
  //   it, and one in a color of the application.
  // Success criteria: the measured colors within 9 of 255: a surface like
  //   glass with a reflection near the bottom, and every 16 pixels a dark and a
  //   light line; the application's color takes the place of the accent.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](std::uint32_t bar) {
    return drawn(90, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar), 39);
                 });
  };
  const test::Image image = progress(0xFF6D0C);
  constexpr int tolerance = 9;
  EXPECT_TRUE(column_is(
      image, 10,
      {0xEFEBE7, 0x736A60, 0xFFC39B, 0xFFBE93, 0xFFB98A, 0xFFB482, 0xFFAF79,
       0xFFAA71, 0xFFA568, 0xFFA060, 0xFD7216, 0xFD7317, 0xFE7317, 0xFE7418,
       0xFF8B3D, 0xFFB787, 0xFFA162, 0xFF8331, 0x736A60, 0xD8D4D0},
      tolerance));
  EXPECT_TRUE(column_is(
      image, 60,
      {0xEFEBE7, 0x736A60, 0xF7F5F3, 0xF7F4F2, 0xF6F3F1, 0xF5F3F0, 0xF4F2EF,
       0xF4F1EE, 0xF3F0ED, 0xF2EFEC, 0xECE7E2, 0xEDE8E3, 0xEDE9E5, 0xEEEAE6},
      4));
  EXPECT_TRUE(row_is(
      image, 7, {0xEFEBE7, 0x736A60, 0xFFAA71, 0xFFAA71, 0xFFAA71}, tolerance));
  EXPECT_TRUE(are_near(image, 15, 7, false,
                       {0xFFAA71, 0xE69966, 0xFFBC8F, 0xFFAA71}, tolerance));
  EXPECT_TRUE(are_near(image, 38, 7, false, {0xFFAA71, 0xF4F1EE}, tolerance));
  const Rgba8 green = progress(0x00C000).at(10, 11);
  EXPECT_GT(green.g, green.r + 80);
}

TEST(HumanLookTest, DrawsSliders) {
  // What is tested: a slider's bar in a view of 100 x 30, in both directions,
  //   with the look's colors and with the application's; the size of the thumb,
  //   and every pixel from above to below of the thumb at rest, under the
  //   mouse and disabled.
  // Success criteria: the measured groove of 5, filled with the accent up to
  //   the thumb, from below when upright; a thumb of 31 x 15 at a font of 12
  //   with the measured pixels within 5 of 255, whose ends get the accent under
  //   the mouse; no accent when disabled.
  // Why it matters: the thumb is what one takes, the color shows the value.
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
  const test::Image own = slider(across, false);
  EXPECT_TRUE(are_near(own, 20, 11, true,
                       {0xEFEBE7, 0xE6E2DE, 0x8F4B1E, 0xFF8431, 0xFF934A,
                        0xFFA263, 0x8F4B1E, 0xF7F5F3, 0xEFEBE7},
                       6));
  EXPECT_TRUE(are_near(own, 60, 11, true,
                       {0xEFEBE7, 0xE6E2DE, 0x81756A, 0xCFC5BC, 0xD3CAC1,
                        0xD7CEC6, 0x81756A, 0xF7F5F3, 0xEFEBE7}));
  EXPECT_GT(slider(across, true).at(20, 15).g, 0xB0);
  EXPECT_LT(slider(across, true).at(20, 15).r, 0x60);
  const test::Image tall = slider(upright, false);
  EXPECT_GT(tall.at(15, 80).r, tall.at(15, 80).b + 80);
  EXPECT_LT(tall.at(15, 40).r, tall.at(15, 40).b + 40);
  const test::Image disabled = slider(across, false, ControlState::disabled);
  EXPECT_LT(disabled.at(20, 15).r, disabled.at(20, 15).b + 40);

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = humanlook::create_human_look();
  const gfx::Size size{std::round(31 * factor), std::round(15 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags) {
    return drawn(31, 15,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags, across);
                 });
  };
  constexpr int tolerance = 5;
  const test::Image rest = thumb({});
  EXPECT_TRUE(are_near(rest, 4, 0, true,
                       {0xEFEBE7, 0x81756A, 0xFBFAF9, 0xFAF8F7, 0xF8F7F5,
                        0xF7F6F4, 0xF6F4F2, 0xF5F2F0, 0xF4F1EE, 0xF2F0ED,
                        0xF1EEEB, 0xF0EDE9, 0xEFEBE8, 0x81756A, 0xD8D4D0},
                       tolerance));
  EXPECT_TRUE(are_near(rest, 7, 0, true,
                       {0xEFEBE7, 0x81756A, 0xF7F5F3, 0xF4F2F0, 0xF2EFEC,
                        0xF0ECE9, 0xEDE9E5, 0xEBE6E2, 0xE9E4DF, 0xE6E0DB,
                        0xE4DED8, 0xE1DBD4, 0xDFD8D1, 0x81756A, 0xD8D4D0},
                       tolerance));
  EXPECT_TRUE(is_near(rest.at(6, 4), rgb(0xD5D0CC), tolerance));
  // the dots: three by three, a dark pixel with light around it
  EXPECT_EQ(pattern(rest, {10, 4, 21, 12}, rgb(0xCACACA)).substr(0, 11),
            pattern(rest, {10, 4, 21, 12}, rgb(0xCACACA)).substr(36, 11));
  EXPECT_LT(rest.at(11, 4).g, rest.at(12, 4).g - 30);
  EXPECT_LT(rest.at(14, 7).g, rest.at(15, 7).g - 30);
  EXPECT_LT(rest.at(17, 10).g, rest.at(17, 11).g - 30);
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    EXPECT_TRUE(are_near(thumb(state), 4, 3, true,
                         {0xFFC59E, 0xFFBE91, 0xFFB584, 0xFFAD76, 0xFFA569,
                          0xFF9D5C, 0xFF954E, 0xFF8D41, 0xFF8534},
                         16));
    EXPECT_TRUE(is_near(thumb(state).at(7, 7), rgb(0xEEEAE6), 6));
  }
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(4, 1), off_line));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(4, 7), paper));
}

TEST(HumanLookTest, TabsOpenToTheirPage) {
  // What is tested: every pixel across the selected and another tab, 21 deep
  //   with the page's line, at each side of a tab view.
  // Success criteria: the measured colors within 7 of 255: the selected one is
  //   two pixels higher, has the accent at its outer side and no line towards
  //   the page; the other is darker and stands on the page's line.
  // Why it matters: tabs can be at any side of their page; a line in between
  //   would cut the selected tab from what it belongs to.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(22, 22,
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
    // the pixels from the bar's outer edge on, in the middle of the tab
    const auto expect = [side](const test::Image& image,
                               const std::vector<std::uint32_t>& measured) {
      for (std::size_t i = 0; i < measured.size(); i++) {
        const auto depth = static_cast<std::int32_t>(i);
        const bool far =
            side == look::Border::bottom || side == look::Border::right;
        const std::int32_t at = far ? 21 - depth : depth;
        const bool level =
            side == look::Border::top || side == look::Border::bottom;
        EXPECT_TRUE(is_near(level ? image.at(11, at) : image.at(at, 11),
                            rgb(measured[i]), 7))
            << depth;
      }
    };
    expect(tab(true),
           {0x8F4B1E, 0xFF7519, 0xF7F5F2, 0xF6F4F2, 0xF6F4F1, 0xF6F3F1,
            0xF5F3F0, 0xF5F2F0, 0xF4F2EF, 0xF4F1EF, 0xF4F1EE, 0xF3F0ED,
            0xF3F0ED, 0xF3EFEC, 0xF2EFEC, 0xF2EEEB, 0xF1EEEB, 0xF1EEEA,
            0xF1EDE9, 0xF0EDE9, 0xF0ECE8, 0xF0ECE8});
    expect(tab(false),
           {0xEFEBE7, 0xEFEBE7, 0x807469, 0xEAE7E3, 0xEAE6E2, 0xE9E4E0,
            0xE7E3DE, 0xE6E1DC, 0xE4DFDA, 0xE3DED8, 0xE2DCD7, 0xE1DBD5,
            0xDFD9D3, 0xDDD6D0, 0xDAD3CC, 0xD8D0C9, 0xD9D1CA, 0xDBD4CD,
            0xDED8D2, 0xE0DAD4, 0xE4DED9, 0x807469});
  }
}

TEST(HumanLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 15 x 100 and one of 100 x 15 with a thumb
  //   from 20 to 60, at rest, under the mouse and with nothing to scroll; a
  //   button at rest, pressed and disabled.
  // Success criteria: the measured groove, thumb and button within 4 of 255,
  //   across the bar; the thumb's ends get the accent under the mouse; with
  //   nothing to scroll the thumb takes all between the buttons.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 100, upright ? 100 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 20, 14, 60} : gfx::Rect{20, 1, 60, 14};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  constexpr int tolerance = 4;
  const auto expect_across = [&](ControlStateFlags flags, std::int32_t along,
                                 const std::vector<std::uint32_t>& measured) {
    SCOPED_TRACE(along);
    EXPECT_TRUE(row_is(bar(layout::Orientation::vertical, flags), along,
                       measured, tolerance));
    EXPECT_TRUE(column_is(bar(layout::Orientation::horizontal, flags), along,
                          measured, tolerance));
  };
  expect_across({}, 15,
                {0x81756A, 0xC5B9AE, 0xC9BEB4, 0xCBC1B7, 0xCBC1B7, 0xCBC1B7,
                 0xCBC1B7, 0xCBC1B7, 0xCBC1B7, 0xCBC1B7, 0xCBC1B7, 0xCBC1B7,
                 0xCBC1B7, 0xCBC1B7, 0x81756A});
  expect_across({}, 22,
                {0x81756A, 0xFBFAF9, 0xFAF8F7, 0xF9F7F6, 0xF8F6F4, 0xF7F5F3,
                 0xF6F4F2, 0xF5F3F0, 0xF4F1EF, 0xF3F0EE, 0xF2EFEC, 0xF1EEEB,
                 0xF0EDE9, 0xEFECE8, 0x81756A});
  expect_across({}, 27,
                {0x81756A, 0xF8F6F4, 0xF6F4F2, 0xF4F1EF, 0xF2EFEC, 0xF0EDE9,
                 0xEEEAE7, 0xECE8E4, 0xEAE6E1, 0xE8E3DE, 0xE7E1DC, 0xE5DFD9,
                 0xE3DCD6, 0xE1DAD3, 0x81756A});
  const test::Image hot =
      bar(layout::Orientation::vertical, ControlState::hover);
  EXPECT_GT(hot.at(7, 22).r, hot.at(7, 22).b + 80);
  EXPECT_LT(hot.at(4, 35).r, hot.at(4, 35).b + 20);
  const test::Image idle =
      bar(layout::Orientation::vertical, ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(7, 14), line));
  EXPECT_GT(idle.at(2, 30).g, 0xE8);
  EXPECT_TRUE(is_near(idle.at(7, 85), line));
  EXPECT_TRUE(humanlook::create_human_look()->has_scroll_bar_arrows());

  const auto end = [](ControlStateFlags flags, bool down) {
    return drawn(15, 15,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& /*rect*/) {
                   look.draw_scroll_bar_button(context, {1, 1, 14, 14}, {}, {},
                                               flags, look::ArrowDirection::up,
                                               layout::Orientation::vertical,
                                               down);
                 });
  };
  const test::Image rest = end({}, false);
  EXPECT_TRUE(row_is(rest, 11,
                     {0x81756A, 0xF7F4F2, 0xF5F3F0, 0xF4F1EE, 0xF3F0EC,
                      0xF2EEEB, 0xF0EDE9, 0xEFEBE7, 0xEEE9E5, 0xECE8E3,
                      0xEBE6E2, 0xEAE5E0, 0xE9E3DE, 0xE7E2DC, 0x81756A},
                     tolerance));
  // only the outer end is round
  EXPECT_TRUE(is_near(rest.at(0, 0), paper));
  EXPECT_TRUE(is_near(rest.at(0, 14), line));
  // the arrow: a row wider with each step
  int before = 0;
  for (std::int32_t y = 5; y < 9; y++) {
    int dark_pixels = 0;
    for (std::int32_t x = 1; x < 14; x++) {
      dark_pixels += rest.at(x, y).g < 0x90 ? 1 : 0;
    }
    EXPECT_GT(dark_pixels, before) << y;
    before = dark_pixels;
  }
  EXPECT_EQ(before, 7);
  EXPECT_LT(end({}, true).at(3, 3).g, rest.at(3, 3).g - 15);
  EXPECT_EQ(
      count(pattern(end(ControlState::disabled, false), {1, 1, 14, 14}, ink)),
      0);
}

TEST(HumanLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 23 with an open title; a menu of 66 x 70
  //   with a selected item of 22, the marks of items and the arrow of one with
  //   a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the measured colors within 5 of 255: the bar's gradient
  //   and its line below; the item is a box with a gradient of the color of
  //   what is chosen; mark and arrow have the color of the text beside them; no
  //   shadow.
  // Why it matters: the selected item is what a click chooses; an arrow in the
  //   color of the item would vanish.
  constexpr int tolerance = 5;
  const test::Image bar =
      drawn(60, 23,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{4, 0, 40, 22};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_TRUE(column_is(
      bar, 50, {0xEEEAE6, 0xEEEAE6, 0xEEE9E5, 0xEDE9E5, 0xEDE8E4, 0xECE8E3,
                0xECE7E3, 0xECE7E2, 0xEBE6E2, 0xEBE6E1, 0xEAE6E1, 0xEAE5E0,
                0xEAE5DF, 0xE9E4DF, 0xE9E4DE, 0xE8E3DE, 0xE8E3DD, 0xE8E2DD,
                0xE7E2DC, 0xE7E1DB, 0xE6E1DB, 0xE6E0DA, 0xCBC1B7}));
  EXPECT_TRUE(is_near(bar.at(20, 11), rgb(0xFACE8C), 8));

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
        gfx::Rect item{1, 2, 65, 24};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        gfx::Rect arrow{44, 2, 60, 24};
        look.draw_arrow_shape(context, arrow, selected,
                              look::ArrowDirection::right, {}, menu_tint);
        look.draw_menu_item_mark(context, {1, 40, 30, 62}, text, {});
      });
  EXPECT_TRUE(row_is(menu, 35, {0xAFA396, 0xF7F5F3, 0xF7F5F3}));
  EXPECT_TRUE(
      are_near(menu, 35, 2, true,
               {0xF9CD89, 0xFEDDAB, 0xFEDCA8, 0xFDDBA6, 0xFDD9A3, 0xFCD8A1,
                0xFCD79E, 0xFBD69C, 0xFBD499, 0xFAD397, 0xFAD294, 0xF9D091,
                0xF9CF8F, 0xF8CE8C, 0xF8CD8A, 0xF7CB87, 0xF7CA84, 0xF6C982,
                0xF6C77F, 0xF6C77F, 0xF5C67D, 0xEFBA69},
               tolerance));
  EXPECT_TRUE(is_near(menu.at(1, 12), rgb(0xF7F5F3)));
  int arrow_pixels = 0;
  for (std::int32_t i = 0; i < 16 * 20; i++) {
    arrow_pixels += menu.at(44 + (i % 16), 3 + (i / 16)).r < 0x60 ? 1 : 0;
  }
  EXPECT_GE(arrow_pixels, 8);
  int mark_pixels = 0;
  for (std::int32_t i = 0; i < 14 * 14; i++) {
    mark_pixels += menu.at(8 + (i % 14), 44 + (i / 14)).g < 0x60 ? 1 : 0;
  }
  EXPECT_GE(mark_pixels, 15);
  EXPECT_EQ(humanlook::create_human_look()->menu_bar_item_text_color(
                humanlook::human_palette(false)),
            color(0x000000));
  EXPECT_EQ(humanlook::create_human_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(HumanLookTest, DropDownsHaveTwoArrows) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 29 at rest, with
  //   the focus, under the mouse and disabled: every pixel from above to below,
  //   and what is at its right.
  // Success criteria: a button's surface; 22 from its end a line cut into it,
  //   and behind that an arrow up above one down; the focus gives it the
  //   accent; gray arrows when disabled.
  // Why it matters: NewGUI draws it in two parts, and the gradient must not
  //   break between them; the sign tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 29,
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
      rest, 20, {0xEFEBE7, 0x736A60, 0xF8F6F4, 0xF8F6F4, 0xF7F5F3, 0xF7F5F2,
                 0xF6F4F2, 0xF6F3F1, 0xF5F3F0, 0xF5F2F0, 0xF4F2EF, 0xF4F1EE,
                 0xF3F1EE, 0xF3F0ED, 0xF3F0ED, 0xECE7E2, 0xECE8E3, 0xEDE8E4,
                 0xEDE9E5, 0xEEEAE5, 0xEEEAE6, 0xF0ECE8, 0xF1EEEB, 0xF2EFEC,
                 0xF1EEEB, 0xF0EDE9, 0xEFEBE7, 0x736A60, 0xD8D4D0},
      5));
  EXPECT_TRUE(are_near(rest, 57, 9, false,
                       {0xF5F2F0, 0xC4C2C0, 0xFDFCFC, 0xF5F2F0}, 4));
  const auto is_dark = [&rest](std::int32_t x, std::int32_t y) {
    return rest.at(x, y).g < 0x60;
  };
  EXPECT_TRUE(is_dark(68, 9));
  EXPECT_TRUE(is_dark(68, 11));
  EXPECT_FALSE(is_dark(68, 14));
  EXPECT_TRUE(is_dark(68, 16));
  EXPECT_TRUE(is_dark(70, 11));
  EXPECT_FALSE(is_dark(70, 8));
  const test::Image focused = field(ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(20, 0), glow));
  EXPECT_TRUE(is_near(focused.at(20, 1), accent_line));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(20, 1), off_line));
  EXPECT_EQ(count(pattern(disabled, {60, 3, 77, 26}, ink)), 0);
  EXPECT_GT(count(pattern(disabled, {60, 3, 77, 26}, gray)), 12);
}

TEST(HumanLookTest, SpinnerButtonsLieInTheField) {
  // What is tested: a spinner's button of 20 x 21 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled.
  // Success criteria: a button's surface behind the field's line; both ways of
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
  EXPECT_TRUE(is_near(rest.at(0, 10), line));
  EXPECT_TRUE(is_near(rest.at(10, 0), rgb(0xF8F6F4)));
  EXPECT_TRUE(is_near(rest.at(10, 20), rgb(0xF3F0ED), 4));
  EXPECT_EQ(area, (gfx::Rect{1, 0, 20, 21}));
  EXPECT_GT(spinner(ControlState::hover).at(10, 0).g, rest.at(10, 0).g);
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    EXPECT_LT(spinner(held).at(10, 10).g, rest.at(10, 10).g - 15);
  }
  EXPECT_TRUE(is_near(spinner(ControlState::disabled).at(0, 10), off_line));
}

TEST(HumanLookTest, FramesTextFields) {
  // What is tested: the pixels at the edges of a text field of 80 x 25 in its
  //   states and both variants, and the backgrounds the look names for its text
  //   and for selected text.
  // Success criteria: the measured ones: a dark line with a shade inside above
  //   and at the left; with the focus the accent, and a lighter line of it
  //   inside; red when invalid; the background named is the one drawn; text can
  //   be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = humanlook::create_human_look();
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
    EXPECT_TRUE(column_is(rest, 40, {0xE6E2DE, 0x81756A, 0xE6E6E6, 0xFFFFFF}));
    EXPECT_TRUE(
        are_near(rest, 40, 21, true, {0xFFFFFF, 0xFFFFFF, 0x81756A, 0xF7F5F3}));
    EXPECT_TRUE(row_is(rest, 12, {0xEFEBE7, 0x81756A, 0xE6E6E6, 0xFFFFFF}));
  }
  const test::Image focused = field(ControlState::focused);
  EXPECT_TRUE(column_is(focused, 40, {0xE6E2DE, 0x8F4B1E, 0xFFB17C, 0xFFFFFF}));
  EXPECT_TRUE(are_near(focused, 40, 21, true,
                       {0xFFFFFF, 0xFFB17C, 0x8F4B1E, 0xF7F5F3}));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(column_is(disabled, 40, {0xE6E2DE, 0xB1A598, 0xE1DCD7}, 5));
  const look::Palette light = humanlook::human_palette(false);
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
    EXPECT_GT(invalid.at(40, 1).r, invalid.at(40, 1).b + 80);
    const look::Palette palette = humanlook::human_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(HumanLookTest, FramesGroupsAndLists) {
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
  EXPECT_TRUE(row_is(group, 20, {0xBFBCB9, 0xFCFBFA, 0xEFEBE7}));
  EXPECT_TRUE(are_near(group, 57, 20, false, {0xEFEBE7, 0xBFBCB9, 0xFCFBFA}));
  EXPECT_TRUE(are_near(group, 30, 37, true, {0xEFEBE7, 0xBFBCB9, 0xFCFBFA}));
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
  EXPECT_TRUE(is_near(list({}).at(30, 0), list_line));
  EXPECT_TRUE(is_near(list(ControlState::focused).at(30, 0), accent_line));
}

TEST(HumanLookTest, SplittersHaveDots) {
  // What is tested: the splitter of a split view beside each other, 7 x 100,
  //   and of one above each other, 100 x 7; one of a single pixel.
  // Success criteria: two rows of 16 dots, as measured, in the middle, along
  // the splitter,
  //   and nothing else; nothing where there is no room.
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
  const Rgba8 dot = rgb(0xB2B2B2);
  EXPECT_EQ(count(pattern(splitter(7, 100), {0, 0, 7, 100}, dot, 6)), 32);
  EXPECT_EQ(count(pattern(splitter(100, 7), {0, 0, 100, 7}, dot, 6)), 32);
  EXPECT_EQ(count(pattern(splitter(7, 100), {0, 0, 7, 26}, paper)), 7 * 26);
  EXPECT_EQ(count(pattern(splitter(1, 100), {0, 0, 1, 100}, paper)), 100);
}

TEST(HumanLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  //   the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = humanlook::create_human_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(humanlook::human_palette(false)),
            color(0x101010));
  EXPECT_EQ(look->column_title_text_color(humanlook::human_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(HumanLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   triangle of a closed and an open row.
  // Success criteria: the measured gradient from edge to edge; the mouse marks
  //   nothing; the measured column title within 3 of 255; the triangles have a
  //   dark outline and are white inside.
  // Why it matters: the selection is what the next command acts on.
  const auto look = humanlook::create_human_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = humanlook::human_palette(dark);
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
        EXPECT_TRUE(is_near(row(selected).at(0, 0), rgb(0xFED698), 4));
        EXPECT_TRUE(is_near(row(selected).at(99, 10), rgb(0xFBCF89), 5));
        EXPECT_TRUE(is_near(row(selected).at(99, 20), rgb(0xF8C677), 5));
      }
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(dark ? 0xFFFFFF : 0x000000));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E6 : 0x101010));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x262422 : 0xFAF9F7));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(60, 24,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  EXPECT_TRUE(column_is(title({}), 30, {0xF7F5F3, 0xEFEBE7, 0xEFEBE7}));
  EXPECT_TRUE(
      are_near(title({}), 30, 18, true,
               {0xEFEBE7, 0xECE8E4, 0xE7E3DF, 0xE1DDD9, 0xDBD8D4, 0xAA9C8F}));
  EXPECT_TRUE(is_near(title(ControlState::hover).at(30, 12), rgb(0xF3F0ED)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(30, 12), rgb(0xDCD4CC)));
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

TEST(HumanLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 13 pixels for buttons, 15 for
  //   drop-downs and at least 11 for text fields, as measured; the marks and
  //   the switch are 14 and 40 x 19 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = humanlook::create_human_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 13);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 15);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 11);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(14 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(19 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(HumanLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = humanlook::create_human_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = humanlook::human_palette(false);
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
