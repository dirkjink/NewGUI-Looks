// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libqtcurvelook/qtcurve_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/image_registry.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <initializer_list>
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
  const look::Palette palette = qtcurvelook::qtcurve_palette(dark);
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
  draw(*qtcurvelook::create_qtcurve_look(), context, rect);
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

// The color of a window of the look.
constexpr std::uint32_t window_color = 0xD6D2D0;

struct Row {
  std::int32_t at = 0;
  std::uint32_t color = 0;
};

// Compares pixels of the column \a x.
void expect_column(const test::Image& image, std::int32_t x,
                   const std::vector<Row>& rows, int tolerance = 3) {
  for (const Row& row : rows) {
    EXPECT_TRUE(is_near(image.at(x, row.at), rgb(row.color), tolerance))
        << "column " << x << ", row " << row.at;
  }
}

// Compares pixels of the row \a y.
void expect_row(const test::Image& image, std::int32_t y,
                const std::vector<Row>& rows, int tolerance = 3) {
  for (const Row& row : rows) {
    EXPECT_TRUE(is_near(image.at(row.at, y), rgb(row.color), tolerance))
        << "row " << y << ", column " << row.at;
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

TEST(QtCurveLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_qtcurve_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "qtcurve",
  //   the name "QtCurve" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(qtcurvelook::register_qtcurve_look(registry).has_value());
  const auto again = qtcurvelook::register_qtcurve_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(qtcurvelook::qtcurve_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "qtcurve");
  EXPECT_EQ(info.display_name, "QtCurve");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(QtCurveLookTest, SuppliesTheColorsOfQtCurve) {
  // What is tested: qtcurve_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the colors KDE names in the measured system, of which
  //   the active title bar has the one of what is chosen; the look supplies
  //   the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = qtcurvelook::qtcurve_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xD6D2D0},
        Expected{.role = ColorRole::panel_text, .color = 0x221F1E},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::control_background, .color = 0xDFDCD9},
        Expected{.role = ColorRole::control_border, .color = 0xA39C99},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x43ACE8},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xD9D6D4},
        Expected{.role = ColorRole::menu_item_text, .color = 0x221F1E},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0xB8B3B0},
        Expected{.role = ColorRole::menu_selected_item_text, .color = 0x221F1E},
        Expected{.role = ColorRole::status_bar, .color = 0x43ACE8},
        Expected{.role = ColorRole::keyboard_navigation, .color = 0x2E82B1},
        Expected{.role = ColorRole::window_tab, .color = 0x43ACE8},
        Expected{.role = ColorRole::window_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0xD6D2D0},
        Expected{.role = ColorRole::link_text, .color = 0x0057AE},
        Expected{.role = ColorRole::link_visited, .color = 0x644A9B},
        Expected{.role = ColorRole::tool_tip_background, .color = 0x181513},
        Expected{.role = ColorRole::tool_tip_text, .color = 0xE7FDFF}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      qtcurvelook::create_qtcurve_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(QtCurveLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text, and on the accent the 2.5 : 1 that white has on the
  //   blue of the original; what it stands on is darker.
  // Why it matters: a role that kept its light color would be dark text on a
  //   dark window.
  const look::Palette palette = qtcurvelook::qtcurve_palette(true);
  const auto luminance = [&palette](ColorRole role) {
    const auto linear = [](float value) {
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    const gfx::Color given = palette.get(role);
    return (0.2126F * linear(given.r)) + (0.7152F * linear(given.g)) +
           (0.0722F * linear(given.b));
  };
  struct Pair {
    ColorRole text;
    ColorRole below;
    float contrast = 4.5F;
  };
  constexpr float chosen = 2.5F;
  const std::vector<Pair> pairs{
      {.text = ColorRole::panel_text, .below = ColorRole::panel_background},
      {.text = ColorRole::document_text,
       .below = ColorRole::document_background},
      {.text = ColorRole::list_item_text, .below = ColorRole::list_background},
      {.text = ColorRole::menu_item_text, .below = ColorRole::menu_background},
      {.text = ColorRole::failure, .below = ColorRole::document_background},
      {.text = ColorRole::window_inactive_text,
       .below = ColorRole::window_inactive_tab},
      {.text = ColorRole::link_text,
       .below = ColorRole::document_background,
       .contrast = 4.5F},
      {.text = ColorRole::window_text,
       .below = ColorRole::window_tab,
       .contrast = chosen},
      {.text = ColorRole::menu_selected_item_text,
       .below = ColorRole::menu_selected_background,
       .contrast = chosen},
      {.text = ColorRole::list_selected_item_text,
       .below = ColorRole::list_selected_background,
       .contrast = chosen}};
  for (const Pair& pair : pairs) {
    SCOPED_TRACE(static_cast<int>(pair.text));
    const float light = luminance(pair.text);
    const float dark = luminance(pair.below);
    EXPECT_GT(light, dark);
    EXPECT_GE((light + 0.05F) / (dark + 0.05F), pair.contrast);
  }
}

TEST(QtCurveLookTest, FollowsAnotherAccent) {
  // What is tested: qtcurve_palette() with a dark green accent, a light
  //   yellow one and an invalid one.
  // Success criteria: what is chosen, the active window and progress bars have
  //   the accent, with white text on the green and black text on the yellow;
  //   the sign of the focus turns green; the bars of a list let their text
  //   through; windows, menus and what is chosen in them keep their colors;
  //   the invalid color (a NaN) gives the look's own.
  // Why it matters: text in the color of what it stands on could not be read, a
  //   NaN would draw nothing.
  const gfx::Color accent = color(0x2A6A04);
  const look::Palette own = qtcurvelook::qtcurve_palette(false);
  const look::Palette palette = qtcurvelook::qtcurve_palette(false, accent);
  const look::Palette yellow =
      qtcurvelook::qtcurve_palette(false, color(0xF9E440));
  for (const ColorRole role : {ColorRole::list_selected_background,
                               ColorRole::window_tab, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  for (const ColorRole role :
       {ColorRole::list_selected_item_text, ColorRole::window_text}) {
    EXPECT_EQ(palette.get(role), color(0xFFFFFF)) << static_cast<int>(role);
    EXPECT_EQ(yellow.get(role), color(0x000000)) << static_cast<int>(role);
  }
  const gfx::Color focus = palette.get(ColorRole::keyboard_navigation);
  EXPECT_GT(focus.g, focus.b + 0.1F);
  EXPECT_LT(palette.get(ColorRole::control_highlight).a, 0.6F);
  EXPECT_EQ(palette.get(ColorRole::control_highlight).g, accent.g);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::menu_selected_background, ColorRole::control_border,
        ColorRole::window_inactive_tab}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(qtcurvelook::qtcurve_palette(false, broken)
                .get(ColorRole::list_selected_background),
            own.get(ColorRole::list_selected_background));
}

TEST(QtCurveLookTest, DrawsButtonsAsQtCurve) {
  // What is tested: a button of 80 x 23 in every state: rows of pixels from
  //   its upper to its lower edge, its sides and a corner.
  // Success criteria: the measured ones: a box in room for what lies around
  //   it, with a dark line, a light one inside and a gradient; the accent
  //   around it under the mouse, with the focus and when it is the default;
  //   darker and in a hollow when pressed or on; nearly the window's color when
  //   disabled.
  // Why it matters: these are the measured pixels; a change of a rule would
  //   change every control unnoticed.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::vector<Row> rows;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .rows = {{.at = 0, .color = 0xD6D2D0},
                {.at = 1, .color = 0xAAA59F},
                {.at = 2, .color = 0xFFFFFF},
                {.at = 3, .color = 0xE5E2E0},
                {.at = 8, .color = 0xE2DFDD},
                {.at = 13, .color = 0xDFDCD9},
                {.at = 20, .color = 0xDAD7D4},
                {.at = 21, .color = 0xAAA59F},
                {.at = 22, .color = 0xCAC6C5}}},
      {.name = "hover",
       .flags = ControlState::hover,
       .rows = {{.at = 0, .color = 0x7FBFE5},
                {.at = 1, .color = 0x2E82B1},
                {.at = 2, .color = 0xFFFFFF},
                {.at = 3, .color = 0xEBE9E7},
                {.at = 8, .color = 0xE8E6E4},
                {.at = 13, .color = 0xE5E2E0},
                {.at = 20, .color = 0xE0DDDB},
                {.at = 21, .color = 0x2E82B1},
                {.at = 22, .color = 0x7FBFE5}}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .rows = {{.at = 0, .color = 0xCAC6C5},
                {.at = 1, .color = 0xAAA59F},
                {.at = 2, .color = 0xC3BEB9},
                {.at = 3, .color = 0xC3BEB9},
                {.at = 8, .color = 0xC0BBB6},
                {.at = 13, .color = 0xBDB8B3},
                {.at = 20, .color = 0xB9B4AF},
                {.at = 21, .color = 0xAAA59F},
                {.at = 22, .color = 0xE1DEDD}}},
      {.name = "on",
       .flags = ControlState::activated,
       .rows = {{.at = 0, .color = 0xCAC6C5},
                {.at = 1, .color = 0xAAA59F},
                {.at = 2, .color = 0xC3BEB9},
                {.at = 3, .color = 0xC3BEB9},
                {.at = 8, .color = 0xC0BBB6},
                {.at = 13, .color = 0xBDB8B3},
                {.at = 20, .color = 0xB9B4AF},
                {.at = 21, .color = 0xAAA59F},
                {.at = 22, .color = 0xE1DEDD}}},
      {.name = "focus",
       .flags = ControlState::focused,
       .rows = {{.at = 0, .color = 0x7FBFE5},
                {.at = 1, .color = 0x2E82B1},
                {.at = 2, .color = 0xFFFFFF},
                {.at = 3, .color = 0xE5E2E0},
                {.at = 8, .color = 0xE2DFDD},
                {.at = 13, .color = 0xDFDCD9},
                {.at = 20, .color = 0xDAD7D4},
                {.at = 21, .color = 0x2E82B1},
                {.at = 22, .color = 0x7FBFE5}}},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::hover,
       .rows = {{.at = 0, .color = 0xD6D2D0},
                {.at = 1, .color = 0xA49D97},
                {.at = 2, .color = 0xF4F3F2},
                {.at = 3, .color = 0xDCD8D5},
                {.at = 8, .color = 0xD9D5D2},
                {.at = 13, .color = 0xD6D2CE},
                {.at = 20, .color = 0xD2CDC9},
                {.at = 21, .color = 0xA49D97},
                {.at = 22, .color = 0xCAC6C5}}}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    expect_column(button(check.flags), 10, check.rows, 3);
  }
  const test::Image rest = button({});
  expect_row(rest, 11,
             {{.at = 0, .color = 0xD6D2D0},
              {.at = 1, .color = 0xAAA59F},
              {.at = 2, .color = 0xFFFFFF},
              {.at = 3, .color = 0xE0DDDB},
              {.at = 77, .color = 0xE0DDDB},
              {.at = 78, .color = 0xAAA59F},
              {.at = 79, .color = 0xCAC6C5}});
  // the corner is round
  EXPECT_GT(rest.at(1, 1).g, 0xC8);
  EXPECT_GT(rest.at(78, 1).g, 0xC8);
  expect_row(button(ControlState::hover), 11,
             {{.at = 0, .color = 0x7FBFE5},
              {.at = 1, .color = 0x2E82B1},
              {.at = 2, .color = 0xFFFFFF},
              {.at = 3, .color = 0xE6E4E2},
              {.at = 78, .color = 0x2E82B1},
              {.at = 79, .color = 0x7FBFE5}});
  // the glow of the default button is fainter in the original
  expect_column(button(ControlState::default_button), 10,
                {{.at = 1, .color = 0x2E82B1},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 3, .color = 0xE5E2E0},
                 {.at = 13, .color = 0xDFDCD9},
                 {.at = 20, .color = 0xDAD7D4},
                 {.at = 21, .color = 0x2E82B1}});
}

