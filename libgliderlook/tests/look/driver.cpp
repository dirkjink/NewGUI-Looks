// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libgliderlook/glider_look.hpp>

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
test::Image drawn_in(const look::Palette& palette, float width, float height,
                     const Drawing& draw) {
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
  draw(*gliderlook::create_glider_look(), context, rect);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    ADD_FAILURE() << image.error().message;
    return {};
  }
  return *image;
}

test::Image drawn(float width, float height, const Drawing& draw,
                  bool dark = false) {
  return drawn_in(gliderlook::glider_palette(dark), width, height, draw);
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

// The colors measured with Glider in Debian 3.1
// (docs/glider-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xEAE8E3);
constexpr Rgba8 steel = rgb(0x7590AE);
constexpr Rgba8 gray = rgb(0x565248);

// The name of a color of the original's controls; '?' for any other.
char name_of(const Rgba8& there) {
  struct Name {
    std::uint32_t color = 0;
    char name = ' ';
  };
  // '#' is black, 'W' white; 'l' and 'd' are the middle and the dark line of a
  // surface at rest, 'L' and 'D' under the mouse, and 'm', 'n' and 'w' the
  // middle, the dark and the light one of what is on; 'b', 'c' and 'e' those of
  // the blue 'a'
  for (const Name& check : {Name{.color = 0x000000, .name = '#'},
                            Name{.color = 0xFFFFFF, .name = 'W'},
                            Name{.color = 0xD1CFC8, .name = 'l'},
                            Name{.color = 0xA39E90, .name = 'd'},
                            Name{.color = 0xD6D2C8, .name = 'L'},
                            Name{.color = 0xADA591, .name = 'D'},
                            Name{.color = 0xADA9A0, .name = 'm'},
                            Name{.color = 0x7F7A6F, .name = 'n'},
                            Name{.color = 0xDBD8D2, .name = 'w'},
                            Name{.color = 0x73879D, .name = 'b'},
                            Name{.color = 0x506072, .name = 'c'},
                            Name{.color = 0x96ADC8, .name = 'e'},
                            Name{.color = 0xABA698, .name = 'k'},
                            Name{.color = 0xDEDCD7, .name = 'G'},
                            Name{.color = 0x565248, .name = 'g'}}) {
    if (is_near(there, rgb(check.color), 1)) {
      return check.name;
    }
  }
  // the surfaces get darker downwards: '.' at rest and under the mouse, 'q'
  // what is on, 'a' the blue
  struct Range {
    std::uint32_t color = 0;
    char name = ' ';
  };
  constexpr int gradient = 15;
  for (const Range& check : {Range{.color = 0xEEECE8, .name = '.'},
                             Range{.color = 0xBAB5AB, .name = 'q'},
                             Range{.color = 0x7590AE, .name = 'a'}}) {
    if (is_near(there, rgb(check.color), gradient + 1)) {
      return check.name;
    }
  }
  return '?';
}

// The pixels of \a area by the names of their colors, a row a line.
std::string picture(const test::Image& image, const gfx::Rect& area) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      rows += name_of(image.at(x, y));
    }
    rows += '\n';
  }
  return rows;
}

// A row of the names in a column of \a image, from \a y0 to \a y1.
std::string column(const test::Image& image, std::int32_t x, std::int32_t y0,
                   std::int32_t y1) {
  std::string names;
  for (std::int32_t y = y0; y < y1; y++) {
    names += name_of(image.at(x, y));
  }
  return names;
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

// Expects the colors in a column of \a image from \a y on: those measured in
// the original, from the top to the bottom.
void expect_column(const test::Image& image, std::int32_t x, std::int32_t y,
                   const std::vector<std::uint32_t>& expected) {
  for (const std::uint32_t wanted : expected) {
    EXPECT_TRUE(is_near(image.at(x, y), rgb(wanted))) << "row " << y;
    y++;
  }
}

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 23,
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

TEST(GliderLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_glider_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "glider", the name
  //   "Glider" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(gliderlook::register_glider_look(registry).has_value());
  const auto again = gliderlook::register_glider_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(gliderlook::glider_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "glider");
  EXPECT_EQ(info.display_name, "Glider");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(GliderLookTest, HasItsMeasuredColors) {
  // What is tested: glider_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by.
  using enum ColorRole;
  const look::Palette light = gliderlook::glider_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = menu_item_text, .expected = black},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = steel},
        Role{.role = list_selected_item_text, .expected = white},
        Role{.role = menu_selected_background, .expected = steel},
        Role{.role = menu_selected_item_text, .expected = white},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_text, .expected = rgb(0x8C8B88)},
        Role{.role = window_border, .expected = black},
        Role{.role = window_inactive_border, .expected = black},
        Role{.role = control_border, .expected = rgb(0xA39E90)},
        Role{.role = status_bar, .expected = steel},
        Role{.role = tool_tip_background, .expected = rgb(0xFFF1BE)},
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
    const look::Palette palette = gliderlook::glider_palette(dark);
    for (const Pair& pair :
         {Pair{.text = panel_text, .below = panel_background},
          Pair{.text = document_text, .below = document_background},
          Pair{.text = menu_item_text, .below = menu_background},
          Pair{.text = control_text, .below = control_background},
          Pair{.text = menu_selected_item_text,
               .below = menu_selected_background},
          Pair{.text = list_item_text, .below = list_background},
          Pair{.text = list_selected_item_text,
               .below = list_selected_background},
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.3F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        gliderlook::create_glider_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(GliderLookTest, FollowsTheAccent) {
  // What is tested: glider_palette() with a green, a yellow, a dark red
  //   and an invalid accent, and a default button in each.
  // Success criteria: progress bars, chosen rows, chosen items of menus and the
  //   frame of windows have the accent, whose text is black on yellow and white
  //   on the others; so has the triangle of the default button; windows and the
  //   surface of the button stay; the invalid color (a NaN) gives the
  //   original's blue.
  // Why it matters: a NaN would draw nothing.
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      gliderlook::glider_palette(false, broken).get(ColorRole::status_bar),
      color(0x7590AE));
  struct Case {
    std::uint32_t accent = 0;
    Rgba8 text{};
  };
  for (const Case& check : {Case{.accent = 0x4E9A06, .text = white},
                            Case{.accent = 0xFFE000, .text = black},
                            Case{.accent = 0x600000, .text = white}}) {
    SCOPED_TRACE(check.accent);
    const look::Palette palette =
        gliderlook::glider_palette(false, color(check.accent));
    for (const ColorRole role :
         {ColorRole::status_bar, ColorRole::list_selected_background,
          ColorRole::menu_selected_background, ColorRole::window_tab}) {
      EXPECT_EQ(palette.get(role), color(check.accent));
    }
    for (const ColorRole role :
         {ColorRole::list_selected_item_text,
          ColorRole::menu_selected_item_text, ColorRole::window_text}) {
      EXPECT_TRUE(is_near(pixel(palette.get(role)), check.text));
    }
    EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xEAE8E3));
    const test::Image image =
        drawn_in(palette, 80, 23,
                 [](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
                   look.draw_button_frame(context, rect, {}, {},
                                          ControlState::default_button);
                 });
    EXPECT_TRUE(is_near(image.at(4, 4), rgb(check.accent)));
    EXPECT_TRUE(is_near(image.at(40, 11), paper));
  }
}

