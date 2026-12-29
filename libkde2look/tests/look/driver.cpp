// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde2look/kde2_look.hpp>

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
#include <array>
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
  const look::Palette palette = kde2look::kde2_palette(dark);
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
  draw(*kde2look::create_kde2_look(), context, rect);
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

// The colors measured in KDE 2.2 in Debian 3.0 (docs/kde2-look.md, "Shades").
constexpr Rgba8 paper = rgb(0xDCDCDC);
constexpr Rgba8 mid = rgb(0xB7B7B7);
constexpr Rgba8 edge = rgb(0x4E4E4E);
constexpr Rgba8 chosen = rgb(0x547098);

// The names of the measured colors in the patterns of picture().
constexpr std::array<std::pair<char, Rgba8>, 6> names{{{'#', black},
                                                       {'W', white},
                                                       {'m', mid},
                                                       {'d', edge},
                                                       {'v', rgb(0xF2F2F2)},
                                                       {'F', chosen}}};

// The pixels of \a area by the names of their colors, a row a line: '~' for the
// color of windows and all the shades of the gradient, '?' for any other color.
std::string picture(const test::Image& image, const gfx::Rect& area) {
  constexpr int darkest = 0xC6;
  constexpr int lightest = 0xF0;
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      const Rgba8 there = image.at(x, y);
      const auto* const name =
          std::ranges::find_if(names, [&there](const auto& each) {
            return static_cast<bool>(is_near(there, each.second, 1));
          });
      const bool shade = there.r == there.g && there.g == there.b &&
                         there.r >= darkest && there.r <= lightest;
      if (name != names.end()) {
        rows += name->first;
      } else {
        rows += shade ? '~' : '?';
      }
    }
    rows += '\n';
  }
  return rows;
}

// Whether the pixels from (x, y) on, downwards or to the right, have the
// measured shades of gray.
void expect_shades(const test::Image& image, std::int32_t x, std::int32_t y,
                   bool down, const std::vector<int>& expected) {
  for (std::size_t i = 0; i < expected.size(); i++) {
    const auto by = static_cast<std::int32_t>(i);
    const Rgba8 there = image.at(down ? x : x + by, down ? y + by : y);
    const auto gray = static_cast<std::uint32_t>(expected.at(i));
    EXPECT_TRUE(is_near(there, rgb(gray * 0x010101U), 1)) << "pixel " << i;
  }
}

float seen(const gfx::Color& given) {
  return (0.3F * given.r) + (0.59F * given.g) + (0.11F * given.b);
}

// The pixels of \a image from (x, y) on that are near \a wanted, a row a line.
std::string pattern(const test::Image& image, const gfx::Rect& area,
                    const Rgba8& wanted) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      rows += is_near(image.at(x, y), wanted) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

std::int64_t count(const std::string& rows) {
  return std::ranges::count(rows, '#');
}

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 26,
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

TEST(Kde2LookTest, RegistersOnceUnderItsId) {
  // What is tested: register_kde2_look() twice in one registry, and find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "kde2", the name
  //   "KDE 2" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(kde2look::register_kde2_look(registry).has_value());
  const auto again = kde2look::register_kde2_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(kde2look::kde2_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "kde2");
  EXPECT_EQ(info.display_name, "KDE 2");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(Kde2LookTest, HasItsMeasuredColors) {
  // What is tested: kde2_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const look::Palette light = kde2look::kde2_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = list_selected_background, .expected = chosen},
        Role{.role = list_selected_item_text, .expected = white},
        Role{.role = menu_selected_background, .expected = rgb(0xF2F2F2)},
        Role{.role = menu_selected_item_text, .expected = black},
        Role{.role = window_tab, .expected = chosen},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_tab, .expected = paper},
        Role{.role = window_inactive_text, .expected = rgb(0x808080)},
        Role{.role = window_border, .expected = black},
        Role{.role = status_bar, .expected = chosen},
        Role{.role = tool_tip_background, .expected = rgb(0xFFFFDC)}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = kde2look::kde2_palette(dark);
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
        kde2look::create_kde2_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(Kde2LookTest, FollowsTheAccent) {
  // What is tested: kde2_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen, the title bar and progress bars are the
  //   accent, windows keep their color; text on yellow is black; the invalid
  //   color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = kde2look::kde2_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background, ColorRole::window_tab,
        ColorRole::keyboard_navigation, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xDCDCDC));
  const look::Palette yellow = kde2look::kde2_palette(false, color(0xFFE000));
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::window_text}) {
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(kde2look::kde2_palette(false, broken).get(ColorRole::window_tab),
            color(0x547098));
}