TEST(QtCurveLookTest, DrawsButtonsInDarkColors) {
  // What is tested: the same button in the dark palette, and its colors where
  //   the label stands in every state in which that has the text's color.
  // Success criteria: the pixels measured with dark colors of KDE; light text
  //   has a contrast of 4.5 : 1.
  // Why it matters: the look calculates its shades; what fits a light gray
  //   need not fit a dark one.
  expect_column(button({}, true), 10,
                {{.at = 0, .color = 0x3C3C3C},
                 {.at = 1, .color = 0x2C2C2C},
                 {.at = 2, .color = 0x454545},
                 {.at = 3, .color = 0x3E3E3E},
                 {.at = 8, .color = 0x3D3D3D},
                 {.at = 13, .color = 0x3C3C3C},
                 {.at = 20, .color = 0x3A3A3A},
                 {.at = 21, .color = 0x2C2C2C},
                 {.at = 22, .color = 0x393939}});
  const auto luminance = [](const Rgba8& given) {
    const auto linear = [](std::uint8_t channel) {
      const float value = static_cast<float>(channel) / 255;
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    return (0.2126F * linear(given.r)) + (0.7152F * linear(given.g)) +
           (0.0722F * linear(given.b));
  };
  const float text = luminance(rgb(0xE6E6E6));
  for (const ControlStateFlags& flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::activated),
        ControlStateFlags(ControlState::default_button)}) {
    const test::Image image = button(flags, true);
    for (const std::int32_t y : {7, 11, 16}) {
      EXPECT_GE((text + 0.05F) / (luminance(image.at(40, y)) + 0.05F), 4.5F)
          << y;
    }
  }
}

TEST(QtCurveLookTest, KeepsRoomForASignOnANarrowButton) {
  // What is tested: a button of 24 x 24, as beside NewGUI's color control, and
  //   one that has the focus but is disabled.
  // Success criteria: at least half of the width is left; no blue ring around
  //   the disabled one.
  // Why it matters: a button whose room is used up shows no sign; a disabled
  //   one with the focus would seem to take keys.
  gfx::Rect room{};
  (void)drawn(24, 24,
              [&room](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_button_frame(context, rect, {}, {}, {});
                look.draw_button_background(context, rect, {}, {});
                room = rect;
              });
  EXPECT_GE(room.width(), 11);
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(40, 0),
              rgb(window_color)));
}

TEST(QtCurveLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the accent around a box
  //   under the mouse, the darker box of any button when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(window_color);
  EXPECT_TRUE(is_near(button(flat).at(40, 1), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 1),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 1), rgb(0x2E82B1)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 11), rgb(0xBEB9B4)));
}

TEST(QtCurveLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 17, off, on, between on and
  //   off, pressed, disabled and with the focus.
  // Success criteria: the measured pixels: a box or disk of 15 with the colors
  //   of a button; a dark check mark, dot or bar in it, gray when disabled;
  //   in a hollow when pressed; the accent around it with the focus.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(17, 17,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  // the signs have slanting and round edges
  constexpr int edge = 48;
  const ControlStateFlags on = ControlState::activated;
  const test::Image off = mark(false, {});
  expect_column(off, 7,
                {{.at = 0, .color = 0xD6D2D0},
                 {.at = 1, .color = 0xAAA59F},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 4, .color = 0xE4E1DE},
                 {.at = 8, .color = 0xE0DDDA},
                 {.at = 13, .color = 0xDBD8D6},
                 {.at = 15, .color = 0xAAA59F},
                 {.at = 16, .color = 0xCAC6C5}});
  expect_row(off, 8,
             {{.at = 0, .color = 0xD6D2D0},
              {.at = 1, .color = 0xAAA59F},
              {.at = 2, .color = 0xFFFFFF},
              {.at = 3, .color = 0xE0DDDA},
              {.at = 14, .color = 0xE0DDDA},
              {.at = 15, .color = 0xAAA59F},
              {.at = 16, .color = 0xCAC6C5}});
  const test::Image ticked = mark(false, on);
  expect_row(ticked, 7,
             {{.at = 1, .color = 0xAAA59F},
              {.at = 2, .color = 0xFFFFFF},
              {.at = 7, .color = 0xE1DEDB},
              {.at = 8, .color = 0x8E8A89},
              {.at = 9, .color = 0x252221},
              {.at = 11, .color = 0xE1DEDB},
              {.at = 12, .color = 0xE1DEDB},
              {.at = 15, .color = 0xAAA59F}},
             edge);
  expect_row(ticked, 10,
             {{.at = 1, .color = 0xAAA59F},
              {.at = 2, .color = 0xFFFFFF},
              {.at = 4, .color = 0xDEDBD9},
              {.at = 6, .color = 0x444140},
              {.at = 7, .color = 0x252221},
              {.at = 9, .color = 0xC8C5C3},
              {.at = 10, .color = 0xDEDBD9},
              {.at = 12, .color = 0xDEDBD9},
              {.at = 15, .color = 0xAAA59F}},
             edge);
  EXPECT_TRUE(is_near(ticked.at(7, 9), rgb(0x221F1E), 8));
  expect_column(mark(false, ControlState::clicked), 7,
                {{.at = 0, .color = 0xCAC6C5},
                 {.at = 1, .color = 0xAAA59F},
                 {.at = 2, .color = 0xC3BEB9},
                 {.at = 8, .color = 0xBEB9B4},
                 {.at = 13, .color = 0xBAB5B0},
                 {.at = 15, .color = 0xAAA59F},
                 {.at = 16, .color = 0xE1DEDD}});
  expect_column(mark(false, ControlState::disabled), 7,
                {{.at = 1, .color = 0xA49D97},
                 {.at = 2, .color = 0xF4F3F2},
                 {.at = 4, .color = 0xDAD7D3},
                 {.at = 8, .color = 0xD7D3CF},
                 {.at = 13, .color = 0xD3CECB},
                 {.at = 15, .color = 0xA49D97}});
  EXPECT_TRUE(is_near(mark(false, on | ControlState::disabled).at(7, 9),
                      rgb(0x969391), 16));
  const test::Image between = mark(false, ControlState::partially_activated);
  expect_row(between, 8,
             {{.at = 4, .color = 0xE0DDDA},
              {.at = 5, .color = 0x221F1E},
              {.at = 8, .color = 0x221F1E},
              {.at = 11, .color = 0x221F1E},
              {.at = 12, .color = 0xE0DDDA}});
  expect_column(between, 8,
                {{.at = 7, .color = 0xE1DEDB},
                 {.at = 8, .color = 0x221F1E},
                 {.at = 9, .color = 0x221F1E},
                 {.at = 10, .color = 0xDEDBD9}});
  expect_column(mark(false, ControlState::focused), 7,
                {{.at = 0, .color = 0x7FBFE5},
                 {.at = 1, .color = 0x2E82B1},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 4, .color = 0xE4E1DE},
                 {.at = 8, .color = 0xE0DDDA},
                 {.at = 15, .color = 0x2E82B1},
                 {.at = 16, .color = 0x7FBFE5}});

  const test::Image round = mark(true, {});
  expect_column(round, 8,
                {{.at = 1, .color = 0xB8B2AD},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 4, .color = 0xE4E1DE},
                 {.at = 8, .color = 0xE0DDDA},
                 {.at = 14, .color = 0xDAD7D5},
                 {.at = 15, .color = 0xB6B0AB}},
                14);
  EXPECT_TRUE(is_near(round.at(2, 2), rgb(window_color)));
  const test::Image chosen = mark(true, on);
  expect_column(chosen, 8,
                {{.at = 3, .color = 0xEAE8E5},
                 {.at = 7, .color = 0x221F1E},
                 {.at = 8, .color = 0x221F1E},
                 {.at = 9, .color = 0x221F1E},
                 {.at = 13, .color = 0xDBD8D6}},
                8);
  expect_row(chosen, 8,
             {{.at = 4, .color = 0xE0DDDA},
              {.at = 7, .color = 0x221F1E},
              {.at = 8, .color = 0x221F1E},
              {.at = 9, .color = 0x221F1E},
              {.at = 13, .color = 0xE0DDDA}},
             8);
  EXPECT_TRUE(
      is_near(mark(true, ControlState::focused).at(8, 1), rgb(0x2E82B1), 12));
}