TEST(GliderLookTest, ButtonsHaveTwoLines) {
  // What is tested: the corners of a button of 80 x 23 in every state, the
  //   colors in its middle column, and the corner of the default one.
  // Success criteria: as measured: a middle and a light line above and at the
  //   left, a middle and a dark one below and at the right, the other way
  //   around while pressed and when on, and between them a surface that gets
  //   darker downwards; the default one has a blue triangle.
  // Why it matters: these fine lines are what one knows this look by.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string first;
    std::string last;
  };
  const ControlStateFlags on = ControlState::activated;
  const std::string rest_first = "llll\nlWWW\nlW..\n";
  const std::string rest_last = "..ld\nllld\ndddd\n";
  const std::string pressed_first = "mmmm\nmnnn\nmnqq\n";
  const std::string pressed_last = "qqmw\nmmmw\nwwww\n";
  for (const Case& check : {Case{.name = "rest",
                                 .flags = {},
                                 .first = rest_first,
                                 .last = rest_last},
                            Case{.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .first = rest_first,
                                 .last = rest_last},
                            Case{.name = "disabled, on",
                                 .flags = on | ControlState::disabled,
                                 .first = "llll\nlddd\nld..\n",
                                 .last = "..lW\nlllW\nWWWW\n"},
                            Case{.name = "hover",
                                 .flags = ControlState::hover,
                                 .first = "LLLL\nLWWW\nLW..\n",
                                 .last = "..LD\nLLLD\nDDDD\n"},
                            Case{.name = "pressed",
                                 .flags = ControlState::clicked,
                                 .first = pressed_first,
                                 .last = pressed_last},
                            Case{.name = "on",
                                 .flags = on,
                                 .first = pressed_first,
                                 .last = pressed_last},
                            Case{.name = "on, hover",
                                 .flags = on | ControlState::hover,
                                 .first = pressed_first,
                                 .last = pressed_last}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_EQ(picture(image, {0, 0, 4, 3}), check.first);
    EXPECT_EQ(picture(image, {76, 20, 80, 23}), check.last);
  }
  expect_column(button({}), 40, 0,
                {0xD1CFC8, 0xFFFFFF, 0xF3F1EE, 0xF2F0ED, 0xF1EFEC, 0xF0EEEB,
                 0xEFEDE9, 0xEEECE8, 0xEDEBE7, 0xECEAE6, 0xEBE9E5, 0xEAE8E3,
                 0xE9E7E2, 0xE8E6E1, 0xE8E5E0, 0xE7E4DF, 0xE6E3DE, 0xE5E2DC,
                 0xE4E1DB, 0xE3E0DA, 0xE2DFD9, 0xD1CFC8, 0xA39E90});
  expect_column(button(ControlState::hover), 40, 0,
                {0xD6D2C8, 0xFFFFFF, 0xFAF9F7, 0xF9F8F6, 0xF8F7F5, 0xF8F6F3,
                 0xF7F5F2, 0xF6F4F1, 0xF5F3EF, 0xF4F2EE, 0xF3F1ED, 0xF2F0EC,
                 0xF1EFEA, 0xF1EEE9, 0xF0EDE8, 0xEFECE6, 0xEEEBE5, 0xEDEAE4,
                 0xECE9E2, 0xEBE8E1, 0xEAE7E0, 0xD6D2C8, 0xADA591});
  expect_column(button(on), 40, 0,
                {0xADA9A0, 0x7F7A6F, 0xC1BCB3, 0xC0BCB2, 0xC0BBB1, 0xBFBAB0,
                 0xBEB9B0, 0xBDB8AF, 0xBCB8AE, 0xBCB7AD, 0xBBB6AC, 0xBAB5AB,
                 0xB9B4AA, 0xB9B4A9, 0xB8B3A9, 0xB7B2A8, 0xB6B1A7, 0xB6B0A6,
                 0xB5B0A5, 0xB4AFA4, 0xB3AEA3, 0xADA9A0, 0xDBD8D2});
  if (text::TextSystem::get_default().font_size(text::FontRole::plain) == 12) {
    EXPECT_EQ(picture(button(ControlState::default_button), {0, 0, 13, 12}),
              "lllllllllllll\n"
              "lWWWWWWWWWWWW\n"
              "lWkkkkkkkkk..\n"
              "lWkaaaaaaaW..\n"
              "lWkaaaaaaW...\n"
              "lWkaaaaaW....\n"
              "lWkaaaaW.....\n"
              "lWkaaaW......\n"
              "lWkaaW.......\n"
              "lWkaW........\n"
              "lWkW.........\n"
              "lW...........\n");
  }
}