TEST(Kde2LookTest, DrawsButtonsAsMeasured) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 26 in every state, and the shades of its face from top to bottom,
  //   also of higher ones and in dark colors.
  // Success criteria: the pixels of the original: a dark line without the
  //   corners, which is black for the default button; in it one a bit darker
  //   than windows, and two light ones above and at the left; the gradient,
  //   which ends after 64 pixels; no gradient under the mouse; pressed or on
  //   flat and darker, with a light line below and at the right; disabled as at
  //   rest.
  // Why it matters: the edges are all that tells a button from the window, and
  //   one that is on from one that is not.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string upper;
    std::string lower;
  };
  const std::string upper =
      "~ddddd\n"
      "dmmmmm\n"
      "dmWWWW\n"
      "dmWWWW\n"
      "dmWW~~\n"
      "dmWW~~\n";
  const std::string lower =
      "~~~~md\n"
      "~~~~md\n"
      "~~~~md\n"
      "~~~~md\n"
      "mmmmmd\n"
      "ddddd~\n";
  const std::string sunk_upper =
      "~ddddd\n"
      "dmmmmm\n"
      "dmmmmm\n"
      "dmmmmm\n"
      "dmmmmm\n"
      "dmmmmm\n";
  const std::string sunk_lower =
      "mmmmWd\n"
      "mmmmWd\n"
      "mmmmWd\n"
      "mmmmWd\n"
      "WWWWWd\n"
      "ddddd~\n";
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .upper = upper, .lower = lower},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .upper = upper,
       .lower = lower},
      {.name = "hover",
       .flags = ControlState::hover,
       .upper = "~ddddd\n"
                "dmmmmm\n"
                "dmWWWW\n"
                "dmWWWW\n"
                "dmWWvv\n"
                "dmWWvv\n",
       .lower = "vvvvmd\n"
                "vvvvmd\n"
                "vvvvmd\n"
                "vvvvmd\n"
                "mmmmmd\n"
                "ddddd~\n"},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .upper = sunk_upper,
       .lower = sunk_lower},
      {.name = "on",
       .flags = ControlState::activated,
       .upper = sunk_upper,
       .lower = sunk_lower},
      {.name = "default",
       .flags = ControlState::default_button,
       .upper = "~#####\n"
                "#mmmmm\n"
                "#mWWWW\n"
                "#mWWWW\n"
                "#mWW~~\n"
                "#mWW~~\n",
       .lower = "~~~~m#\n"
                "~~~~m#\n"
                "~~~~m#\n"
                "~~~~m#\n"
                "mmmmm#\n"
                "#####~\n"}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_EQ(picture(image, {0, 0, 6, 6}), check.upper);
    EXPECT_EQ(picture(image, {74, 20, 80, 26}), check.lower);
  }
  // the corners where the light and the dark lines meet
  const test::Image rest = button({});
  EXPECT_EQ(picture(rest, {74, 0, 80, 6}),
            "ddddd~\n"
            "mmmmmd\n"
            "WWWWmd\n"
            "WWWmmd\n"
            "~~~~md\n"
            "~~~~md\n");
  EXPECT_EQ(picture(rest, {0, 20, 6, 26}),
            "dmWW~~\n"
            "dmWW~~\n"
            "dmWW~~\n"
            "dmWW~~\n"
            "dmmmmm\n"
            "~ddddd\n");
  const test::Image held = button(ControlState::clicked);
  EXPECT_EQ(picture(held, {74, 0, 80, 6}),
            "ddddd~\n"
            "mmmmmd\n"
            "mmmmWd\n"
            "mmmmWd\n"
            "mmmmWd\n"
            "mmmmWd\n");
  EXPECT_EQ(picture(held, {0, 20, 6, 26}),
            "dmmmmm\n"
            "dmmmmm\n"
            "dmmmmm\n"
            "dmmmmm\n"
            "dmWWWW\n"
            "~ddddd\n");
  expect_shades(button({}), 10, 0, true,
                {0x4E, 0xB7, 0xFF, 0xFF, 0xF0, 0xEE, 0xEC, 0xEB, 0xE9,
                 0xE7, 0xE5, 0xE4, 0xE2, 0xE0, 0xDE, 0xDD, 0xDB, 0xD9,
                 0xD7, 0xD6, 0xD4, 0xD2, 0xD0, 0xCF, 0xB7, 0x4E});
  expect_shades(button({}, true), 10, 0, true,
                {0x15, 0x32, 0x4C, 0x4C, 0x41, 0x41, 0x40, 0x40, 0x3F,
                 0x3F, 0x3E, 0x3E, 0x3D, 0x3D, 0x3C, 0x3C, 0x3B, 0x3B,
                 0x3A, 0x3A, 0x39, 0x39, 0x38, 0x38, 0x32, 0x15});
  const auto high = [](float height) {
    return drawn(60, height,
                 [](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_button_frame(context, rect, base, base, {});
                   look.draw_button_background(context, rect, base, {});
                 });
  };
  expect_shades(high(40), 8, 0, true,
                {0x4E, 0xB7, 0xFF, 0xFF, 0xF0, 0xEF, 0xEE, 0xED, 0xEB, 0xEA,
                 0xE9, 0xE8, 0xE6, 0xE5, 0xE4, 0xE3, 0xE1, 0xE0, 0xDF, 0xDE,
                 0xDD, 0xDB, 0xDA, 0xD9, 0xD8, 0xD6, 0xD5, 0xD4, 0xD3, 0xD1,
                 0xD0, 0xCF, 0xCE, 0xCC, 0xCB, 0xCA, 0xC9, 0xC8, 0xB7, 0x4E});
  expect_shades(
      high(80), 8, 0, true,
      {0x4E, 0xB7, 0xFF, 0xFF, 0xF1, 0xF0, 0xF0, 0xEF, 0xEE, 0xEE, 0xED, 0xEC,
       0xEC, 0xEB, 0xEA, 0xEA, 0xE9, 0xE8, 0xE8, 0xE7, 0xE6, 0xE6, 0xE5, 0xE4,
       0xE4, 0xE3, 0xE2, 0xE2, 0xE1, 0xE0, 0xE0, 0xDF, 0xDE, 0xDE, 0xDD, 0xDD,
       0xDC, 0xDB, 0xDB, 0xDA, 0xD9, 0xD9, 0xD8, 0xD7, 0xD7, 0xD6, 0xD5, 0xD5,
       0xD4, 0xD3, 0xD3, 0xD2, 0xD1, 0xD1, 0xD0, 0xCF, 0xCF, 0xCE, 0xCD, 0xCD,
       0xCC, 0xCB, 0xCB, 0xCA, 0xC9, 0xC9, 0xC8, 0xC8, 0xC8, 0xC8, 0xC8, 0xC8,
       0xC8, 0xC8, 0xC8, 0xC8, 0xC8, 0xC8, 0xB7, 0x4E});
}

TEST(Kde2LookTest, DotsTheFocus) {
  // What is tested: the row and the column 4 from the edges of a button with
  //   the focus, in both variants, and of a disabled one that has it.
  // Success criteria: every other pixel has the text's color, as in the
  //   original, and can be told from the surface; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image = button(ControlState::focused, dark);
    const Rgba8 dot = dark ? rgb(0xE6E6E6) : black;
    const Rgba8 face = image.at(40, 14);
    EXPECT_GT(std::abs(dot.g - face.g), 80);
    EXPECT_EQ(pattern(image, {4, 4, 14, 5}, dot), "#.#.#.#.#.\n");
    EXPECT_EQ(pattern(image, {4, 4, 5, 10}, dot), "#\n.\n#\n.\n#\n.\n");
  }
  const test::Image disabled =
      button(ControlStateFlags(ControlState::focused) | ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {3, 3, 77, 23}, black)), 0);
}