TEST(QtCurveLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color; the same of a pressed button, and of a disabled button and a
  //   disabled check box that are on.
  // Success criteria: drawn once each; both colors as given, the measured gray
  //   when disabled, whether on or not; the text's color for the control.
  // Why it matters: the gray is how one sees that a control cannot be used;
  //   a label that ignored its color would vanish on what is chosen.
  const OneGlyphText text;
  const look::Palette palette = qtcurvelook::qtcurve_palette(false);
  const gfx::Color black = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = qtcurvelook::create_qtcurve_look();
  const auto written = [&](int way, ControlStateFlags flags,
                           const gfx::Color* ink) {
    const gfx::Rect area{0, 0, 80, 30};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    switch (way) {
      case 0:
        look->draw_label(context, "Look", area, base, flags, ink);
        break;
      case 1:
        look->draw_label(context, "Look", area, base, flags, middle, ink);
        break;
      case 2:
        look->draw_label(context, "Look", base, flags, gfx::Point{5, 20}, ink);
        break;
      default:
        look->draw_label(context, "Look", gfx::ImageHandle{}, area, base, flags,
                         middle, ink);
        break;
    }
    std::vector<Rgba8> runs;
    const gfx::DisplayListRef list = canvas.finish();
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        runs.push_back(pixel(operation.as<gfx::GlyphRunRecord>().color));
      }
    }
    return runs;
  };
  struct Case {
    const char* name;
    ControlStateFlags flags;
    const gfx::Color* ink;
    std::uint32_t expected;
  };
  const std::vector<Case> cases{
      {.name = "panel", .flags = {}, .ink = &black, .expected = 0x221F1E},
      {.name = "own color", .flags = {}, .ink = &white, .expected = 0xFFFFFF},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .ink = &black,
       .expected = 0x908D8B},
      {.name = "pressed",
       .flags = ControlState::is_control | ControlState::clicked,
       .ink = &black,
       .expected = 0x221F1E},
      {.name = "disabled and on",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = &black,
       .expected = 0x908D8B},
      {.name = "check box",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = nullptr,
       .expected = 0x908D8B},
      {.name = "control",
       .flags = ControlState::is_control,
       .ink = nullptr,
       .expected = 0x221F1E}};
  for (int way = 0; way < 4; way++) {
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << way << ' ' << check.name);
      const std::vector<Rgba8> runs = written(way, check.flags, check.ink);
      ASSERT_EQ(runs.size(), 1U);
      EXPECT_TRUE(is_near(runs[0], rgb(check.expected)));
    }
  }
}

TEST(QtCurveLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(window_color)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(QtCurveLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 40 x 15, off and on.
  // Success criteria: off, the thumb of a slider is at the left and the gray of
  //   its groove beside it; on, the thumb is at the right and the rest has the
  //   accent.
  // Why it matters: NewGUI has this control and QtCurve has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 15,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(5, 7), rgb(0xE0DDDA)));
  EXPECT_LE(off.at(30, 7).b, off.at(30, 7).r);
  EXPECT_LT(off.at(30, 7).g, 0xC8);
  const test::Image on = toggle(ControlState::activated);
  EXPECT_GT(on.at(8, 7).b, on.at(8, 7).r + 100);
  EXPECT_TRUE(is_near(on.at(35, 7), rgb(0xE0DDDA)));
}

TEST(QtCurveLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 90 x 22 filled to 36, one whose
  //   position lies beyond its end, and one in another color.
  // Success criteria: the measured pixels: a groove, and in it up to the
  //   position the accent with a light line and a gradient that is darkest in
  //   the middle; the color never leaves the bar; a green bar is green.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, const gfx::Color& bar) {
    return drawn(90, 22,
                 [&](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, bar, position);
                 });
  };
  const gfx::Color accent =
      qtcurvelook::qtcurve_palette(false).get(ColorRole::status_bar);
  const test::Image part = progress(36, accent);
  expect_column(part, 10,
                {{.at = 0, .color = 0xCAC6C5},
                 {.at = 1, .color = 0x2B94D0},
                 {.at = 2, .color = 0x50B5EF},
                 {.at = 3, .color = 0x49B0EB},
                 {.at = 7, .color = 0x44ACE8},
                 {.at = 11, .color = 0x37A2E0},
                 {.at = 15, .color = 0x3DA7E4},
                 {.at = 18, .color = 0x42ABE7},
                 {.at = 19, .color = 0x50B5EF},
                 {.at = 20, .color = 0x2B94D0},
                 {.at = 21, .color = 0xE1DEDD}},
                6);
  expect_column(part, 80,
                {{.at = 0, .color = 0xCAC6C5},
                 {.at = 1, .color = 0xA39C99},
                 {.at = 2, .color = 0xB6B0AD},
                 {.at = 7, .color = 0xBBB5B2},
                 {.at = 12, .color = 0xC0BBB8},
                 {.at = 19, .color = 0xC7C2BF},
                 {.at = 20, .color = 0xA39C99},
                 {.at = 21, .color = 0xE1DEDD}},
                4);
  expect_row(part, 11,
             {{.at = 0, .color = 0xCAC6C5},
              {.at = 1, .color = 0x2B94D0},
              {.at = 2, .color = 0x50B5EF},
              {.at = 3, .color = 0x37A2E0},
              {.at = 33, .color = 0x37A2E0},
              {.at = 34, .color = 0x50B5EF},
              {.at = 35, .color = 0x2B94D0},
              {.at = 36, .color = 0xBFBAB7},
              {.at = 40, .color = 0xBFBAB7},
              {.at = 88, .color = 0xA39C99},
              {.at = 89, .color = 0xE1DEDD}},
             4);
  expect_row(progress(1e6F, accent), 11,
             {{.at = 1, .color = 0x2B94D0},
              {.at = 2, .color = 0x50B5EF},
              {.at = 86, .color = 0x37A2E0},
              {.at = 87, .color = 0x50B5EF},
              {.at = 88, .color = 0x2B94D0},
              {.at = 89, .color = 0xE1DEDD}},
             4);
  const Rgba8 green = progress(36, color(0x4E9A06)).at(10, 11);
  EXPECT_GT(green.g, green.b + 80);
}