TEST(GliderLookTest, IsDarkInDarkWindows) {
  // What is tested: a button at rest, under the mouse and on in dark windows.
  // Success criteria: what the original's engine makes of dark colors, with its
  //   lines and its gradient: on is the darkest, under the mouse the lightest.
  // Why it matters: nobody could read the light text on light surfaces.
  expect_column(button({}, true), 40, 0, {0x383838, 0x484848, 0x3E3E3E});
  expect_column(button({}, true), 40, 20, {0x393939, 0x383838, 0x282828});
  expect_column(button(ControlState::hover, true), 40, 0,
                {0x434343, 0x565656, 0x4B4B4B});
  expect_column(button(ControlState::activated, true), 40, 0,
                {0x2C2C2C, 0x202020, 0x323232});
}

TEST(GliderLookTest, LinesTheFocus) {
  // What is tested: the corners of a button with the focus, at rest, on and
  //   disabled.
  // Success criteria: as measured, a blue line around it, for which the button
  //   gets smaller by a pixel at every side; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  EXPECT_EQ(picture(button(focused), {0, 0, 5, 4}),
            "aaaaa\nallll\nalWWW\nalW..\n");
  EXPECT_EQ(picture(button(focused), {75, 19, 80, 23}),
            "..lda\nlllda\ndddda\naaaaa\n");
  EXPECT_EQ(picture(button(focused | ControlState::activated), {0, 0, 5, 4}),
            "aaaaa\nammmm\namnnn\namnqq\n");
  EXPECT_EQ(count(pattern(button(focused | ControlState::disabled),
                          {0, 0, 80, 23}, steel)),
            0);
  EXPECT_TRUE(is_near(button(focused, true).at(0, 0), steel));
}

TEST(GliderLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::activated}) {
    const test::Image image = button(flat | state);
    EXPECT_FALSE(is_near(image.at(40, 0), paper));
    EXPECT_EQ(image.at(40, 11), button(state).at(40, 11));
  }
}

TEST(GliderLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the color a label is written in, the application's color
  //   being the text's: at rest, under the mouse, on, pressed and disabled; and
  //   one without a color of the application, as that of a check box, in the
  //   same states.
  // Success criteria: once, black in every state, also on what is on; when
  //   disabled gray, with a white copy a pixel below and to the right of it; it
  //   does not move while the button is pressed.
  // Why it matters: the original's disabled labels look engraved by the copy.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = gliderlook::glider_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    gliderlook::create_glider_look()->draw_label(
        context, "Look", area, palette.get(ColorRole::control_background),
        flags | ControlState::is_control,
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
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::activated),
        ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::disabled),
        ControlStateFlags(ControlState::activated) | ControlState::disabled,
        ControlStateFlags(ControlState::flat),
        ControlStateFlags(ControlState::flat) | ControlState::disabled}) {
    for (const bool is_button : {false, true}) {
      const std::vector<Written> rest = label({}, is_button);
      const std::vector<Written> once = label(flags, is_button);
      ASSERT_EQ(rest.size(), 1U);
      const bool disabled = flags.has(ControlState::disabled);
      ASSERT_EQ(once.size(), disabled ? 2U : 1U);
      EXPECT_TRUE(is_near(once.back().color, disabled ? gray : black));
      EXPECT_EQ(once.back().origin, rest.front().origin);
      if (disabled) {
        EXPECT_TRUE(is_near(once.front().color, white));
        EXPECT_EQ(once.front().origin.x, rest.front().origin.x + 1);
        EXPECT_EQ(once.front().origin.y, rest.front().origin.y + 1);
      }
    }
  }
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

TEST(GliderLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 16 x 16 off, on, in
  //   between, under the mouse and disabled.
  // Success criteria: as measured: a sunken white square of 14 x 14 with a tick
  //   or a bar, and a disk of 13 x 13 with a dot, black or, disabled, gray; the
  //   mouse changes only the lines.
  // Why it matters: the mark is all that is on.
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(mark(false, on), {1, 1, 15, 15}),
            "lllllllllllllW\n"
            "ldddddddddddlW\n"
            "ldWWWWWWWWWWlW\n"
            "ldWWWWWWWW#WlW\n"
            "ldWWWWWWW##WlW\n"
            "ldWWWWWW###WlW\n"
            "ldW#WWW###WWlW\n"
            "ldW##W###WWWlW\n"
            "ldW#####WWWWlW\n"
            "ldWW###WWWWWlW\n"
            "ldWWW#WWWWWWlW\n"
            "ldWWWWWWWWWWlW\n"
            "lllllllllllllW\n"
            "WWWWWWWWWWWWWW\n");
  EXPECT_EQ(picture(mark(false, on | ControlState::disabled), {1, 7, 15, 8}),
            "ldWgWWWgggWWlW\n");
  EXPECT_EQ(picture(mark(false, {}), {1, 7, 15, 8}), "ldWWWWWWWWWWlW\n");
  EXPECT_EQ(picture(mark(false, ControlState::hover), {1, 7, 15, 8}),
            "LDWWWWWWWWWWLW\n");
  EXPECT_EQ(
      picture(mark(false, ControlState::partially_activated), {1, 6, 15, 10}),
      "ldWWWWWWWWWWlW\n"
      "ldW########WlW\n"
      "ldW########WlW\n"
      "ldWWWWWWWWWWlW\n");
  EXPECT_EQ(picture(mark(true, on), {1, 1, 14, 14}),
            "....lllll....\n"
            "...ldddddl...\n"
            "..ldWWWWWlW..\n"
            ".ldWWWWWWWlW.\n"
            "ldWWW###WWWlW\n"
            "ldWW#####WWlW\n"
            "ldWW#####WWlW\n"
            "ldWW#####WWlW\n"
            "ldWWW###WWWlW\n"
            ".ldWWWWWWWlW.\n"
            "..WlWWWWWlW..\n"
            "...WlllllW...\n"
            "....WWWWW....\n");
  EXPECT_EQ(picture(mark(true, {}), {1, 7, 14, 8}), "ldWWWWWWWWWlW\n");
  EXPECT_EQ(picture(mark(true, on | ControlState::disabled), {1, 7, 14, 8}),
            "ldWWgggggWWlW\n");
  EXPECT_EQ(
      picture(mark(true, ControlState::partially_activated), {1, 6, 14, 7}),
      "ldW#######WlW\n");
  EXPECT_TRUE(is_near(mark(false, {}, true).at(7, 7), rgb(0x262626)));
  EXPECT_TRUE(is_near(mark(false, on, true).at(6, 10), rgb(0xE6E6E6)));
}