TEST(Kde2LookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; under the mouse the
  //   pixels of a tool button of the original; pressed or on the same lines the
  //   other way round.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  const test::Image hot = button(flat | ControlState::hover);
  EXPECT_EQ(picture(hot, {0, 0, 4, 4}),
            "WWWW\n"
            "Wvvv\n"
            "Wv~~\n"
            "Wv~~\n");
  EXPECT_EQ(picture(hot, {76, 22, 80, 26}),
            "~~d#\n"
            "~~d#\n"
            "ddd#\n"
            "####\n");
  for (const ControlState state :
       {ControlState::clicked, ControlState::activated}) {
    const test::Image sunk = button(flat | state);
    EXPECT_EQ(picture(sunk, {0, 0, 4, 4}),
              "####\n"
              "#ddd\n"
              "#d~~\n"
              "#d~~\n");
    EXPECT_EQ(picture(sunk, {76, 22, 80, 26}),
              "~~vW\n"
              "~~vW\n"
              "vvvW\n"
              "WWWW\n");
  }
}

TEST(Kde2LookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the colors and places a label is written in, the
  //   application's color being the text's: at rest, on, under the mouse and
  //   disabled; and one without a color of the application, as that of a check
  //   box, under the mouse.
  // Success criteria: once in the text's color; disabled twice, first in white
  //   a pixel to the lower right and over it in gray, as KDE does.
  // Why it matters: drawn in the other order the gray would lie under the
  //   white and could not be read.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = kde2look::kde2_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    kde2look::create_kde2_look()->draw_label(
        context, "Look", area, {}, flags | ControlState::is_control,
        layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                          .vertical = layout::VerticalAlignment::middle},
        is_button ? &given : nullptr);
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
    EXPECT_TRUE(is_near(once.front().color, black));
  }
  for (const bool is_button : {false, true}) {
    const std::vector<Written> hot = label(ControlState::hover, is_button);
    ASSERT_EQ(hot.size(), 1U);
    EXPECT_TRUE(is_near(hot.front().color, black));
  }
  const std::vector<Written> twice = label(ControlState::disabled);
  ASSERT_EQ(twice.size(), 2U);
  EXPECT_TRUE(is_near(twice.front().color, white));
  EXPECT_TRUE(is_near(twice.back().color, mid));
  EXPECT_FLOAT_EQ(twice.front().origin.x, twice.back().origin.x + 1);
  EXPECT_FLOAT_EQ(twice.front().origin.y, twice.back().origin.y + 1);
}