TEST(QtCurveLookTest, SlidersMoveAThumbOnATrack) {
  // What is tested: a slider's bar of 100 x 7 in a view of 120 x 27, with the
  //   look's color and with the accent before the value at 40 percent,
  //   horizontal and vertical, under the mouse and disabled, and its thumb of
  //   23 x 15.
  // Success criteria: the measured groove of 5 with a shadow above and a light
  //   below; up to the value, from below when vertical, the accent; a thumb of
  //   21 x 13 like a button with three lines, the accent around it under the
  //   mouse; no accent when disabled.
  // Why it matters: the thumb is the slider's value; what is around it says
  //   that the mouse can move it.
  const auto slider = [](bool horizontal, bool filled,
                         ControlStateFlags flags) {
    return drawn(
        horizontal ? 120 : 27, horizontal ? 27 : 120,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = horizontal ? layout::Orientation::horizontal
                                              : layout::Orientation::vertical;
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(context, rect.inset_by_copy(10, 10), {},
                               filled ? color(0x43ACE8) : bar, bar, 0.4F, flags,
                               orientation);
          gfx::Rect thumb =
              horizontal ? gfx::Rect{38, 6, 61, 21} : gfx::Rect{6, 58, 21, 81};
          look.draw_slider_thumb(context, thumb, {}, flags, orientation);
        });
  };
  const test::Image across = slider(true, true, {});
  // the groove lies at the rows 302 to 308 of the picture, here from 10 to 16
  expect_column(across, 80,
                {{.at = 9, .color = 0xD6D2D0},
                 {.at = 10, .color = 0xCAC6C5},
                 {.at = 11, .color = 0xA39C99},
                 {.at = 12, .color = 0xBCB6B3},
                 {.at = 13, .color = 0xC0BBB8},
                 {.at = 14, .color = 0xC5C0BD},
                 {.at = 15, .color = 0xA39C99},
                 {.at = 16, .color = 0xE1DEDD},
                 {.at = 17, .color = 0xD6D2D0}},
                4);
  expect_column(across, 25,
                {{.at = 9, .color = 0xD6D2D0},
                 {.at = 11, .color = 0x2E82B1},
                 {.at = 12, .color = 0x4BB1EB},
                 {.at = 13, .color = 0x43ABE7},
                 {.at = 14, .color = 0x3CA6E2},
                 {.at = 15, .color = 0x2E82B1},
                 {.at = 16, .color = 0xE1DEDD},
                 {.at = 17, .color = 0xD6D2D0}},
                6);
  expect_column(across, 45,
                {{.at = 6, .color = 0xD6D2D0},
                 {.at = 7, .color = 0xAAA59F},
                 {.at = 8, .color = 0xFFFFFF},
                 {.at = 9, .color = 0xE4E1DF},
                 {.at = 13, .color = 0xE0DDDA},
                 {.at = 18, .color = 0xDBD8D5},
                 {.at = 19, .color = 0xAAA59F},
                 {.at = 20, .color = 0xCAC6C5}});
  expect_row(across, 13,
             {{.at = 39, .color = 0xAAA59F},
              {.at = 40, .color = 0xFFFFFF},
              {.at = 41, .color = 0xE0DDDA},
              {.at = 45, .color = 0xE0DDDA},
              {.at = 46, .color = 0xAAA59F},
              {.at = 49, .color = 0xAAA59F},
              {.at = 52, .color = 0xAAA59F},
              {.at = 53, .color = 0xE0DDDA},
              {.at = 58, .color = 0xE0DDDA},
              {.at = 59, .color = 0xAAA59F}});
  expect_column(slider(true, true, ControlState::hover), 45,
                {{.at = 6, .color = 0x7FBFE5},
                 {.at = 7, .color = 0x2D88BB},
                 {.at = 8, .color = 0xFFFFFF},
                 {.at = 9, .color = 0xEAE8E6},
                 {.at = 13, .color = 0xE6E3E1},
                 {.at = 18, .color = 0xE1DEDC},
                 {.at = 19, .color = 0x2D88BB},
                 {.at = 20, .color = 0x7FBFE5}});
  const test::Image plain = slider(true, false, {});
  EXPECT_LE(plain.at(25, 13).b, plain.at(25, 13).r);
  const test::Image upright = slider(false, true, {});
  EXPECT_GT(upright.at(13, 100).b, upright.at(13, 100).r + 100);
  EXPECT_LE(upright.at(13, 40).b, upright.at(13, 40).r);
  const test::Image disabled = slider(true, true, ControlState::disabled);
  expect_column(disabled, 25,
                {{.at = 10, .color = 0xCAC6C5},
                 {.at = 11, .color = 0xA39C99},
                 {.at = 12, .color = 0xCFCBC9},
                 {.at = 13, .color = 0xD5D1CF},
                 {.at = 14, .color = 0xDAD7D5},
                 {.at = 15, .color = 0xA39C99},
                 {.at = 16, .color = 0xE1DEDD}},
                4);

  const auto look = qtcurvelook::create_qtcurve_look();
  const text::TextSystem& text = text::TextSystem::get_default();
  EXPECT_EQ(look->slider_thumb_size(text, layout::Orientation::horizontal),
            (gfx::Size{23, 15}));
  EXPECT_EQ(look->slider_thumb_size(text, layout::Orientation::vertical),
            (gfx::Size{15, 23}));
}

TEST(QtCurveLookTest, PutsTheMarksOfASliderBesideItsThumb) {
  // What is tested: the marks of a slider's bar of 101 x 7, eleven above and
  //   below, and a million of them.
  // Success criteria: 3 long in the color of lines, right outside the room of
  //   the thumb, the first at the left end and the last at the right one; the
  //   drawing ends however many an application asks for.
  // Why it matters: the marks are the scale; one for each of a million would
  //   hang the application.
  const auto marks = [](std::int32_t count) {
    return drawn(101, 30,
                 [count](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   // the bar with the 6 pixels NewGUI adds
                   gfx::Rect around{0, 5, 101, 24};
                   look.draw_slider_hash_marks(context, around, {}, count,
                                               HashMarkLocation::both, {},
                                               layout::Orientation::horizontal);
                   rect = around;
                 });
  };
  const test::Image few = marks(11);
  // the thumb lies from 7 to 22
  for (const std::int32_t y : {4, 6, 22, 24}) {
    expect_row(few, y,
               {{.at = 0, .color = 0xA39C99},
                {.at = 1, .color = window_color},
                {.at = 10, .color = 0xA39C99},
                {.at = 99, .color = window_color},
                {.at = 100, .color = 0xA39C99}});
  }
  for (const std::int32_t y : {3, 7, 21, 25}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(window_color))) << y;
  }
  EXPECT_TRUE(is_near(marks(1000000).at(0, 23), rgb(0xA39C99)));
}

TEST(QtCurveLookTest, PutsTheFocusAroundATab) {
  // What is tested: the selected tab of 60 x 23 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ by a blue edge of 2 at the three sides of
  //   the tab that are not at the page.
  // Why it matters: a line at the page would cut the tab off from it.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const std::int32_t width = level ? 60 : 23;
    const std::int32_t height = level ? 23 : 60;
    const auto tab = [=](ControlStateFlags flags) {
      return drawn(static_cast<float>(width), static_cast<float>(height),
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_active_tab(context, rect, {}, flags,
                                          look::all_borders, side, 0, 0, 0, 1);
                   });
    };
    // the distance from the page's side
    const auto from_page = [=](std::int32_t x, std::int32_t y) {
      switch (side) {
        case look::Border::top:
          return height - 1 - y;
        case look::Border::bottom:
          return y;
        case look::Border::left:
          return width - 1 - x;
        case look::Border::right:
          return x;
      }
      return 0;
    };
    const test::Image rest = tab({});
    const test::Image focused = tab(ControlState::focused);
    int blue = 0;
    for (std::int32_t y = 0; y < height; ++y) {
      for (std::int32_t x = 0; x < width; ++x) {
        if (focused.at(x, y).b > focused.at(x, y).r + 40) {
          ++blue;
          EXPECT_GE(from_page(x, y), 1) << x << ' ' << y;
        }
        EXPECT_LE(rest.at(x, y).b, rest.at(x, y).r) << x << ' ' << y;
      }
    }
    // twice 60 and four times 20, but for the corners
    EXPECT_GT(blue, 160);
    EXPECT_LT(blue, 210);
  }
}