TEST(GliderLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels of its room differ clearly.
  // Why it matters: NewGUI draws the label without the look; without a
  //   line around the sign one would not find the focus.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < 16 * 16; i++) {
          const int step = std::abs(with.at(i % 16, i / 16).g -
                                    without.at(i % 16, i / 16).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(GliderLookTest, DrawsTheIconOfAToolButton) {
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

TEST(GliderLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 38 x 19, off, on, with the focus and on but
  //   disabled.
  // Success criteria: a handle, off at the left end of a lane, on at the right
  //   end of a blue one; no blue when disabled; a blue line for the focus.
  // Why it matters: NewGUI has this control and GNOME 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(38, 19,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  const std::string handle = "lW" + std::string(13, '.') + "ld";
  EXPECT_EQ(picture(toggle({}), {0, 9, 38, 10}),
            "ld" + handle + std::string(17, 'q') + "lW\n");
  EXPECT_EQ(picture(toggle(on), {0, 9, 38, 10}),
            "ld" + std::string(17, 'a') + handle + "lW\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {0, 9, 38, 10}),
            "ld" + std::string(17, '.') + handle + "lW\n");
  EXPECT_TRUE(is_near(toggle(ControlState::focused).at(2, 2), steel));
}

TEST(GliderLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 140 x 20 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: as measured, a sunken lane in the color of windows, and
  //   in it a raised bar up to the place given, whose surface gets darker
  //   downwards.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0x7590AE);
  EXPECT_EQ(picture(image, {0, 0, 6, 5}),
            "llllll\nlddddd\nldbbbb\nldbeee\nldbeaa\n");
  EXPECT_EQ(picture(image, {50, 9, 60, 10}), "aaaabc....\n");
  expect_column(
      image, 30, 0,
      {0xD1CFC8, 0xA39E90, 0x73879D, 0x96ADC8, 0x7B95B3, 0x7A94B2, 0x7993B1,
       0x7893B0, 0x7792AF, 0x7691AF, 0x7590AE, 0x738FAD, 0x728EAC, 0x718DAB,
       0x708CAA, 0x6F8BA9, 0x73879D, 0x506072, 0xD1CFC8, 0xFFFFFF});
  EXPECT_EQ(picture(progress(140, 0x7590AE), {134, 15, 140, 20}),
            "aabclW\nbbbclW\ncccclW\nlllllW\nWWWWWW\n");
  EXPECT_EQ(picture(progress(0, 0x7590AE), {0, 9, 5, 10}), "ld...\n");
  EXPECT_TRUE(is_near(progress(140, 0x4E9A06).at(70, 9), rgb(0x4E9A06), 5));
}

TEST(GliderLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, with the
  //   focus and disabled, in both directions.
  // Success criteria: as measured, a sunken lane of 19 whatever NewGUI gives,
  //   and in it a thumb of 31 x 15 at a font of 12 with three dimples; the lane
  //   is filled up to the thumb if the application gives a second color, from
  //   below when upright.
  // Why it matters: the thumb is what one takes.
  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(
        level ? 100 : 30, level ? 30 : 100,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& /*rect*/) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(
              context,
              level ? gfx::Rect{15, 12, 85, 19} : gfx::Rect{12, 15, 19, 85}, {},
              filled ? color(0x00FF00) : bar, bar, 0.4F, {}, orientation);
        });
  };
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  EXPECT_EQ(column(slider(across, false), 50, 5, 26),
            ".ld" + std::string(15, 'q') + "lW.");
  EXPECT_EQ(picture(slider(upright, false), {5, 50, 26, 51}),
            ".ld" + std::string(15, 'q') + "lW.\n");
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0xF0 && there.r < 0x10 && there.b < 0x10;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 15)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 15)));
  EXPECT_TRUE(is_green(slider(upright, true).at(15, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(15, 40)));

  const auto look = gliderlook::create_glider_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  EXPECT_EQ(look->slider_thumb_size(system, across),
            (gfx::Size{std::round(31 * factor), std::round(15 * factor)}));
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{std::round(15 * factor), std::round(31 * factor)}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == across;
    return drawn(level ? 31 : 15, level ? 15 : 31,
                 [&](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  if (factor == 1) {
    // from one end of the view to the other
    EXPECT_EQ(picture(slider(across, false), {0, 15, 3, 16}), "ldq\n");
    EXPECT_EQ(picture(slider(across, false), {97, 15, 100, 16}), "qlW\n");
  }
  EXPECT_EQ(picture(thumb({}, across), {0, 5, 31, 10}),
            "lW...........................ld\n"
            "lW.......ddl..ddl..ddl.......ld\n"
            "lW.......d.W..d.W..d.W.......ld\n"
            "lW.......lWW..lWW..lWW.......ld\n"
            "lW...........................ld\n");
  expect_column(thumb({}, across), 5, 0,
                {0xD1CFC8, 0xFFFFFF, 0xF2F0ED, 0xF0EFEB, 0xEFEDE9, 0xEDEBE7,
                 0xECEAE5, 0xEAE8E3, 0xE9E7E2, 0xE7E5E0, 0xE6E4DE, 0xE5E2DC,
                 0xE3E1DA, 0xD1CFC8, 0xA39E90});
  // an upright one gets darker to the right
  EXPECT_EQ(picture(thumb({}, upright), {0, 9, 15, 12}),
            "lW....ddl....ld\nlW....d.W....ld\nlW....lWW....ld\n");
  EXPECT_TRUE(is_near(thumb({}, upright).at(2, 4), rgb(0xF2F0ED)));
  EXPECT_TRUE(is_near(thumb({}, upright).at(12, 4), rgb(0xE3E1DA)));
  expect_column(thumb(ControlState::hover, across), 5, 0,
                {0xD6D2C8, 0xFFFFFF, 0xF9F8F6, 0xF8F7F4, 0xF6F5F2, 0xF5F4F0,
                 0xF4F2EE, 0xF2F0EC, 0xF1EFE9, 0xF0EDE7, 0xEEECE5, 0xEDEAE3,
                 0xEBE9E1, 0xD6D2C8, 0xADA591});
  EXPECT_EQ(thumb(ControlState::disabled, across).at(5, 7),
            thumb({}, across).at(5, 7));
  EXPECT_TRUE(is_near(thumb(ControlState::focused, across).at(0, 0), steel));
}

TEST(GliderLookTest, TabsStandInARow) {
  // What is tested: a tab of 60 x 27 above its page and of 40 x 40 at the other
  //   sides, chosen, with the focus and not chosen, in the bar the look draws.
  // Success criteria: as measured, the chosen tab stands two pixels over the
  //   others, has the color of its page and is open towards it; the others are
  //   darker, and the two lines of the page go on below them; the focus is a
  //   blue line within the tab.
  // Why it matters: the chosen tab says which page one sees.
  const auto tab = [](look::Border side, bool selected,
                      ControlStateFlags flags = {}) {
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    return drawn(
        level ? 80 : 40, level ? 27 : 60,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          gfx::Rect bar = rect;
          look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                              BorderStyle::fancy, side);
          rect = level ? gfx::Rect{0, 0, 60, 27} : gfx::Rect{0, 0, 40, 40};
          if (selected) {
            look.draw_active_tab(context, rect, {}, flags, look::all_borders,
                                 side, 0, 0, 0, 1);
          } else {
            look.draw_inactive_tab(context, rect, {}, flags, look::all_borders,
                                   side, 1, 0, 0, 1);
          }
        });
  };
  const auto above = look::Border::top;
  const test::Image chosen = tab(above, true);
  EXPECT_EQ(picture(chosen, {0, 0, 4, 3}), "llll\nlWWW\nlW..\n");
  EXPECT_EQ(picture(chosen, {56, 0, 60, 3}), "llld\nWWld\n..ld\n");
  EXPECT_EQ(picture(chosen, {56, 24, 62, 27}), "..ld..\n..ldll\n..ldWW\n");
  const test::Image other = tab(above, false);
  EXPECT_EQ(column(other, 30, 0, 27), "..mw" + std::string(21, 'q') + "lW");
  EXPECT_EQ(column(other, 70, 0, 27), std::string(25, '.') + "lW");
  EXPECT_EQ(picture(other, {0, 10, 60, 11}),
            "mw" + std::string(56, 'q') + "mn\n");
  const test::Image focused = tab(above, true, ControlState::focused);
  EXPECT_EQ(picture(focused, {3, 3, 6, 6}), "...\n.aa\n.a.\n");
  EXPECT_EQ(picture(focused, {54, 21, 57, 24}), ".a.\naa.\n...\n");
  EXPECT_EQ(column(tab(look::Border::bottom, false), 30, 0, 27),
            "ld" + std::string(21, 'q') + "mn..");
  EXPECT_EQ(column(tab(look::Border::bottom, true), 30, 0, 27),
            std::string(25, '.') + "ld");
  EXPECT_EQ(picture(tab(look::Border::left, false), {0, 20, 40, 21}),
            "..mw" + std::string(34, 'q') + "lW\n");
  EXPECT_EQ(picture(tab(look::Border::left, true), {0, 20, 40, 21}),
            "lW" + std::string(38, '.') + "\n");
  EXPECT_EQ(picture(tab(look::Border::right, false), {0, 20, 40, 21}),
            "ld" + std::string(34, 'q') + "mn..\n");
}