test::Image mark(bool radio, ControlStateFlags flags, bool dark = false) {
  return drawn(
      13, 13,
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

TEST(Kde2LookTest, ChecksInBlack) {
  // What is tested: a check box and a radio button of 13 x 13 off, on, pressed,
  //   under the mouse and disabled, and a check box between on and off.
  // Success criteria: the pixels of the original: a dark line above and at the
  //   left inside a paler one, light lines on the other sides, a white face,
  //   which is gray while it is pressed; the cross, the three bars of one in
  //   between and the dot are black, also when disabled; the mouse changes
  //   nothing.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  const ControlStateFlags on = ControlState::activated;
  const gfx::Rect all{0, 0, 13, 13};
  EXPECT_EQ(picture(mark(false, {}), all),
            "mmmmmmmmmmmmm\n"
            "mdddddddddddW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdWWWWWWWWWvW\n"
            "mdvvvvvvvvvvW\n"
            "mWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, on), all),
            "mmmmmmmmmmmmm\n"
            "mdddddddddddW\n"
            "mdWWWWWWWWWvW\n"
            "mdW##WWW##WvW\n"
            "mdW###W###WvW\n"
            "mdWW#####WWvW\n"
            "mdWWW###WWWvW\n"
            "mdWW#####WWvW\n"
            "mdW###W###WvW\n"
            "mdW##WWW##WvW\n"
            "mdWWWWWWWWWvW\n"
            "mdvvvvvvvvvvW\n"
            "mWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, ControlState::partially_activated), all),
            "mmmmmmmmmmmmm\n"
            "mdddddddddddW\n"
            "mddddddddddvW\n"
            "mddWWWWWWWdvW\n"
            "mdd#######dvW\n"
            "mddWWWWWWWdvW\n"
            "mdd#######dvW\n"
            "mddWWWWWWWdvW\n"
            "mdd#######dvW\n"
            "mddWWWWWWWdvW\n"
            "mddddddddddvW\n"
            "mdvvvvvvvvvvW\n"
            "mWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(true, {}), all),
            "~~~~mmmmm~~~~\n"
            "~~mmdddddmm~~\n"
            "~mddWWWWWd~W~\n"
            "~mdWWWWWWW~W~\n"
            "mdWWWWWWWWW~W\n"
            "mdWWWWWWWWW~W\n"
            "mdWWWWWWWWW~W\n"
            "mdWWWWWWWWW~W\n"
            "mdWWWWWWWWW~W\n"
            "~mdWWWWWWW~W~\n"
            "~m~~WWWWW~~W~\n"
            "~~WW~~~~~WW~~\n"
            "~~~~WWWWW~~~~\n");
  EXPECT_EQ(picture(mark(true, on), all),
            "~~~~mmmmm~~~~\n"
            "~~mmdddddmm~~\n"
            "~mddWWWWWd~W~\n"
            "~mdWWWWWWW~W~\n"
            "mdWWW###WWW~W\n"
            "mdWW#####WW~W\n"
            "mdWW#####WW~W\n"
            "mdWW#####WW~W\n"
            "mdWWW###WWW~W\n"
            "~mdWWWWWWW~W~\n"
            "~m~~WWWWW~~W~\n"
            "~~WW~~~~~WW~~\n"
            "~~~~WWWWW~~~~\n");
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    for (const ControlStateFlags state : {ControlStateFlags{}, on}) {
      const std::string rest = picture(mark(radio, state), all);
      EXPECT_EQ(picture(mark(radio, state | ControlState::hover), all), rest);
      EXPECT_EQ(picture(mark(radio, state | ControlState::disabled), all),
                rest);
    }
    EXPECT_TRUE(is_near(mark(radio, ControlState::clicked).at(6, 6), paper));
  }
  for (const bool dark : {false, true}) {
    const Rgba8 off = mark(false, {}, dark).at(6, 6);
    for (const ControlState state :
         {ControlState::partially_activated, ControlState::activated}) {
      EXPECT_GT(std::abs(mark(false, state, dark).at(6, 6).g - off.g), 60)
          << dark;
    }
  }
}

TEST(Kde2LookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels inside the edge differ clearly.
  // Why it matters: in KDE the dots are around the label, which NewGUI draws
  //   without the look; without a sign in the box one would not find the focus.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < 13 * 13; i++) {
          const int step = std::abs(with.at(i % 13, i / 13).g -
                                    without.at(i % 13, i / 13).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(Kde2LookTest, DrawsTheIconOfAToolButton) {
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

TEST(Kde2LookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 40 x 16, off, on, and on but disabled.
  // Success criteria: the edges of a text field; off, a slider's thumb in the
  //   left half and gray beside it; on, it is in the right half and the rest
  //   has the accent; no accent when disabled.
  // Why it matters: NewGUI has this control and KDE 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 8, 6, 9}), "mdmWv~\n");
  EXPECT_EQ(picture(toggle({}), {17, 8, 22, 9}), "md#mm\n");
  EXPECT_EQ(picture(toggle(on), {0, 8, 4, 9}), "mdFF\n");
  EXPECT_EQ(picture(toggle(on), {18, 8, 24, 9}), "FFmWv~\n");
  EXPECT_EQ(picture(toggle(on), {35, 8, 40, 9}), "md#vW\n");
  const Rgba8 disabled = toggle(on | ControlState::disabled).at(10, 8);
  EXPECT_LT(std::abs(disabled.b - disabled.g), 8);
}

TEST(Kde2LookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 90 x 23 filled to 36 in the palette's
  //   color and in a color of the application, a full one, and one that has not
  //   begun.
  // Success criteria: the pixels of the original: a line around, dark above and
  //   at the left and light on the other sides; in it blocks of 7 x 13 with 2
  //   between them in the accent or in the application's color, none of them
  //   cut off.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(90, 23,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(36, 0x547098);
  EXPECT_EQ(picture(image, {0, 0, 20, 23}),
            "dddddddddddddddddddd\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~FFFFFFF~~FFFFFFF~~\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "d~~~~~~~~~~~~~~~~~~~\n"
            "WWWWWWWWWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(image, {27, 10, 42, 11}), "~~FFFFFFF~~~~~~\n");
  EXPECT_EQ(picture(image, {86, 10, 90, 11}), "~~~W\n");
  EXPECT_EQ(picture(progress(90, 0x547098), {79, 10, 90, 11}), "FF~~~~~~~~W\n");
  const test::Image green = progress(36, 0x4E9A06);
  EXPECT_TRUE(is_near(green.at(4, 10), rgb(0x4E9A06)));
  EXPECT_EQ(count(pattern(progress(0, 0x547098), {1, 1, 89, 22}, paper)),
            88 * 21);
}

TEST(Kde2LookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   120 x 16, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb in every state and both directions.
  // Success criteria: the pixels of the original's groove with its round ends;
  //   one color unless the application gives two, filled from below when
  //   upright; a thumb of 18 x 16 at a font of 12 with three grooves across it,
  //   which neither the mouse nor holding it changes.
  // Why it matters: the thumb is what one takes; the groove shows how far it
  //   can go.
  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(
        level ? 120 : 16, level ? 16 : 100,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& /*rect*/) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(
              context,
              level ? gfx::Rect{0, 5, 120, 12} : gfx::Rect{5, 0, 12, 100}, {},
              filled ? color(0x00FF00) : bar, bar, 0.4F, {}, orientation);
        });
  };
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  EXPECT_EQ(picture(slider(across, false), {0, 5, 8, 12}),
            "~~dddddd\n"
            "~#######\n"
            "d#dddddd\n"
            "d#dddddd\n"
            "d#dddddd\n"
            "~W######\n"
            "~~WWWWWW\n");
  EXPECT_EQ(picture(slider(across, false), {114, 5, 120, 12}),
            "dddd~~\n"
            "####d~\n"
            "dddd#W\n"
            "dddd#W\n"
            "dddd#W\n"
            "####W~\n"
            "WWWW~~\n");
  EXPECT_EQ(picture(slider(upright, false), {5, 50, 12, 51}), "d#ddd#W\n");
  const Rgba8 green = rgb(0x00FF00);
  EXPECT_TRUE(is_near(slider(across, true).at(20, 8), green));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 8), edge));
  EXPECT_TRUE(is_near(slider(upright, true).at(8, 70), green));
  EXPECT_TRUE(is_near(slider(upright, true).at(8, 40), edge));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = kde2look::create_kde2_look();
  const gfx::Size size{std::round(18 * factor), std::round(16 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 18 : 16, level ? 16 : 18,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::disabled)}) {
    // without the corners, where the original shows the groove
    EXPECT_EQ(picture(thumb(flags, across), {0, 0, 18, 16}),
              "~mmmmmmmmmmmmmmmm~\n"
              "mWWWWWWWWWWWWWWWW#\n"
              "mWvvvvvvvvvvvvvvd#\n"
              "mWv~~~~~~~~~~~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~Wd~Wd~Wd~~md#\n"
              "mWv~~~~~~~~~~~~md#\n"
              "mWvmmmmmmmmmmmmmd#\n"
              "mWddddddddddddddd#\n"
              "~################~\n");
  }
  expect_shades(thumb({}, across), 4, 3, true,
                {0xEB, 0xE9, 0xE7, 0xE5, 0xE4, 0xE2, 0xE0, 0xDE, 0xDD, 0xDB});
  EXPECT_EQ(picture(thumb({}, upright), {0, 0, 16, 18}),
            "~mmmmmmmmmmmmmm~\n"
            "mWWWWWWWWWWWWWW#\n"
            "mWvvvvvvvvvvvvd#\n"
            "mWv~~~~~~~~~~md#\n"
            "mWv~~~~~~~~~~md#\n"
            "mWv~WWWWWWWW~md#\n"
            "mWv~dddddddd~md#\n"
            "mWv~~~~~~~~~~md#\n"
            "mWv~WWWWWWWW~md#\n"
            "mWv~dddddddd~md#\n"
            "mWv~~~~~~~~~~md#\n"
            "mWv~WWWWWWWW~md#\n"
            "mWv~dddddddd~md#\n"
            "mWv~~~~~~~~~~md#\n"
            "mWv~~~~~~~~~~md#\n"
            "mWvmmmmmmmmmmmd#\n"
            "mWddddddddddddd#\n"
            "~##############~\n");
  expect_shades(thumb({}, upright), 3, 3, false,
                {0xED, 0xEB, 0xEA, 0xE9, 0xE8, 0xE6, 0xE5, 0xE4, 0xE3, 0xE1});
}