TEST(QtCurveLookTest, FillsTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 23 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the measured ones: the selected one begins at the bar's
  //   edge, is lighter and goes on into the page; the other one begins 2 later
  //   and ends at the page's line. They get darker downwards or to the right,
  //   at each side of the page.
  // Why it matters: tabs can be at any side of their page; the tab without a
  //   line below is the one whose page one sees.
  struct Case {
    look::Border side;
    // from the bar's upper or left edge
    std::vector<Row> selected;
    std::vector<Row> behind;
  };
  const std::vector<Case> cases{{.side = look::Border::top,
                                 .selected = {{.at = 0, .color = 0xA39C99},
                                              {.at = 1, .color = 0xF5F4F3},
                                              {.at = 2, .color = 0xDCD9D8},
                                              {.at = 8, .color = 0xDAD7D5},
                                              {.at = 15, .color = 0xD8D5D3},
                                              {.at = 20, .color = 0xD7D3D0},
                                              {.at = 21, .color = 0xD6D2D0},
                                              {.at = 22, .color = 0xD6D2D0}},
                                 .behind = {{.at = 0, .color = 0xD6D2D0},
                                            {.at = 1, .color = 0xD6D2D0},
                                            {.at = 2, .color = 0xA39C99},
                                            {.at = 3, .color = 0xC8C3C0},
                                            {.at = 9, .color = 0xC5C0BD},
                                            {.at = 16, .color = 0xC2BDBA},
                                            {.at = 20, .color = 0xC1BCB9},
                                            {.at = 21, .color = 0xA39C99},
                                            {.at = 22, .color = 0xF5F4F3}}},
                                {.side = look::Border::bottom,
                                 .selected = {{.at = 0, .color = 0xD6D2D0},
                                              {.at = 1, .color = 0xD6D1CF},
                                              {.at = 2, .color = 0xD5D1D0},
                                              {.at = 16, .color = 0xCFCBC9},
                                              {.at = 18, .color = 0xCECAC7},
                                              {.at = 20, .color = 0xCDC9C7},
                                              {.at = 21, .color = 0xF5F4F3},
                                              {.at = 22, .color = 0xA39C99}},
                                 .behind = {{.at = 0, .color = 0xF5F4F3},
                                            {.at = 1, .color = 0xA39C99},
                                            {.at = 2, .color = 0xC1BCB9},
                                            {.at = 7, .color = 0xBEB9B6},
                                            {.at = 15, .color = 0xBBB6B3},
                                            {.at = 19, .color = 0xB9B4B1},
                                            {.at = 20, .color = 0xA39C99},
                                            {.at = 21, .color = 0xD6D2D0},
                                            {.at = 22, .color = 0xD6D2D0}}},
                                {.side = look::Border::left,
                                 .selected = {{.at = 0, .color = 0xA39C99},
                                              {.at = 1, .color = 0xF5F4F3},
                                              {.at = 2, .color = 0xDCD9D8},
                                              {.at = 8, .color = 0xDAD7D5},
                                              {.at = 15, .color = 0xD8D5D3},
                                              {.at = 20, .color = 0xD7D3D0},
                                              {.at = 21, .color = 0xD6D2D0},
                                              {.at = 22, .color = 0xD6D2D0}},
                                 .behind = {{.at = 0, .color = window_color},
                                            {.at = 2, .color = 0xA39C99},
                                            {.at = 3, .color = 0xC8C3C0},
                                            {.at = 20, .color = 0xC1BCB9},
                                            {.at = 21, .color = 0xA39C99},
                                            {.at = 22, .color = 0xF5F4F3}}},
                                // not measured: as below the page
                                {.side = look::Border::right,
                                 .selected = {{.at = 0, .color = 0xD6D2D0},
                                              {.at = 1, .color = 0xD6D1CF},
                                              {.at = 2, .color = 0xD5D1D0},
                                              {.at = 20, .color = 0xCDC9C7},
                                              {.at = 21, .color = 0xF5F4F3},
                                              {.at = 22, .color = 0xA39C99}},
                                 .behind = {{.at = 0, .color = 0xF5F4F3},
                                            {.at = 1, .color = 0xA39C99},
                                            {.at = 2, .color = 0xC1BCB9},
                                            {.at = 19, .color = 0xB9B4B1},
                                            {.at = 20, .color = 0xA39C99},
                                            {.at = 21, .color = 0xD6D2D0},
                                            {.at = 22, .color = 0xD6D2D0}}}};
  for (const Case& check : cases) {
    SCOPED_TRACE(static_cast<int>(check.side));
    const look::Border side = check.side;
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const auto tab = [side, level](bool selected) {
      return drawn(
          level ? 40 : 23, level ? 23 : 40,
          [=](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
            gfx::Rect bar = rect;
            look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                                BorderStyle::fancy, side);
            if (selected) {
              look.draw_active_tab(context, rect, {}, {}, look::all_borders,
                                   side, 1, 1, 0, 2);
            } else {
              look.draw_inactive_tab(context, rect, {}, {}, look::all_borders,
                                     side, 0, 1, 0, 2);
            }
          });
    };
    constexpr int tolerance = 4;
    if (level) {
      expect_column(tab(true), 20, check.selected, tolerance);
      expect_column(tab(false), 20, check.behind, tolerance);
    } else {
      expect_row(tab(true), 20, check.selected, tolerance);
      expect_row(tab(false), 20, check.behind, tolerance);
    }
  }
}

TEST(QtCurveLookTest, LaysTheThumbOverAGroove) {
  // What is tested: a scroll bar of 15 x 150 and one of 150 x 15 with a thumb
  //   from 45 to 77, at rest, under the mouse and with nothing to scroll.
  // Success criteria: the measured ones: a groove of 5 in the middle, which
  //   ends before the arrows; the thumb goes from side to side, with three
  //   lines, and has the accent around it under the mouse; with nothing to
  //   scroll it fills the whole length.
  // Why it matters: the length of the thumb says how much there is to see.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 15 : 150, upright ? 150 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          if (!flags.has(ControlState::disabled)) {
            // NewGUI leaves a pixel at each side
            gfx::Rect thumb =
                upright ? gfx::Rect{1, 45, 14, 77} : gfx::Rect{45, 1, 77, 14};
            look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                       look::KnobStyle::none);
          }
        });
  };
  constexpr int tolerance = 4;
  const test::Image upright = bar(true, {});
  const test::Image across = bar(false, {});
  // \a rows across the bar, at \a along it
  const auto expect_across = [&](std::int32_t along,
                                 const std::vector<Row>& rows) {
    expect_row(upright, along, rows, tolerance);
    expect_column(across, along, rows, tolerance);
  };
  expect_across(36, {{.at = 0, .color = 0xD6D2D0},
                     {.at = 3, .color = 0xD6D2D0},
                     {.at = 4, .color = 0xCAC6C5},
                     {.at = 5, .color = 0xA39C99},
                     {.at = 6, .color = 0xBCB6B3},
                     {.at = 7, .color = 0xC0BBB8},
                     {.at = 8, .color = 0xC5C0BD},
                     {.at = 9, .color = 0xA39C99},
                     {.at = 10, .color = 0xE1DEDD},
                     {.at = 11, .color = 0xD6D2D0},
                     {.at = 14, .color = 0xD6D2D0}});
  expect_across(51, {{.at = 0, .color = 0xAAA59F},
                     {.at = 1, .color = 0xFFFFFF},
                     {.at = 2, .color = 0xE5E2DF},
                     {.at = 7, .color = 0xE0DDDA},
                     {.at = 13, .color = 0xDAD7D5},
                     {.at = 14, .color = 0xAAA59F}});
  expect_across(7, {{.at = 7, .color = window_color}});
  int lines = 0;
  for (std::int32_t y = 47; y < 75; y++) {
    lines += is_near(upright.at(7, y), rgb(0xAAA59F)) ? 1 : 0;
  }
  EXPECT_EQ(lines, 3);
  for (const ControlState held : {ControlState::hover, ControlState::clicked}) {
    expect_row(bar(true, held), 51,
               {{.at = 0, .color = 0x2D88BB},
                {.at = 1, .color = 0xFFFFFF},
                {.at = 2, .color = 0xEBE8E6},
                {.at = 7, .color = 0xE6E3E1},
                {.at = 13, .color = 0xE0DEDC},
                {.at = 14, .color = 0x2D88BB}},
               tolerance);
  }
  const test::Image full = bar(true, ControlState::disabled);
  for (const std::int32_t y : {25, 60, 120}) {
    expect_row(full, y,
               {{.at = 0, .color = 0xA39C99},
                {.at = 1, .color = 0xF5F4F3},
                {.at = 2, .color = 0xDBD8D6},
                {.at = 7, .color = 0xD7D3D1},
                {.at = 13, .color = 0xD2CDCB},
                {.at = 14, .color = 0xA39C99}},
               tolerance);
  }
  EXPECT_TRUE(qtcurvelook::create_qtcurve_look()->has_scroll_bar_arrows());
}

// Whether the pixels of \a image from \a left and \a top on that have \a color
// are those with a # in \a rows.
void expect_sign(const test::Image& image, std::int32_t left, std::int32_t top,
                 const std::vector<std::string>& rows, std::uint32_t color) {
  std::int32_t y = top;
  for (const std::string& row : rows) {
    std::string found;
    for (std::int32_t x = left; found.size() < row.size(); x++) {
      found += is_near(image.at(x, y), rgb(color)) ? '#' : '.';
    }
    EXPECT_EQ(found, row) << "row " << y;
    y++;
  }
}

// The arrow, as it was measured pointing down and up.
const std::vector<std::string>& arrow_down() {
  static const std::vector<std::string> rows{"##...##", "###.###", ".#####.",
                                             "..###..", "...#..."};
  return rows;
}

const std::vector<std::string>& arrow_up() {
  static const std::vector<std::string> rows{"...#...", "..###..", ".#####.",
                                             "###.###", "##...##"};
  return rows;
}