TEST(GliderLookTest, FramesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's, and the color the look names for what stands on it.
  // Success criteria: as measured, two lines around the color of windows, but
  // none
  //   above; the color named is that one.
  // Why it matters: a second line below the bar would cut the chosen tab from
  //   its page.
  gfx::Rect inside{};
  const test::Image page =
      drawn(250, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_tab_content_frame(
                  context, rect, {},
                  look::all_borders & ~look::BorderFlags(look::Border::top));
              inside = rect;
            });
  EXPECT_EQ(picture(page, {246, 37, 250, 40}), "..ld\nllld\ndddd\n");
  EXPECT_EQ(picture(page, {0, 1, 4, 3}), "lW..\nlW..\n");
  EXPECT_EQ(inside, (gfx::Rect{2, 0, 248, 38}));
  EXPECT_EQ(gliderlook::create_glider_look()->tab_background(
                gliderlook::glider_palette(false)),
            color(0xEAE8E3));
}

TEST(GliderLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 19 and one of 19 x 100 at rest and
  //   with nothing to scroll, with its buttons at rest, under the mouse and
  //   pressed, and the handle under the mouse.
  // Success criteria: as measured, a sunken lane, and in it raised buttons and
  // a
  //   handle, which are lighter under the mouse; pressing changes no more; with
  //   nothing to scroll the handle takes all the room.
  // Why it matters: the handle shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 19 : 100, upright ? 100 : 19,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(
              context, rect, {},
              flags.has(ControlState::disabled) ? flags : ControlStateFlags{},
              orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 18, 18}, {}, {}, flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 82, 18, 99} : gfx::Rect{82, 1, 99, 18}, {},
              {}, flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, false);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 18, 63} : gfx::Rect{30, 1, 63, 18};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image tall = bar(upright, {});
  EXPECT_EQ(picture(tall, {0, 0, 19, 18}),
            "llllllllllllllllllW\n"
            "lddddddddddddddddlW\n"
            "ldlllllllllllllldlW\n"
            "ldlWWWWWWWWWWWWldlW\n"
            "ldlW...........ldlW\n"
            "ldlW...........ldlW\n"
            "ldlW...........ldlW\n"
            "ldlW...........ldlW\n"
            "ldlW.....#.....ldlW\n"
            "ldlW....###....ldlW\n"
            "ldlW...#####...ldlW\n"
            "ldlW..#######..ldlW\n"
            "ldlW...........ldlW\n"
            "ldlW...........ldlW\n"
            "ldlW...........ldlW\n"
            "ldlllllllllllllldlW\n"
            "lddddddddddddddddlW\n"
            "ldqqqqqqqqqqqqqqqlW\n");
  EXPECT_EQ(picture(tall, {0, 89, 19, 93}),
            "ldlW..#######..ldlW\n"
            "ldlW...#####...ldlW\n"
            "ldlW....###....ldlW\n"
            "ldlW.....#.....ldlW\n");
  EXPECT_EQ(picture(tall, {0, 40, 19, 44}),
            "ldlW....ddl....ldlW\n"
            "ldlW....d.W....ldlW\n"
            "ldlW....lWW....ldlW\n"
            "ldlW...........ldlW\n");
  // from the left to the right, as measured
  const std::vector<std::uint32_t> shades{
      0xF2F0ED, 0xF0EFEB, 0xEFEDE9, 0xEDEBE7, 0xECEAE5, 0xEAE8E3,
      0xE9E7E2, 0xE7E5E0, 0xE6E4DE, 0xE5E2DC, 0xE3E1DA};
  for (std::size_t i = 0; i < shades.size(); i++) {
    const auto x = static_cast<std::int32_t>(4 + i);
    EXPECT_TRUE(is_near(tall.at(x, 5), rgb(shades.at(i)))) << x;
    EXPECT_TRUE(is_near(tall.at(x, 35), rgb(shades.at(i)))) << x;
  }
  const test::Image level = bar(across, {});
  EXPECT_EQ(pattern(level, {4, 6, 15, 13}, black),
            ".......#...\n"
            "......##...\n"
            ".....###...\n"
            "....####...\n"
            ".....###...\n"
            "......##...\n"
            ".......#...\n");
  EXPECT_TRUE(is_near(level.at(40, 4), rgb(0xF2F0ED)));
  for (const ControlStateFlags state :
       {ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::hover) | ControlState::clicked}) {
    const test::Image hovered =
        bar(upright, state, state.has(ControlState::clicked));
    EXPECT_EQ(picture(hovered, {0, 4, 19, 5}), "ldLW...........LDlW\n");
    EXPECT_EQ(picture(hovered, {0, 35, 19, 36}), "ldLW...........LDlW\n");
    EXPECT_TRUE(is_near(hovered.at(4, 35), rgb(0xF9F8F6)));
  }
  const test::Image nothing = bar(upright, ControlState::disabled);
  EXPECT_EQ(column(nothing, 4, 14, 20), ".ldlW.");
  EXPECT_EQ(picture(nothing, {4, 8, 15, 9}), ".....g.....\n");
  EXPECT_EQ(picture(bar(across, ControlState::disabled), {14, 4, 20, 5}),
            ".ldlW.\n");
  EXPECT_TRUE(gliderlook::create_glider_look()->has_scroll_bar_arrows());
}