TEST(Kde2LookTest, TabsOpenToTheirPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the selected one is a pixel higher, has the color of the
  //   page and no line towards it; the other stands on the page's edge and is
  //   darker where the light comes from; above, the pixels of the original's
  //   cut corners.
  // Why it matters: tabs can be at any side of their page; a line in between
  //   would cut the selected tab from what it belongs to.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(40, 40,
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
    // the pixel \a depth from the bar's outer edge, in the middle of the tab
    const auto at_depth = [side](const test::Image& image, std::int32_t depth) {
      switch (side) {
        case look::Border::top:
          return image.at(20, depth);
        case look::Border::bottom:
          return image.at(20, 39 - depth);
        case look::Border::left:
          return image.at(depth, 20);
        case look::Border::right:
          return image.at(39 - depth, 20);
      }
      return Rgba8{};
    };
    const bool lit = side == look::Border::top || side == look::Border::left;
    const Rgba8 pale = rgb(0xF2F2F2);
    const test::Image selected = tab(true);
    EXPECT_TRUE(is_near(at_depth(selected, 0), lit ? white : black));
    EXPECT_TRUE(is_near(at_depth(selected, 1), lit ? pale : edge));
    for (const std::int32_t depth : {2, 20, 38, 39}) {
      EXPECT_TRUE(is_near(at_depth(selected, depth), paper)) << depth;
    }
    const test::Image other = tab(false);
    EXPECT_TRUE(is_near(at_depth(other, 0), paper));
    EXPECT_TRUE(is_near(at_depth(other, 1), lit ? edge : black));
    EXPECT_TRUE(is_near(at_depth(other, 2), lit ? pale : edge));
    for (const std::int32_t depth : {3, 20, 38}) {
      EXPECT_TRUE(is_near(at_depth(other, depth), lit ? mid : paper)) << depth;
    }
    EXPECT_TRUE(is_near(at_depth(other, 39), lit ? white : black));
    if (side == look::Border::top) {
      // the corner that is cut off
      EXPECT_EQ(picture(selected, {0, 0, 8, 8}),
                "~~~~WWWW\n"
                "~~~Wvvvv\n"
                "~~Wv~~~~\n"
                "~Wv~~~~~\n"
                "Wv~~~~~~\n"
                "Wv~~~~~~\n"
                "Wv~~~~~~\n"
                "Wv~~~~~~\n");
      EXPECT_EQ(picture(other, {0, 1, 8, 9}),
                "~~~~dddd\n"
                "~~~dvvvv\n"
                "~~dvmmmm\n"
                "~dvmmmmm\n"
                "dvmmmmmm\n"
                "dvmmmmmm\n"
                "dvmmmmmm\n"
                "dvmmmmmm\n");
    }
  }
}