TEST(QtCurveLookTest, PointsTheArrowsOfAScrollBar) {
  // What is tested: the button at the end of a scroll bar, 13 x 13 inside the
  //   bar's line, in every direction, at rest, under the mouse, pressed and
  //   disabled.
  // Success criteria: no box; the measured arrow of 7 x 5, turned for a level
  //   bar; the accent under the mouse and when pressed; gray when disabled.
  // Why it matters: it says where a click scrolls, and that it does.
  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    const bool upright =
        direction == Direction::up || direction == Direction::down;
    return drawn(15, 15,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect.inset_by_copy(1, 1), {}, {}, flags,
                       direction,
                       upright ? layout::Orientation::vertical
                               : layout::Orientation::horizontal,
                       down);
                 });
  };
  constexpr std::uint32_t text = 0x221F1E;
  constexpr std::uint32_t accent = 0x2B94D0;
  expect_sign(end(Direction::up, {}, false), 4, 5, arrow_up(), text);
  expect_sign(end(Direction::down, {}, false), 4, 5, arrow_down(), text);
  expect_sign(end(Direction::right, {}, false), 5, 4,
              {"##...", "###..", ".###.", "..###", ".###.", "###..", "##..."},
              text);
  expect_sign(end(Direction::left, {}, false), 5, 4,
              {"...##", "..###", ".###.", "###..", ".###.", "..###", "...##"},
              text);
  expect_sign(end(Direction::up, ControlState::hover, false), 4, 5, arrow_up(),
              accent);
  const test::Image pressed = end(Direction::up, {}, true);
  expect_sign(pressed, 4, 5, arrow_up(), accent);
  EXPECT_TRUE(is_near(pressed.at(1, 1), rgb(window_color)));
  expect_sign(end(Direction::down, ControlState::disabled, true), 4, 5,
              arrow_down(), 0x908D8B);
}

// Where the pixels of an image are that differ from the window.
struct Balance {
  int count = 0;
  int right = 0;  // how many more right of the middle than left of it
  int below = 0;  // how many more below the middle than above it
};

Balance balance_of(const test::Image& image, std::int32_t width,
                   std::int32_t height) {
  const auto side = [](std::int32_t at, std::int32_t size) {
    const std::int32_t middle = size / 2;
    return static_cast<int>(at > middle) - static_cast<int>(at < middle);
  };
  Balance balance;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      if (!is_near(image.at(x, y), rgb(window_color))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

TEST(QtCurveLookTest, PointsTrianglesWhereAsked) {
  // What is tested: draw_arrow_shape() in all eight directions in an area of
  //   21 x 21, and downwards in one 3 wide; downwards on the color of the
  //   window, as beside a color.
  // Success criteria: a dark angle whose open end, which has more pixels, lies
  //   on the side the arrow does not point to; an arrow into a corner has more
  //   of them there; in the narrow area there is still one.
  // Why it matters: a menu whose triangle points elsewhere misleads, and the
  //   button beside a color is that narrow.
  using Direction = look::ArrowDirection;
  const auto image_of = [](std::int32_t width, Direction direction) {
    return drawn(static_cast<float>(width), 21,
                 [direction](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_arrow_shape(context, rect, {}, direction, {}, 1);
                 });
  };
  const auto arrow = [&](std::int32_t width, Direction direction) {
    return balance_of(image_of(width, direction), width, 21);
  };
  EXPECT_LT(image_of(21, Direction::down).at(10, 10).g, 0x70);
  EXPECT_LT(arrow(21, Direction::down).below, 0);
  EXPECT_GT(arrow(21, Direction::up).below, 0);
  EXPECT_LT(arrow(21, Direction::right).right, 0);
  EXPECT_GT(arrow(21, Direction::left).right, 0);
  // there are no slanting ones
  for (const Direction left : {Direction::left_up, Direction::left_down}) {
    EXPECT_GT(arrow(21, left).right, 0);
  }
  for (const Direction right : {Direction::right_up, Direction::right_down}) {
    EXPECT_LT(arrow(21, right).right, 0);
  }
  // NewGUI gives the color the button stands on
  const test::Image beside_color =
      drawn(21, 21,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_arrow_shape(context, rect, color(window_color),
                                    Direction::down, {}, 1);
            });
  EXPECT_LT(beside_color.at(10, 10).g, 0x70);
  EXPECT_GE(arrow(3, Direction::down).count, 2);
}

TEST(QtCurveLookTest, KeepsTheSignsOfADarkWindowVisible) {
  // What is tested: the triangle in the dark palette.
  // Success criteria: it is much lighter than the window.
  // Why it matters: a dark arrow on a dark window cannot be seen;
  //   then nothing would say that a button has a menu.
  const look::Palette palette = qtcurvelook::qtcurve_palette(true);
  const gfx::Rect area{0, 0, 21, 21};
  gfx::Canvas canvas(area);
  canvas.fill_rect(area, {.color = palette.get(ColorRole::panel_background)});
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  gfx::Rect rect = area;
  qtcurvelook::create_qtcurve_look()->draw_arrow_shape(
      context, rect, {}, look::ArrowDirection::down, {}, 1);
  gfx::SkiaBackend backend;
  const auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    FAIL() << image.error().message;
  }
  EXPECT_GT(image->at(10, 10).g, image->at(1, 1).g + 80);
}

TEST(QtCurveLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 24 with a
  //   line below, and an open title in it.
  // Success criteria: the measured ones: the window's color without a line; the
  //   open title is a gray box, with the text's color.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 24,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_border(context, rect, {}, BorderStyle::plain, {},
                                    look::Border::bottom);
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{4, 1, 40, 18};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  for (const std::int32_t y : {0, 12, 23}) {
    EXPECT_TRUE(is_near(bar(false).at(22, y), rgb(window_color))) << y;
  }
  // the title lies from (4, 1) to (40, 18), at 81 in the picture
  expect_column(bar(true), 22,
                {{.at = 0, .color = 0xD6D2D0},
                 {.at = 1, .color = 0xB5AFAC},
                 {.at = 9, .color = 0xB5AFAC},
                 {.at = 17, .color = 0xB5AFAC},
                 {.at = 18, .color = 0xD6D2D0}},
                4);
  EXPECT_EQ(qtcurvelook::create_qtcurve_look()->menu_bar_item_text_color(
                qtcurvelook::qtcurve_palette(false)),
            color(0x221F1E));
}

TEST(QtCurveLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 120 x 60 with a selected item of 20, the mark of
  //   an item, and the triangle of a selected one with a submenu; the room for
  //   a shadow.
  // Success criteria: the measured ones: a line around the menu; the item is a
  //   gray bar that fades towards the right, with a check box in it that is on,
  //   and a dark arrow; there is no shadow.
  // Why it matters: the selected item is what a click chooses.
  const gfx::Color text = color(0x221F1E);
  const test::Image image =
      drawn(120, 60,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{0, 24, 120, 44};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {0, 24, 28, 44}, text, {});
              gfx::Rect arrow{104, 28, 116, 40};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, 1);
            });
  expect_column(image, 23,
                {{.at = 0, .color = 0xA5A09C},
                 {.at = 1, .color = 0xD9D6D4},
                 {.at = 23, .color = 0xD9D6D4},
                 {.at = 24, .color = 0xB8B3B0},
                 {.at = 34, .color = 0xB8B3B0},
                 {.at = 43, .color = 0xB8B3B0},
                 {.at = 44, .color = 0xD9D6D4}});
  EXPECT_TRUE(is_near(image.at(23, 59), rgb(0xA5A09C)));
  // the box lies from 5 to 20
  expect_row(image, 35,
             {{.at = 0, .color = 0xA5A09C},
              {.at = 1, .color = 0xD9D6D4},
              {.at = 2, .color = 0xB8B3B0},
              {.at = 4, .color = 0xB8B3B0},
              {.at = 5, .color = 0xAAA59F},
              {.at = 6, .color = 0xFFFFFF},
              {.at = 8, .color = 0xDFDCDA},
              {.at = 18, .color = 0xDFDCDA},
              {.at = 19, .color = 0xAAA59F},
              {.at = 22, .color = 0xB8B3B0}},
             4);
  EXPECT_TRUE(is_near(image.at(12, 35), rgb(0x221F1E), 24));
  // fading
  EXPECT_GT(image.at(80, 30).g, image.at(30, 30).g + 8);
  EXPECT_TRUE(is_near(image.at(117, 30), rgb(0xD9D6D4)));
  EXPECT_LT(image.at(110, 34).g, 0x40);
  EXPECT_EQ(qtcurvelook::create_qtcurve_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(QtCurveLookTest, DropDownsAreButtonsWithAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 23 at rest, under
  //   the mouse, with the focus, pressed and disabled.
  // Success criteria: the measured ones: the pixels of a button with an arrow
  //   of 7 x 5 at the right end, in the accent under the mouse and gray when
  //   disabled; the accent around it with the focus.
  // Why it matters: the arrow is what tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 23,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   gfx::Rect bar = rect.inset_by_copy(2, 2);
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   look.draw_menu_field_background(context, bar, base, true,
                                                   flags);
                 });
  };
  const test::Image rest = field({});
  expect_column(rest, 66,
                {{.at = 0, .color = 0xD6D2D0},
                 {.at = 1, .color = 0xAAA59F},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 3, .color = 0xE5E2E0},
                 {.at = 8, .color = 0xE2DFDD},
                 {.at = 11, .color = 0xE0DDDB},
                 {.at = 20, .color = 0xDAD7D4},
                 {.at = 21, .color = 0xAAA59F},
                 {.at = 22, .color = 0xCAC6C5}});
  expect_row(rest, 11,
             {{.at = 0, .color = 0xD6D2D0},
              {.at = 1, .color = 0xAAA59F},
              {.at = 2, .color = 0xFFFFFF},
              {.at = 3, .color = 0xE0DDDB},
              {.at = 64, .color = 0xE0DDDB},
              {.at = 74, .color = 0xE0DDDB},
              {.at = 77, .color = 0xE0DDDB},
              {.at = 78, .color = 0xAAA59F},
              {.at = 79, .color = 0xCAC6C5}});
  expect_sign(rest, 66, 9, arrow_down(), 0x221F1E);
  const test::Image hover = field(ControlState::hover);
  expect_column(hover, 66,
                {{.at = 0, .color = 0x7FBFE5},
                 {.at = 1, .color = 0x2E82B1},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 3, .color = 0xEBE9E7},
                 {.at = 8, .color = 0xE8E6E4},
                 {.at = 11, .color = 0xE6E4E2},
                 {.at = 20, .color = 0xE0DDDB},
                 {.at = 21, .color = 0x2E82B1},
                 {.at = 22, .color = 0x7FBFE5}});
  expect_sign(hover, 66, 9, arrow_down(), 0x2B94D0);
  expect_column(field(ControlState::focused), 66,
                {{.at = 0, .color = 0x7FBFE5},
                 {.at = 1, .color = 0x2E82B1},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 3, .color = 0xE5E2E0},
                 {.at = 20, .color = 0xDAD7D4},
                 {.at = 21, .color = 0x2E82B1},
                 {.at = 22, .color = 0x7FBFE5}});
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(30, 11), rgb(0xBEB9B4)));
  const test::Image disabled = field(ControlState::disabled);
  expect_sign(disabled, 66, 9, arrow_down(), 0x908D8B);
  EXPECT_TRUE(is_near(disabled.at(30, 1), rgb(0xA49D97)));
}