TEST(GliderLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; the marks of an
  //   item at rest, chosen and disabled, and the arrow of a submenu; the room
  //   for a shadow; the color of an open title's text; the margins of an item.
  // Success criteria: as measured, the bar and the menu are raised; the open
  //   title and the chosen item have the accent color, darker downwards, in a
  //   dark line; the mark is a check box, whose lines are blue on the chosen
  //   item; no shadow.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 1, 37, 22};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {2, 0, 6, 4}), "llll\nWccc\n.caa\n.caa\n");
  EXPECT_EQ(column(bar, 50, 0, 25), "lW" + std::string(21, '.') + "ld");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{1, 32, 105, 52};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {1, 5, 25, 25}, text, {});
        look.draw_menu_item_mark(
            context, {1, 32, 25, 52},
            context.palette.get(ColorRole::menu_selected_item_text),
            ControlState::activated);
        look.draw_menu_item_mark(context, {1, 56, 25, 76}, text,
                                 ControlState::disabled);
        gfx::Rect arrow{90, 8, 100, 24};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  EXPECT_EQ(picture(menu, {0, 0, 3, 3}), "lll\nlWW\nlW.\n");
  EXPECT_EQ(picture(menu, {103, 93, 106, 96}), ".ld\nlld\nddd\n");
  expect_column(
      menu, 60, 32,
      {0x506072, 0x7C97B4, 0x7B96B3, 0x7A95B3, 0x7994B2, 0x7993B1, 0x7893B0,
       0x7792B0, 0x7691AF, 0x7590AE, 0x748FAD, 0x738EAD, 0x728EAC, 0x728DAB,
       0x718CAA, 0x708BAA, 0x6F8AA9, 0x6E8AA8, 0x6E8AA8, 0x506072});
  EXPECT_EQ(count(pattern(menu, {90, 8, 100, 24}, black)), 16);
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor == 1) {
    EXPECT_EQ(picture(menu, {7, 8, 21, 22}),
              picture(mark(false, ControlState::activated), {1, 1, 15, 15}));
    EXPECT_EQ(picture(menu, {7, 35, 21, 37}),
              "bbbbbbbbbbbbbe\nbcccccccccccbe\n");
    EXPECT_EQ(count(pattern(menu, {7, 59, 21, 73}, gray)), 24);
  }
  const auto look = gliderlook::create_glider_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(look->menu_bar_item_text_color(gliderlook::glider_palette(dark)),
              color(0xFFFFFF));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
  const look::Insets margins =
      look->menu_item_margins(text::TextSystem::get_default());
  EXPECT_EQ(margins.top, 3);
  EXPECT_EQ(margins.bottom, 2);
}