TEST(Kde2LookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 16 x 100 and one of 100 x 16 with a thumb
  //   from 20 to 60, at rest, under the mouse, held and with nothing to scroll;
  //   whether the look has buttons at the ends; such buttons in every state and
  //   direction.
  // Success criteria: the pixels of the original: a trough and in it the raised
  //   thumb with three grooves; the light and the dark line change places while
  //   the thumb or a button is held; the mouse changes nothing; with nothing to
  //   scroll the thumb takes the whole bar and the arrows are pale.
  // Why it matters: the thumb shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 20, 15, 60} : gfx::Rect{20, 1, 60, 15};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    const test::Image rest = bar(upright, flags);
    EXPECT_EQ(picture(rest, {0, 36, 16, 44}),
              "dW~WWWWWWWWWW~md\n"
              "dW~mmmmmmmmmm~md\n"
              "dW~~~~~~~~~~~~md\n"
              "dW~WWWWWWWWWW~md\n"
              "dW~mmmmmmmmmm~md\n"
              "dW~~~~~~~~~~~~md\n"
              "dW~WWWWWWWWWW~md\n"
              "dW~mmmmmmmmmm~md\n");
    EXPECT_EQ(picture(rest, {0, 56, 16, 62}),
              "dW~~~~~~~~~~~~md\n"
              "dW~~~~~~~~~~~~md\n"
              "dWmmmmmmmmmmmmmd\n"
              "dddddddddddddddd\n"
              "d~~~~~~~~~~~~~~d\n"
              "d~~~~~~~~~~~~~~d\n");
  }
  EXPECT_EQ(picture(bar(across, {}), {14, 0, 24, 16}),
            "dddddddddd\n"
            "~~~~~~dWWW\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dW~~\n"
            "~~~~~~dWmm\n"
            "dddddddddd\n");
  expect_shades(bar(upright, {}), 1, 80, false,
                {0xD8, 0xD6, 0xD5, 0xD4, 0xD3, 0xD1, 0xD0, 0xCF, 0xCE, 0xCC,
                 0xCB, 0xCA, 0xC9, 0xC8});
  expect_shades(
      bar(upright, {}), 2, 25, false,
      {0xEF, 0xEE, 0xED, 0xEB, 0xEA, 0xE9, 0xE8, 0xE6, 0xE5, 0xE4, 0xE3, 0xE1});
  expect_shades(bar(across, {}), 80, 1, true,
                {0xD8, 0xD6, 0xD5, 0xD4, 0xD3, 0xD1, 0xD0, 0xCF, 0xCE, 0xCC,
                 0xCB, 0xCA, 0xC9, 0xC8});
  expect_shades(
      bar(across, {}), 25, 2, true,
      {0xEE, 0xEC, 0xEB, 0xE9, 0xE7, 0xE5, 0xE4, 0xE2, 0xE0, 0xDE, 0xDD, 0xDB});
  EXPECT_EQ(picture(bar(upright, ControlState::activated), {0, 48, 16, 49}),
            "dm~~~~~~~~~~~~Wd\n");
  const test::Image idle = bar(upright, ControlState::disabled);
  EXPECT_EQ(picture(idle, {0, 0, 16, 3}),
            "dddddddddddddddd\n"
            "dWWWWWWWWWWWWWWd\n"
            "dW~~~~~~~~~~~~md\n");
  EXPECT_EQ(picture(idle, {0, 80, 16, 81}), "dW~~~~~~~~~~~~md\n");
  EXPECT_TRUE(kde2look::create_kde2_look()->has_scroll_bar_arrows());

  // the lines at a button's edge are those of the bar, a pixel outside
  const auto end = [](ControlStateFlags flags, bool down,
                      look::ArrowDirection direction) {
    return drawn(16, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect.inset_by_copy(1, 1), {}, {}, flags,
                       direction, layout::Orientation::vertical, down);
                 });
  };
  const gfx::Rect all{0, 0, 16, 16};
  const auto up = look::ArrowDirection::up;
  EXPECT_EQ(picture(end({}, false, up), all),
            "dddddddddddddddd\n"
            "dWWWWWWWWWWWWWWd\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~##~~~~~md\n"
            "dW~~~~####~~~~md\n"
            "dW~~~######~~~md\n"
            "dW~~########~~md\n"
            "dW~~########~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dWmmmmmmmmmmmmmd\n"
            "dddddddddddddddd\n");
  EXPECT_EQ(picture(end(ControlState::hover, false, up), all),
            picture(end({}, false, up), all));
  EXPECT_EQ(picture(end({}, true, up), all),
            "dddddddddddddddd\n"
            "dmmmmmmmmmmmmmmd\n"
            "dm~~~~~~~~~~~~Wd\n"
            "dm~~~~~~~~~~~~Wd\n"
            "dm~~~~~~~~~~~~Wd\n"
            "dm~~~~~##~~~~~Wd\n"
            "dm~~~~####~~~~Wd\n"
            "dm~~~######~~~Wd\n"
            "dm~~########~~Wd\n"
            "dm~~########~~Wd\n"
            "dm~~~~~~~~~~~~Wd\n"
            "dm~~~~~~~~~~~~Wd\n"
            "dm~~~~~~~~~~~~Wd\n"
            "dm~~~~~~~~~~~~Wd\n"
            "dmWWWWWWWWWWWWWd\n"
            "dddddddddddddddd\n");
  EXPECT_EQ(picture(end(ControlState::disabled, false, up), all),
            "dddddddddddddddd\n"
            "dWWWWWWWWWWWWWWd\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~mm~~~~~md\n"
            "dW~~~~mmmm~~~~md\n"
            "dW~~~mmmmmm~~~md\n"
            "dW~~mmmmmmmm~~md\n"
            "dW~~mmmmmmmm~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dWmmmmmmmmmmmmmd\n"
            "dddddddddddddddd\n");
  EXPECT_EQ(picture(end({}, false, look::ArrowDirection::down), all),
            "dddddddddddddddd\n"
            "dWWWWWWWWWWWWWWd\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~########~~md\n"
            "dW~~########~~md\n"
            "dW~~~######~~~md\n"
            "dW~~~~####~~~~md\n"
            "dW~~~~~##~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dWmmmmmmmmmmmmmd\n"
            "dddddddddddddddd\n");
  EXPECT_EQ(picture(end({}, false, look::ArrowDirection::left), all),
            "dddddddddddddddd\n"
            "dWWWWWWWWWWWWWWd\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~##~~~~md\n"
            "dW~~~~~###~~~~md\n"
            "dW~~~~####~~~~md\n"
            "dW~~~#####~~~~md\n"
            "dW~~~#####~~~~md\n"
            "dW~~~~####~~~~md\n"
            "dW~~~~~###~~~~md\n"
            "dW~~~~~~##~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dWmmmmmmmmmmmmmd\n"
            "dddddddddddddddd\n");
  EXPECT_EQ(picture(end({}, false, look::ArrowDirection::right), all),
            "dddddddddddddddd\n"
            "dWWWWWWWWWWWWWWd\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~##~~~~~~md\n"
            "dW~~~~###~~~~~md\n"
            "dW~~~~####~~~~md\n"
            "dW~~~~#####~~~md\n"
            "dW~~~~#####~~~md\n"
            "dW~~~~####~~~~md\n"
            "dW~~~~###~~~~~md\n"
            "dW~~~~##~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dW~~~~~~~~~~~~md\n"
            "dWmmmmmmmmmmmmmd\n"
            "dddddddddddddddd\n");
}

TEST(Kde2LookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; a menu of
  //   109 x 82 with a selected item, the mark of an item and the arrow of one
  //   with a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the pixels of the original: the edges of bar and menu;
  //   the item and the open title are hollows, on which the text keeps its
  //   color; the mark stands in a hollow of its own; no shadow.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 3, 31, 21};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {0, 0, 7, 7}),
            "WWWWWWW\n"
            "W~~~~~~\n"
            "W~~~~~~\n"
            "W~~dddd\n"
            "W~~dvvv\n"
            "W~~dvvv\n"
            "W~~dvvv\n");
  EXPECT_EQ(picture(bar, {28, 16, 34, 21}),
            "vvW~~~\n"
            "vvW~~~\n"
            "vvW~~~\n"
            "vvW~~~\n"
            "WWW~~~\n");
  EXPECT_EQ(picture(bar, {57, 20, 60, 25}),
            "~~d\n"
            "~~d\n"
            "~~d\n"
            "~~d\n"
            "ddd\n");
  expect_shades(bar, 50, 0, true,
                {0xFF, 0xF0, 0xEE, 0xEC, 0xEB, 0xE9, 0xE7, 0xE5, 0xE4,
                 0xE2, 0xE0, 0xDE, 0xDD, 0xDB, 0xD9, 0xD7, 0xD6, 0xD4,
                 0xD2, 0xD0, 0xCF, 0xCD, 0xCB, 0xC9, 0x4E});

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      109, 82,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        EXPECT_EQ(rect, (gfx::Rect{2, 2, 107, 80}));
        look.draw_menu_item_mark(context, {2, 21, 28, 40}, text, {});
        gfx::Rect item{2, 42, 107, 61};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        gfx::Rect arrow{80, 61, 100, 80};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  EXPECT_EQ(picture(menu, {0, 0, 6, 4}),
            "vvvvvv\n"
            "vWWWWW\n"
            "vW~~~~\n"
            "vW~~~~\n");
  EXPECT_EQ(picture(menu, {103, 78, 109, 82}),
            "~~~~d#\n"
            "~~~~d#\n"
            "ddddd#\n"
            "######\n");
  EXPECT_EQ(picture(menu, {105, 0, 109, 3}),
            "vvv#\n"
            "WWd#\n"
            "~~d#\n");
  EXPECT_EQ(picture(menu, {0, 20, 24, 40}),
            "vW~~~~~~~~~~~~~~~~~~~~~~\n"
            "vWdddddddddddddddddddW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvv#vvvvW~~\n"
            "vWdvvvvvvvvvvvv##vvvvW~~\n"
            "vWdvvvvvvv#vvv###vvvvW~~\n"
            "vWdvvvvvvv##v###vvvvvW~~\n"
            "vWdvvvvvvv#####vvvvvvW~~\n"
            "vWdvvvvvvvv###vvvvvvvW~~\n"
            "vWdvvvvvvvvv#vvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWdvvvvvvvvvvvvvvvvvvW~~\n"
            "vWWWWWWWWWWWWWWWWWWWWW~~\n");
  EXPECT_EQ(picture(menu, {0, 42, 5, 45}), "vWddd\nvWdvv\nvWdvv\n");
  EXPECT_EQ(picture(menu, {104, 58, 109, 61}), "vvWd#\nvvWd#\nWWWd#\n");
  EXPECT_EQ(count(pattern(menu, {80, 61, 100, 80}, black)), 28);
  EXPECT_EQ(picture(menu, {88, 67, 93, 75}),
            "##~~~\n"
            "###~~\n"
            "####~\n"
            "#####\n"
            "#####\n"
            "####~\n"
            "###~~\n"
            "##~~~\n");
  for (const bool dark : {false, true}) {
    EXPECT_EQ(kde2look::create_kde2_look()->menu_bar_item_text_color(
                  kde2look::kde2_palette(dark)),
              color(dark ? 0xE6E6E6 : 0x000000));
  }
  EXPECT_EQ(kde2look::create_kde2_look()->menu_shadow_insets(), look::Insets{});
}