TEST(QtCurveLookTest, SpinnerButtonsAnswerTheMouse) {
  // What is tested: the two buttons of a spinner, each 19 x 10, above each
  //   other, at rest, pressed as NewGUI's spinner says it (activated) and
  //   as other controls do (clicked), and disabled.
  // Success criteria: together a text field with the measured arrows at the
  //   measured heights; the pressed one has the accent, but not a disabled one.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  using Direction = look::ArrowDirection;
  const auto spinner = [](ControlStateFlags upper) {
    return drawn(
        19, 20,
        [upper](const look::ControlLook& look, look::DrawContext& context,
                gfx::Rect& /*rect*/) {
          gfx::Rect above{0, 0, 19, 10};
          gfx::Rect below{0, 10, 19, 20};
          look.draw_stepper_button(context, above, {}, upper, Direction::up);
          look.draw_stepper_button(context, below, {}, {}, Direction::down);
        });
  };
  EXPECT_TRUE(qtcurvelook::create_qtcurve_look()->has_stepper());
  constexpr std::uint32_t text = 0x221F1E;
  const test::Image rest = spinner({});
  expect_column(rest, 5,
                {{.at = 0, .color = 0xA39C99},
                 {.at = 1, .color = 0xE3E1DF},
                 {.at = 2, .color = 0xFFFFFF},
                 {.at = 9, .color = 0xFFFFFF},
                 {.at = 10, .color = 0xFFFFFF},
                 {.at = 18, .color = 0xFFFFFF},
                 {.at = 19, .color = 0xC4BFBC}});
  expect_sign(rest, 6, 4, arrow_up(), text);
  expect_sign(rest, 6, 12, arrow_down(), text);
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    const test::Image image = spinner(held);
    expect_sign(image, 6, 4, arrow_up(), 0x2B94D0);
    expect_sign(image, 6, 12, arrow_down(), text);
  }
  expect_sign(spinner(ControlState::activated | ControlState::disabled), 6, 4,
              arrow_up(), 0x908D8B);
}

TEST(QtCurveLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 20 at rest, under the
  //   mouse, with the focus, disabled and invalid, and the background the look
  //   names for its text.
  // Success criteria: the measured ones: white, with a dark line and a shadow
  //   at the left and above and a faint line at the other sides; the accent and
  //   a pale line inside it under the mouse and with the focus; the window's
  //   color when disabled; a red line when invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::vector<Row> rows;
    std::vector<Row> columns;
    std::uint32_t inside = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .rows = {{.at = 0, .color = 0xA39C99},
                {.at = 1, .color = 0xE3E1DF},
                {.at = 2, .color = 0xFFFFFF},
                {.at = 10, .color = 0xFFFFFF},
                {.at = 18, .color = 0xFFFFFF},
                {.at = 19, .color = 0xC4BFBC}},
       .columns = {{.at = 0, .color = 0xA39C99},
                   {.at = 1, .color = 0xE3E1DF},
                   {.at = 2, .color = 0xFFFFFF},
                   {.at = 78, .color = 0xFFFFFF},
                   {.at = 79, .color = 0xC4BFBC}}},
      {.name = "hover",
       .flags = ControlState::hover,
       .rows = {{.at = 0, .color = 0x2E82B1},
                {.at = 1, .color = 0xADD8F1},
                {.at = 2, .color = 0xFFFFFF},
                {.at = 10, .color = 0xFFFFFF},
                {.at = 17, .color = 0xFFFFFF},
                {.at = 18, .color = 0xADD8F1},
                {.at = 19, .color = 0x2E82B1}},
       .columns = {{.at = 0, .color = 0x2E82B1},
                   {.at = 1, .color = 0xADD8F1},
                   {.at = 2, .color = 0xFFFFFF},
                   {.at = 77, .color = 0xFFFFFF},
                   {.at = 78, .color = 0xADD8F1},
                   {.at = 79, .color = 0x2E82B1}}},
      {.name = "focus",
       .flags = ControlState::focused,
       .rows = {{.at = 0, .color = 0x2E82B1},
                {.at = 1, .color = 0xADD8F1},
                {.at = 2, .color = 0xFFFFFF},
                {.at = 10, .color = 0xFFFFFF},
                {.at = 17, .color = 0xFFFFFF},
                {.at = 18, .color = 0xADD8F1},
                {.at = 19, .color = 0x2E82B1}},
       .columns = {{.at = 0, .color = 0x2E82B1},
                   {.at = 1, .color = 0xADD8F1},
                   {.at = 2, .color = 0xFFFFFF},
                   {.at = 77, .color = 0xFFFFFF},
                   {.at = 78, .color = 0xADD8F1},
                   {.at = 79, .color = 0x2E82B1}}},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::invalid,
       .rows = {{.at = 0, .color = 0xA39C99},
                {.at = 1, .color = 0xCCC8C5},
                {.at = 2, .color = 0xD6D2D0},
                {.at = 10, .color = 0xD6D2D0},
                {.at = 18, .color = 0xD6D2D0},
                {.at = 19, .color = 0xC4BFBC}},
       .columns = {{.at = 0, .color = 0xA39C99},
                   {.at = 1, .color = 0xCCC8C5},
                   {.at = 2, .color = 0xD6D2D0},
                   {.at = 78, .color = 0xD6D2D0},
                   {.at = 79, .color = 0xC4BFBC}},
       .inside = window_color},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .rows = {{.at = 0, .color = 0xBF0303}, {.at = 19, .color = 0xBF0303}},
       .columns = {{.at = 0, .color = 0xBF0303},
                   {.at = 79, .color = 0xBF0303}}}};
  const auto look = qtcurvelook::create_qtcurve_look();
  const look::Palette palette = qtcurvelook::qtcurve_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        80, 20,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    expect_column(image, 66, check.rows);
    expect_row(image, 10, check.columns);
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.inside)));
  }
}

TEST(QtCurveLookTest, FramesLists) {
  // What is tested: the frame of a list of 100 x 60, at rest and with the
  //   focus.
  // Success criteria: the measured one: that of a text field with a pale line
  //   at all sides; the accent instead of the line with the focus.
  // Why it matters: the frame says which list the keys move.
  const auto list = [](ControlStateFlags flags) {
    return drawn(100, 60,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_scroll_view_frame(context, rect, {}, {}, {},
                                               BorderStyle::fancy, flags);
                 });
  };
  const test::Image rest = list({});
  // the list lies from 54 to 254 in the picture
  expect_row(rest, 31,
             {{.at = 0, .color = 0xA39C99}, {.at = 1, .color = 0xE3E1DF}});
  expect_row(rest, 31,
             {{.at = 98, .color = 0xE3E1DF}, {.at = 99, .color = 0xC4BFBC}});
  EXPECT_TRUE(is_near(list(ControlState::focused).at(0, 31), rgb(0x2E82B1)));
}