// The end of a drop-down of 25 pixels without its middle lines, as in the
// original.
const std::string drop_down_end =
    ".......................\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW........#........\n"
    "....dW.......###.......\n"
    "....dW......#####......\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW......#####......\n"
    "....dW.......###.......\n"
    "....dW........#........\n"
    "....dW.................\n"
    "....dW.................\n"
    "....dW.................\n"
    ".......................\n";

TEST(GliderLookTest, DropDownsHaveArrowsBehindALine) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 25 at rest, under
  //   the mouse, with the focus and disabled; a button of the same size with a
  //   menu, and one that is as narrow as the room for the arrow.
  // Success criteria: as measured, a button with a groove near its end and an
  //   arrow up and one down behind it, whose surface goes on from the frame
  //   into the bar without a seam; the line of the focus around all of it; the
  //   narrow one has the arrows alone.
  // Why it matters: the arrows tell it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 25,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves
                   rect = {2, 2, 78, 23};
                   look.draw_menu_field_background(context, rect, base, true,
                                                   flags);
                 });
  };
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const gfx::Rect end{55, 2, 78, 23};
  EXPECT_EQ(picture(field({}), end), drop_down_end);
  EXPECT_EQ(picture(field({}), {0, 0, 4, 3}), "llll\nlWWW\nlW..\n");
  EXPECT_EQ(picture(field({}), {76, 22, 80, 25}), "..ld\nllld\ndddd\n");
  EXPECT_EQ(picture(field(ControlState::hover), {57, 5, 62, 6}), "..DW.\n");
  expect_column(
      field({}), 30, 0,
      {0xD1CFC8, 0xFFFFFF, 0xF3F1EE, 0xF2F1ED, 0xF1F0EC, 0xF0EFEB, 0xEFEEEA,
       0xEFEDE9, 0xEEECE8, 0xEDEBE7, 0xECEAE6, 0xEBE9E5, 0xEAE8E3, 0xE9E7E2,
       0xE9E7E1, 0xE8E6E0, 0xE7E5DF, 0xE6E4DE, 0xE5E3DD, 0xE4E2DC, 0xE4E1DB,
       0xE3E0DA, 0xE2DFD9, 0xD1CFC8, 0xA39E90});
  EXPECT_EQ(count(pattern(field(ControlState::disabled), end, gray)), 18);
  const test::Image focused = field(ControlState::focused);
  EXPECT_EQ(picture(focused, {0, 0, 5, 4}), "aaaaa\nallll\nalWWW\nalW..\n");
  EXPECT_EQ(picture(focused, {75, 21, 80, 25}), "..lda\nlllda\ndddda\naaaaa\n");

  const auto with_menu = [](float width) {
    return drawn(width, 25,
                 [](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_button_frame(context, rect, base, base, {});
                   look.draw_button_with_pop_up_background(context, rect, base,
                                                           {});
                 });
  };
  EXPECT_EQ(count(pattern(with_menu(80), end, black)), 18);
  EXPECT_EQ(count(pattern(with_menu(19), {0, 0, 19, 25}, black)), 18);
}

TEST(GliderLookTest, ColorWellsHaveAnArrow) {
  // What is tested: the button of 24 x 24 that NewGUI draws beside a color
  //   (ColorWellStyle::expanded), at rest and while the picker is open.
  // Success criteria: the whole arrow in it, black on both surfaces.
  // Why it matters: NewGUI puts the arrow where a label would be; with the
  //   room left beside labels nothing of it would be seen.
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const auto well = [](ControlStateFlags flags) {
    return drawn(72, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_color_well(context, rect, {}, color(0xE88A1A),
                                        look::ColorWellStyle::expanded, flags);
                 });
  };
  const gfx::Rect button{52, 6, 68, 18};
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
    EXPECT_EQ(count(pattern(well(flags), button, black)), 16);
  }
}

TEST(GliderLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; as measured a small button each, with an arrow of
  //   5 x 3; lighter under the mouse, sunken while held; a gray arrow when
  //   disabled; nothing shows of what NewGUI has drawn below.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(gliderlook::create_glider_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    return drawn(13, 12,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  EXPECT_EQ(picture(button_of({}, up), {0, 0, 13, 12}),
            "lllllllllllld\n"
            "lWWWWWWWWWWld\n"
            "lW.........ld\n"
            "lW.........ld\n"
            "lW....#....ld\n"
            "lW...###...ld\n"
            "lW..#####..ld\n"
            "lW.........ld\n"
            "lW.........ld\n"
            "lW.........ld\n"
            "lllllllllllld\n"
            "ddddddddddddd\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), {0, 2, 13, 3}),
            "LW.........LD\n");
  const test::Image held = button_of(ControlState::activated, down);
  EXPECT_EQ(picture(held, {0, 2, 13, 7}),
            "mnqqqqqqqqqmw\n"
            "mnqqqqqqqqqmw\n"
            "mnqq#####qqmw\n"
            "mnqqq###qqqmw\n"
            "mnqqqq#qqqqmw\n");
  EXPECT_EQ(count(pattern(button_of(ControlState::disabled, down),
                          {0, 0, 13, 12}, gray)),
            9);
}