TEST(Kde2LookTest, DropDownsHaveAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 22 at rest, under
  //   the mouse, disabled and with the focus: its edges, surface and arrow.
  // Success criteria: the pixels of the original, which neither the mouse nor
  //   disabling it changes; the dots of the focus lie beside the edge, which
  //   NewGUI leaves visible.
  // Why it matters: the arrow tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 22,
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
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::disabled)}) {
    const test::Image rest = field(flags);
    EXPECT_EQ(picture(rest, {0, 0, 5, 5}),
              "~dddd\n"
              "ddWWW\n"
              "dW~~~\n"
              "dW~~~\n"
              "dW~~~\n");
    EXPECT_EQ(picture(rest, {0, 18, 5, 22}),
              "dW~~~\n"
              "dW~~~\n"
              "dmmmm\n"
              "~dddd\n");
    EXPECT_EQ(picture(rest, {60, 0, 80, 22}),
              "ddddddddddddddddddd~\n"
              "WWWWWWWWWWWWWWWWWWWd\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~########~~~md\n"
              "~~~~~~~########~~~md\n"
              "~~~~~~~~######~~~~md\n"
              "~~~~~~~~~####~~~~~md\n"
              "~~~~~~~~~~##~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "~~~~~~~~~~~~~~~~~~md\n"
              "mmmmmmmmmmmmmmmmmmmd\n"
              "ddddddddddddddddddd~\n");
    expect_shades(
        rest, 60, 0, true,
        {0x4E, 0xFF, 0xF0, 0xEE, 0xEC, 0xEB, 0xE9, 0xE7, 0xE5, 0xE4, 0xE2,
         0xE0, 0xDE, 0xDD, 0xDB, 0xD9, 0xD7, 0xD6, 0xD4, 0xD2, 0xB7, 0x4E});
  }
  EXPECT_EQ(pattern(field(ControlState::focused), {1, 1, 11, 2}, black),
            "#.#.#.#.#.\n");
}

TEST(Kde2LookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons of 14 x 9 at
  //   rest; the upper one under the mouse, pressed as NewGUI's spinner says it
  //   (activated) and disabled.
  // Success criteria: it has; the pixels of the original: a small button each
  //   with an arrow of 7 x 4, without a gradient under the mouse; pressed
  //   darker, with a light arrow a pixel to the lower right; a pale arrow when
  //   disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(kde2look::create_kde2_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    return drawn(14, 9,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const gfx::Rect all{0, 0, 14, 9};
  const auto up = look::ArrowDirection::up;
  EXPECT_EQ(picture(button_of({}, up), all),
            "~dddddddddddd~\n"
            "dmmmmmmmmmmmmd\n"
            "dmWWWWW#WWWWmd\n"
            "dmWWWW###WWmmd\n"
            "dmWW~#####~~md\n"
            "dmWW#######~md\n"
            "dmWW~~~~~~~~md\n"
            "dmmmmmmmmmmmmd\n"
            "~dddddddddddd~\n");
  EXPECT_EQ(picture(button_of({}, look::ArrowDirection::down), all),
            "~dddddddddddd~\n"
            "dmmmmmmmmmmmmd\n"
            "dmWWWWWWWWWWmd\n"
            "dmWW#######mmd\n"
            "dmWW~#####~~md\n"
            "dmWW~~###~~~md\n"
            "dmWW~~~#~~~~md\n"
            "dmmmmmmmmmmmmd\n"
            "~dddddddddddd~\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), {4, 6, 9, 7}),
            "vvvvv\n");
  EXPECT_EQ(picture(button_of(ControlState::activated, up), {0, 0, 14, 7}),
            "~dddddddddddd~\n"
            "dmmmmmmmmmmmmd\n"
            "dmmmmmmmmmmmWd\n"
            "dmmmmmmmWmmmWd\n"
            "dmmmmmmWWWmmWd\n"
            "dmmmmmWWWWWmWd\n"
            "dmmmmWWWWWWWWd\n");
  const test::Image disabled = button_of(ControlState::disabled, up);
  EXPECT_EQ(count(pattern(disabled, {2, 2, 12, 7}, black)), 0);
  EXPECT_EQ(picture(disabled, {4, 5, 11, 6}), "mmmmmmm\n");
}