TEST(QtCurveLookTest, FramesGroups) {
  // What is tested: the frame of a group of 120 x 64 and its insets, and the
  //   line between two groups.
  // Success criteria: the measured line, which fades towards the bottom, and
  //   the mean of the measured gradient, which the views inside get too; the
  //   content begins inside;
  //   the label stands above the frame; the line fades towards its ends.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(120, 64,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  expect_column(group, 60,
                {{.at = 0, .color = 0xA49D9A},
                 {.at = 1, .color = 0xD0CCCA},
                 {.at = 10, .color = 0xD1CDCB},
                 {.at = 20, .color = 0xD2CECC},
                 {.at = 40, .color = 0xD3D0CE},
                 {.at = 62, .color = 0xD6D2D0},
                 {.at = 63, .color = 0xD6D2D0}},
                4);
  expect_row(group, 20,
             {{.at = 0, .color = 0xB4AEAB},
              {.at = 1, .color = 0xD2CECC},
              {.at = 2, .color = 0xD2CECC},
              {.at = 118, .color = 0xD2CECC},
              {.at = 119, .color = 0xB2ADA9}},
             4);
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 62);
  const auto surface = qtcurvelook::create_qtcurve_look()->group_background(
      qtcurvelook::qtcurve_palette(false));
  if (!surface.has_value()) {
    FAIL() << "the look names no surface";
  }
  EXPECT_TRUE(is_near(group.at(60, 30), pixel(*surface), 1));
  const test::Image line =
      drawn(101, 3,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {}, look::Border::top);
            });
  EXPECT_TRUE(is_near(line.at(50, 0), rgb(0xA39C99)));
  EXPECT_TRUE(is_near(line.at(0, 0), rgb(window_color)));
  EXPECT_TRUE(is_near(line.at(50, 1), rgb(window_color)));
}

TEST(QtCurveLookTest, PutsADotOnASplitter) {
  // What is tested: a splitter of 7 x 80.
  // Success criteria: the measured light dot of 5 in the middle, darker at its
  //   upper left; the window's color elsewhere.
  // Why it matters: the dot is what says that the mouse can move the splitter.
  const test::Image splitter =
      drawn(7, 80,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_splitter(context, rect, color(window_color),
                                 layout::Orientation::horizontal, {});
            });
  // the splitter begins at (471, 464) in the picture
  expect_row(splitter, 39,
             {{.at = 0, .color = 0xD6D2D0},
              {.at = 1, .color = 0xB2ADA8},
              {.at = 3, .color = 0xECEAE9},
              {.at = 4, .color = 0xEAE9E7},
              {.at = 6, .color = 0xD6D2D0}},
             14);
  expect_column(splitter, 3,
                {{.at = 36, .color = 0xD6D2D0},
                 {.at = 37, .color = 0xB2ADA8},
                 {.at = 39, .color = 0xECEAE9},
                 {.at = 40, .color = 0xEAE9E7},
                 {.at = 42, .color = 0xD6D2D0}},
                14);
}

TEST(QtCurveLookTest, LabelsOfGroupsAreBold) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: those of groups are bold, all others plain, as in
  // QtCurve,
  //   whether a list is sorted by a column or not; the look wants the desktop's
  //   font.
  // Why it matters: a title that only becomes bold when chosen would move the
  //   others; without the font of its settings a program stands out on the
  //   desktop.
  const auto look = qtcurvelook::create_qtcurve_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(qtcurvelook::qtcurve_palette(false)),
            color(0x221F1E));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(QtCurveLookTest, FillsSelectedRows) {
  // What is tested: a row of 100 x 14 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row has the measured gradient of the accent
  //   and white text; the mouse marks nothing; every list is white, the
  //   sidebars too.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 14,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = qtcurvelook::create_qtcurve_look();
  const look::Palette palette = qtcurvelook::qtcurve_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    expect_column(row(kind, selected), 50,
                  {{.at = 0, .color = 0x82D0FE},
                   {.at = 1, .color = 0x7CCCFB},
                   {.at = 4, .color = 0x69C1F4},
                   {.at = 8, .color = 0x51B2E9},
                   {.at = 12, .color = 0x38A3DF},
                   {.at = 13, .color = 0x35A1DE}},
                  4);
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 8), rgb(window_color)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x1F1C1B));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(QtCurveLookTest, TurnsTheHandleOfATree) {
  // What is tested: the sign of an open and of a closed row in 15 x 15, and of
  //   a selected one.
  // Success criteria: the measured arrow, down when open and to the right when
  //   closed; white on a selected row.
  // Why it matters: where it points is what says whether a row has more to
  //   show.
  const auto latch = [](bool expanded, ControlStateFlags flags) {
    return drawn(15, 15,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_list_latch(context, rect, {}, expanded, flags,
                                        look::ListKind::outline);
                 });
  };
  constexpr std::uint32_t text = 0x221F1E;
  expect_sign(latch(true, {}), 4, 5, arrow_down(), text);
  expect_sign(latch(false, {}), 5, 4,
              {"##...", "###..", ".###.", "..###", ".###.", "###..", "##..."},
              text);
  expect_sign(latch(true, ControlState::activated), 4, 5, arrow_down(),
              0xFFFFFF);
}

TEST(QtCurveLookTest, ColumnTitlesAnswerTheClick) {
  // What is tested: the title of a column of 80 x 20 at rest and pressed, the
  //   lines between two titles and below them, and the sign of the order.
  // Success criteria: the measured flat surface that gets darker above the
  //   line; lighter when pressed, with the accent below; a line between two
  //   that fades towards its ends; an arrow that points down when the smallest
  //   is first.
  // Why it matters: a click on it sorts the list, and nothing but the answer to
  //   the click says so.
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  expect_column(title({}), 40,
                {{.at = 0, .color = 0xD6D2D0},
                 {.at = 8, .color = 0xD6D2D0},
                 {.at = 15, .color = 0xD6D2D0},
                 {.at = 16, .color = 0xD3CFCD},
                 {.at = 17, .color = 0xCCC7C5},
                 {.at = 18, .color = 0xC4BFBD},
                 {.at = 19, .color = 0xA39C99}});
  expect_column(title(ControlState::clicked), 40,
                {{.at = 0, .color = 0xDBD8D6},
                 {.at = 8, .color = 0xDBD8D6},
                 {.at = 15, .color = 0xDBD8D6},
                 {.at = 16, .color = 0xD8D5D3},
                 {.at = 17, .color = 0xD1CDCB},
                 {.at = 18, .color = 0xA2BECD},
                 {.at = 19, .color = 0x6CA5C6}});
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 20,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 9), rgb(window_color)));
  EXPECT_TRUE(is_near(beside.at(2, 9), rgb(0xA39C99), 12));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(window_color)));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 18), rgb(window_color)));
  EXPECT_TRUE(is_near(below.at(1, 19), rgb(0xA39C99)));
  const auto order = [](bool ascending) {
    return drawn(15, 15,
                 [ascending](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_sort_indicator(context, rect, {}, ascending, true);
                 });
  };
  expect_sign(order(true), 4, 5, arrow_down(), 0x221F1E);
  expect_sign(order(false), 4, 5, arrow_up(), 0x221F1E);
}

TEST(QtCurveLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use, with the font they were measured with and
  //   a larger one.
  // Success criteria: the measured 23, 20 and 17 pixels, tab bars of 23 and
  //   switches of 40 x 15, times the font's size over 12, rounded; text fields
  //   have room for their line inside their edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = qtcurvelook::create_qtcurve_look();
  const OneGlyphText larger;
  for (const text::TextSystem* const system :
       std::initializer_list<const text::TextSystem*>{
           &text::TextSystem::get_default(), &larger}) {
    const float factor = system->font_size(text::FontRole::plain) / 12;
    SCOPED_TRACE(factor);
    const auto height = [&](look::ControlKind kind) {
      return look->control_height(kind, *system).value_or(-1);
    };
    EXPECT_EQ(height(look::ControlKind::button), std::round(23 * factor));
    EXPECT_GE(height(look::ControlKind::menu_field), std::round(23 * factor));
    EXPECT_GE(height(look::ControlKind::text_control), std::round(20 * factor));
    EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(23 * factor));
    EXPECT_EQ(height(look::ControlKind::check_box), std::round(17 * factor));
    EXPECT_EQ(look->switch_size(*system),
              (gfx::Size{std::round(40 * factor), std::round(15 * factor)}));

    const look::Insets insets = look->text_control_insets(*system);
    const text::FontHeight font = system->height(text::FontRole::plain);
    EXPECT_GE(insets.top, 2);
    EXPECT_GE(
        height(look::ControlKind::text_control) - insets.top - insets.bottom,
        std::ceil(font.ascent + font.descent));
  }
}

TEST(QtCurveLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = qtcurvelook::create_qtcurve_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = qtcurvelook::qtcurve_palette(false);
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