TEST(GliderLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: as measured, a sunken white field; with the focus a blue
  //   line around it, and it is smaller by that; disabled a gray one; a red
  //   line when invalid; the background named
  //   is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = gliderlook::create_glider_look();
  const look::Palette light = gliderlook::glider_palette(false);
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::focused),
        ControlStateFlags(ControlState::disabled)}) {
    const bool disabled = flags.has(ControlState::disabled);
    const test::Image image =
        drawn(80, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, flags);
              });
    const std::string inside = disabled ? "G" : "W";
    if (flags.has(ControlState::focused)) {
      EXPECT_EQ(picture(image, {0, 0, 4, 4}), "aaaa\nalll\naldd\naldW\n");
      EXPECT_EQ(picture(image, {76, 19, 80, 23}), "WlWa\nllWa\nWWWa\naaaa\n");
    } else {
      const std::string first = "lll\nldd\nld" + inside + "\n";
      const std::string last = inside + "lW\nllW\nWWW\n";
      EXPECT_EQ(picture(image, {0, 0, 3, 3}), first);
      EXPECT_EQ(picture(image, {77, 20, 80, 23}), last);
    }
    const auto background = look->text_control_background(light, {}, flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), image.at(40, 11)));
  }
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image invalid = drawn(
        80, 23,
        [](const look::ControlLook& given, look::DrawContext& context,
           gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {},
                                         ControlState::invalid);
        },
        dark);
    EXPECT_GT(invalid.at(50, 0).r, invalid.at(50, 0).b + 80);
    const look::Palette palette = gliderlook::glider_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(GliderLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: as measured, a groove around a group with room within,
  // and
  //   the frame of a text field around a list; its outer line is blue with the
  //   focus.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the blue one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_EQ(picture(group, {0, 0, 4, 3}), "dddd\ndWWW\ndW..\n");
  EXPECT_EQ(picture(group, {56, 37, 60, 40}), "..dW\ndddW\nWWWW\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "lll\nldd\nldW\n");
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "WlW\nllW\nWWW\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            "aaa\nadd\nadW\n");
  EXPECT_EQ(picture(list(ControlState::focused), {57, 37, 60, 40}),
            "Waa\naaa\naaa\n");
}

TEST(GliderLookTest, SplittersHaveDimples) {
  // What is tested: the splitter of a split view beside each other, 6 x 60,
  //   of one above each other, 60 x 6, and of one too short for them.
  // Success criteria: as measured, three dimples in its middle, each a dark and
  //   a light corner, five pixels apart; none in a short one.
  // Why it matters: they are all that shows that one can take it.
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
  const std::string empty = "......\n";
  const std::string dimple = ".ddl..\n.d.W..\n.lWW..\n";
  EXPECT_EQ(picture(splitter(6, 60), {0, 22, 6, 38}),
            empty + dimple + empty + empty + dimple + empty + empty + dimple +
                empty + empty);
  EXPECT_EQ(picture(splitter(60, 6), {22, 1, 36, 2}), ".ddl..ddl..ddl\n");
  const std::string small = picture(splitter(6, 12), {0, 0, 6, 12});
  EXPECT_EQ(std::ranges::count(small, 'd'), 0);
}

TEST(GliderLookTest, WritesEveryLabelPlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: as measured, none is bold; the titles
  //   have the color of the text on buttons; the look wants the desktop's font.
  // Why it matters: labels in other fonts would be another look's.
  const auto look = gliderlook::create_glider_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    const look::Palette palette = gliderlook::glider_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::control_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(GliderLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: as measured with the focus, the blue from edge to edge
  //   with white text; the mouse marks nothing; column titles are
  //   buttons; the arrows are hollow.
  // Why it matters: the selection is what the next command acts on.
  const auto look = gliderlook::create_glider_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = gliderlook::glider_palette(dark);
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
      for (const auto& [x, y] : {std::pair{0, 0}, std::pair{99, 20}}) {
        EXPECT_TRUE(is_near(row(selected).at(x, y), steel));
      }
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
    return drawn(80, 23,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                   given.draw_column_title_separator(
                       context, rect, {}, {}, layout::Orientation::vertical);
                 });
  };
  for (const ControlState state :
       {ControlState::is_control, ControlState::hover, ControlState::clicked}) {
    EXPECT_EQ(picture(title(state), {0, 0, 80, 23}),
              picture(button(state), {0, 0, 80, 23}));
  }
  EXPECT_EQ(look->column_title_height(10), 23);
  const auto latch = [](bool open) {
    return drawn(11, 11,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(picture(latch(true), {1, 3, 10, 8}),
            "#########\n"
            ".#WWWWW#.\n"
            "..#WWW#..\n"
            "...#W#...\n"
            "....#....\n");
  EXPECT_EQ(picture(latch(false), {3, 1, 8, 10}),
            "#....\n"
            "##...\n"
            "#W#..\n"
            "#WW#.\n"
            "#WWW#\n"
            "#WW#.\n"
            "#W#..\n"
            "##...\n"
            "#....\n");
}

TEST(GliderLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: as measured, a line of the font and 8 pixels for
  //   buttons, 10 for drop-downs and at least 8 for text fields; the marks and
  //   the switch are 16 and 38 x 19 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = gliderlook::create_glider_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 10);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(38 * factor), std::round(19 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(GliderLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = gliderlook::create_glider_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = gliderlook::glider_palette(false);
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