TEST(Kde2LookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: the measured sunk lines around white, or a gray when
  //   disabled; neither the mouse nor the focus changes them; red when invalid;
  //   the background named is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = kde2look::create_kde2_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Rgba8 inside{};
  };
  const look::Palette light = kde2look::kde2_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .inside = white},
        Case{.name = "hover", .flags = ControlState::hover, .inside = white},
        Case{.name = "focus", .flags = ControlState::focused, .inside = white},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .inside = paper}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(100, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 2, 3}),
              "mm\n"
              "md\n"
              "md\n");
    EXPECT_EQ(picture(image, {98, 0, 100, 3}),
              "mm\n"
              "dW\n"
              "vW\n");
    EXPECT_EQ(picture(image, {98, 21, 100, 23}),
              "vW\n"
              "WW\n");
    EXPECT_EQ(picture(image, {0, 21, 2, 23}),
              "md\n"
              "mW\n");
    EXPECT_TRUE(is_near(image.at(50, 2), check.inside));
    EXPECT_TRUE(is_near(image.at(2, 12), check.inside));
    EXPECT_TRUE(is_near(image.at(97, 20), check.inside));
    const auto background =
        look->text_control_background(light, {}, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), check.inside));
  }
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image invalid = drawn(
        100, 23,
        [](const look::ControlLook& given, look::DrawContext& context,
           gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {},
                                         ControlState::invalid);
        },
        dark);
    EXPECT_GT(invalid.at(50, 1).r, invalid.at(50, 1).b + 80);
    const look::Palette palette = kde2look::kde2_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(Kde2LookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a group has a dark line with a light copy a pixel to the
  //   lower right, and room within; a list has the lines of a text field, of
  //   which the inner one takes the accent with the focus.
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
  EXPECT_TRUE(is_near(group.at(30, 0), edge));
  EXPECT_TRUE(is_near(group.at(30, 1), white));
  EXPECT_TRUE(is_near(group.at(30, 2), paper));
  EXPECT_TRUE(is_near(group.at(58, 20), edge));
  EXPECT_TRUE(is_near(group.at(59, 20), white));
  EXPECT_TRUE(is_near(group.at(30, 38), edge));
  EXPECT_TRUE(is_near(group.at(30, 39), white));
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "mmm\nmdd\nmd~\n");
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "~vW\nvvW\nWWW\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            "mmm\nmFF\nmF~\n");
}

TEST(Kde2LookTest, SplittersAreRaisedBars) {
  // What is tested: the splitter of a split view beside each other, 6 x 80, and
  //   of one above each other, 80 x 6; and one of a single pixel.
  // Success criteria: the pixels of the original from end to end: a dark line
  //   without the corners, light within it above and at the left; the same
  //   lines in both directions; a thin one has the window's color.
  // Why it matters: the raised bar is all that shows that one can take it.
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
  const test::Image upright = splitter(6, 80);
  EXPECT_EQ(picture(upright, {0, 0, 6, 5}),
            "~dddd~\n"
            "dWWWmd\n"
            "dWvvmd\n"
            "dWv~md\n"
            "dWv~md\n");
  EXPECT_EQ(picture(upright, {0, 75, 6, 80}),
            "dWv~md\n"
            "dWv~md\n"
            "dWv~md\n"
            "dmmmmd\n"
            "~dddd~\n");
  EXPECT_EQ(picture(splitter(80, 6), {40, 0, 41, 6}), "d\nW\nv\n~\nm\nd\n");
  EXPECT_EQ(count(pattern(splitter(1, 80), {0, 0, 1, 80}, paper)), 80);
}

TEST(Kde2LookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles are dark gray, and light in
  //   dark windows; the look wants the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = kde2look::create_kde2_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_TRUE(is_near(
      pixel(look->column_title_text_color(kde2look::kde2_palette(false))),
      edge));
  EXPECT_EQ(look->column_title_text_color(kde2look::kde2_palette(true)),
            color(0xE6E6E6));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(Kde2LookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   box of a closed and an open row.
  // Success criteria: the accent from edge to edge with white text; the mouse
  //   marks nothing; the titles of columns and the boxes of rows, with a minus
  //   when open and a plus when closed, have the pixels of the original.
  // Why it matters: the selection is what the next command acts on.
  const auto look = kde2look::create_kde2_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = kde2look::kde2_palette(dark);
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
      EXPECT_TRUE(is_near(row(selected).at(0, 0), chosen));
      EXPECT_TRUE(is_near(row(selected).at(99, 20), chosen));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0xFFFFFF));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E6 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x262626 : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(60, 21,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_EQ(picture(title(flags), {0, 0, 4, 4}),
              "WWWW\n"
              "Wvvv\n"
              "Wv~~\n"
              "Wv~~\n");
    EXPECT_EQ(picture(title(flags), {56, 17, 60, 21}),
              "~~d#\n"
              "~~d#\n"
              "ddd#\n"
              "####\n");
    expect_shades(
        title(flags), 10, 0, true,
        {0xFF, 0xF2, 0xF0, 0xEE, 0xEC, 0xEB, 0xE9, 0xE7, 0xE5, 0xE4, 0xE2,
         0xE0, 0xDE, 0xDD, 0xDB, 0xD9, 0xD7, 0xD6, 0xD4, 0x4E, 0x00});
  }
  EXPECT_EQ(picture(title(ControlState::clicked), {0, 0, 4, 4}),
            "####\n"
            "#ddd\n"
            "#d~~\n"
            "#d~~\n");
  for (const bool open : {false, true}) {
    const test::Image latch =
        drawn(19, 19,
              [open](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                given.draw_list_latch(context, rect, {}, open, {},
                                      look::ListKind::outline);
              });
    EXPECT_EQ(picture(latch, {5, 5, 14, 14}), open ? std::string("#########\n"
                                                                 "#WWWWWWW#\n"
                                                                 "#WWWWWWW#\n"
                                                                 "#WWWWWWW#\n"
                                                                 "#W#####W#\n"
                                                                 "#WWWWWWW#\n"
                                                                 "#WWWWWWW#\n"
                                                                 "#WWWWWWW#\n"
                                                                 "#########\n")
                                                   : "#########\n"
                                                     "#WWWWWWW#\n"
                                                     "#WWW#WWW#\n"
                                                     "#WWW#WWW#\n"
                                                     "#W#####W#\n"
                                                     "#WWW#WWW#\n"
                                                     "#WWW#WWW#\n"
                                                     "#WWWWWWW#\n"
                                                     "#########\n");
  }
}

TEST(Kde2LookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 11 pixels for buttons, 7 for
  //   drop-downs and at least 7 for text fields; the marks and the switch are
  //   13 and 40 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = kde2look::create_kde2_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 11);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 7);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 7);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(40 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(Kde2LookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = kde2look::create_kde2_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = kde2look::kde2_palette(false);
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
