// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnimbuslook/nimbus_look.hpp>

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
  const look::Palette palette = nimbuslook::nimbus_palette(dark);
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
  draw(*nimbuslook::create_nimbus_look(), context, rect);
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
constexpr std::uint32_t window_color = 0xD6D9DF;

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

TEST(NimbusLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_nimbus_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "nimbus",
  //   the name "Nimbus" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(nimbuslook::register_nimbus_look(registry).has_value());
  const auto again = nimbuslook::register_nimbus_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(nimbuslook::nimbus_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "nimbus");
  EXPECT_EQ(info.display_name, "Nimbus");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(NimbusLookTest, SuppliesTheColorsOfNimbus) {
  // What is tested: nimbus_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the colors Nimbus has where no desktop names others;
  //   the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = nimbuslook::nimbus_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xD6D9DF},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::control_border, .color = 0x9297A1},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x39698A},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xEDEFF2},
        Expected{.role = ColorRole::menu_item_text, .color = 0x232323},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x39698A},
        Expected{.role = ColorRole::menu_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::status_bar, .color = 0xBF6204},
        Expected{.role = ColorRole::keyboard_navigation, .color = 0x73A4D1},
        Expected{.role = ColorRole::window_border, .color = 0x2B2E33},
        Expected{.role = ColorRole::window_text, .color = 0x000000},
        Expected{.role = ColorRole::window_inactive_border, .color = 0x888D97},
        Expected{.role = ColorRole::window_inactive_text, .color = 0x8E8F91},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xF2F2BD}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      nimbuslook::create_nimbus_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(NimbusLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text, and of 3 : 1 on what is chosen and for links, as
  //   Nimbus's own blue has; what it stands on is darker.
  // Why it matters: a role that kept its light color would be dark text on a
  //   dark window.
  const look::Palette palette = nimbuslook::nimbus_palette(true);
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
  constexpr float chosen = 3;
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
       .contrast = chosen},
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

TEST(NimbusLookTest, FollowsAnotherAccent) {
  // What is tested: nimbus_palette() with a dark green accent, a light
  //   yellow one and an invalid one.
  // Success criteria: what is chosen is the accent, with white text on the
  //   green and black text on the yellow; the sign of the focus turns green;
  //   the bars of a list let their text through; windows, menus, title bars and
  //   progress bars keep their colors; the invalid color (a NaN) gives Nimbus's
  //   own.
  // Why it matters: text in the color of what it stands on could not be read, a
  //   NaN would draw nothing. Nimbus itself keeps the orange of its progress
  //   bars with another base color.
  const gfx::Color accent = color(0x2A6A04);
  const look::Palette own = nimbuslook::nimbus_palette(false);
  const look::Palette palette = nimbuslook::nimbus_palette(false, accent);
  const look::Palette yellow =
      nimbuslook::nimbus_palette(false, color(0xF9E440));
  for (const ColorRole role : {ColorRole::list_selected_background,
                               ColorRole::menu_selected_background}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::list_selected_item_text), color(0xFFFFFF));
  EXPECT_EQ(yellow.get(ColorRole::list_selected_item_text), color(0x000000));
  const gfx::Color focus = palette.get(ColorRole::keyboard_navigation);
  EXPECT_GT(focus.g, focus.b + 0.1F);
  EXPECT_LT(palette.get(ColorRole::control_highlight).a, 0.6F);
  EXPECT_EQ(palette.get(ColorRole::control_highlight).g, accent.g);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::control_border, ColorRole::window_tab,
        ColorRole::window_inactive_tab, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(nimbuslook::nimbus_palette(false, broken)
                .get(ColorRole::list_selected_background),
            own.get(ColorRole::list_selected_background));
}

TEST(NimbusLookTest, DrawsButtonsAsNimbus) {
  // What is tested: a button of 80 x 27 in every state: rows of pixels from
  //   its upper to its lower line, what lies around it, and a corner.
  // Success criteria: the measured ones: a box of 23 with round corners in room
  //   for the ring of the focus; its gradient is lightest above and darkest
  //   below the middle, its line darkest below; lighter under the mouse, darker
  //   when pressed, one gray when on; the default button is blue; almost the
  //   window's color when disabled. A shadow lies below, with the focus a light
  //   blue ring around it.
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
       .rows = {{.at = 2, .color = 0x979DA0},
                {.at = 3, .color = 0xF9F9FA},
                {.at = 8, .color = 0xE8EAED},
                {.at = 13, .color = 0xDBDEE3},
                {.at = 17, .color = 0xD6D9DF},
                {.at = 23, .color = 0xF1F3F9},
                {.at = 24, .color = 0x585B61}}},
      {.name = "hover",
       .flags = ControlState::hover,
       .rows = {{.at = 2, .color = 0x7D8189},
                {.at = 3, .color = 0xFAFAFB},
                {.at = 8, .color = 0xF2F4F7},
                {.at = 13, .color = 0xECEEF3},
                {.at = 17, .color = 0xE9ECF2},
                {.at = 23, .color = 0xFAFAFA},
                {.at = 24, .color = 0x2E323A}}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .rows = {{.at = 2, .color = 0x06060D},
                {.at = 3, .color = 0xC8CCD3},
                {.at = 8, .color = 0xB8BEC8},
                {.at = 13, .color = 0xAAB0BC},
                {.at = 17, .color = 0xA4ABB8},
                {.at = 23, .color = 0xCBD2DF},
                {.at = 24, .color = 0x64686F}}},
      {.name = "on",
       .flags = ControlState::activated,
       .rows = {{.at = 2, .color = 0x808286},
                {.at = 3, .color = 0xA3A5AB},
                {.at = 8, .color = 0xBEC1C7},
                {.at = 13, .color = 0xBEC1C7},
                {.at = 17, .color = 0xBEC1C7},
                {.at = 23, .color = 0xBDBFC5},
                {.at = 24, .color = 0xA4A6AB}}},
      {.name = "focus",
       .flags = ControlState::focused,
       .rows = {{.at = 2, .color = 0x979DA0},
                {.at = 3, .color = 0xF9F9FA},
                {.at = 8, .color = 0xE8EAED},
                {.at = 13, .color = 0xDBDEE3},
                {.at = 17, .color = 0xD6D9DF},
                {.at = 23, .color = 0xF1F3F9},
                {.at = 24, .color = 0x585B61}}},
      {.name = "default",
       .flags = ControlState::default_button,
       .rows = {{.at = 2, .color = 0x667A8D},
                {.at = 3, .color = 0xF2F5F7},
                {.at = 8, .color = 0xCBD6E1},
                {.at = 13, .color = 0xAEC1D1},
                {.at = 17, .color = 0xA3B8CB},
                {.at = 23, .color = 0xBED3E6},
                {.at = 24, .color = 0x263B4D}}},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::hover,
       .rows = {{.at = 2, .color = 0xCACDD3},
                {.at = 3, .color = 0xE3E5E9},
                {.at = 8, .color = 0xDDE0E4},
                {.at = 13, .color = 0xD8DBE1},
                {.at = 17, .color = 0xD6D9DF},
                {.at = 23, .color = 0xD8DBE2},
                {.at = 24, .color = 0xBDC0C5}}}};
  constexpr int tolerance = 5;
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    expect_column(button(check.flags), 40, check.rows, tolerance);
  }
  const test::Image rest = button({});
  expect_column(rest, 40,
                {{.at = 0, .color = window_color},
                 {.at = 1, .color = window_color},
                 {.at = 26, .color = window_color}});
  EXPECT_LT(rest.at(40, 25).g, 0xC0);
  expect_row(rest, 13,
             {{.at = 1, .color = window_color},
              {.at = 2, .color = 0x787D81},
              {.at = 3, .color = 0xDBDEE3},
              {.at = 77, .color = 0x787D81},
              {.at = 78, .color = window_color}});
  // the corner is round
  EXPECT_GT(rest.at(2, 2).g, 0xC0);
  EXPECT_GT(rest.at(77, 2).g, 0xC0);
  const test::Image focus = button(ControlState::focused);
  for (const std::int32_t y : {1, 25}) {
    EXPECT_TRUE(is_near(focus.at(40, y), rgb(0x73A4D1))) << y;
  }
  EXPECT_TRUE(is_near(focus.at(1, 13), rgb(0x73A4D1)));
  EXPECT_TRUE(is_near(focus.at(0, 13), rgb(0xB2C5DA)));
}

TEST(NimbusLookTest, DrawsButtonsInDarkColors) {
  // What is tested: the same button in the dark palette, in every state in
  //   which its label has the text's color.
  // Success criteria: its darkest line is darker than the window, and light
  //   text has a contrast of 4.5 : 1 where the label stands.
  // Why it matters: Nimbus has no dark variant. With dark base colors most of
  //   its surfaces stay light, so that its text cannot be read on them; that
  //   is what this look does otherwise.
  const auto luminance = [](const Rgba8& given) {
    const auto linear = [](std::uint8_t channel) {
      const float value = static_cast<float>(channel) / 255;
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    return (0.2126F * linear(given.r)) + (0.7152F * linear(given.g)) +
           (0.0722F * linear(given.b));
  };
  const Rgba8 window =
      pixel(nimbuslook::nimbus_palette(true).get(ColorRole::panel_background));
  const float text = luminance(rgb(0xE6E6E6));
  for (const ControlStateFlags& flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::activated),
        ControlStateFlags(ControlState::default_button)}) {
    const test::Image image = button(flags, true);
    EXPECT_LT(image.at(40, 24).g, window.g);
    for (const std::int32_t y : {10, 13, 17}) {
      EXPECT_GE((text + 0.05F) / (luminance(image.at(40, y)) + 0.05F), 4.5F)
          << y;
    }
  }
}

TEST(NimbusLookTest, KeepsRoomForASignOnANarrowButton) {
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
      is_near(button(ControlState::focused | ControlState::disabled).at(40, 1),
              rgb(window_color)));
}

TEST(NimbusLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the line of any button
  //   under the mouse, its darker color when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(window_color);
  EXPECT_TRUE(is_near(button(flat).at(40, 2), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 2),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 2), rgb(0x7D8189), 5));
  EXPECT_TRUE(is_near(button(flat | ControlState::clicked).at(40, 17),
                      rgb(0xA4ABB8), 5));
}

TEST(NimbusLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 18, off, on, between on and
  //   off, pressed, disabled and with the focus.
  // Success criteria: the measured pixels: a box or disk of 14 in the middle
  //   with the surface of a button, blue when on; a black check mark that ends
  //   above the box's upper right corner, a black dot, a bar between on and
  //   off; darker when pressed, faint when disabled, a blue ring with the
  //   focus.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(18, 18,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  constexpr int tolerance = 7;
  // the signs have slanting and round edges
  constexpr int edge = 42;
  const ControlStateFlags on = ControlState::activated;
  expect_column(mark(false, {}), 9,
                {{.at = 1, .color = window_color},
                 {.at = 2, .color = 0x95989E},
                 {.at = 3, .color = 0xFBFBFC},
                 {.at = 8, .color = 0xE3E5EA},
                 {.at = 11, .color = 0xD8DBE1},
                 {.at = 15, .color = 0x5A5D63}},
                tolerance);
  const test::Image ticked = mark(false, on);
  expect_column(ticked, 9,
                {{.at = 2, .color = 0x62778A},
                 {.at = 3, .color = 0xF6F8FA},
                 {.at = 5, .color = 0xE1E8EF},
                 {.at = 14, .color = 0xB7CCDF},
                 {.at = 15, .color = 0x273C4F}},
                tolerance);
  expect_column(ticked, 9,
                {{.at = 8, .color = 0x585F65},
                 {.at = 9, .color = 0x0F1112},
                 {.at = 10, .color = 0x000000},
                 {.at = 11, .color = 0x2F353A}},
                edge);
  expect_row(ticked, 11,
             {{.at = 2, .color = 0x3A4F62},
              {.at = 3, .color = 0xA7BCCF},
              {.at = 13, .color = 0xA7BCCF},
              {.at = 15, .color = 0x3A4F62}},
             tolerance);
  expect_column(mark(false, ControlState::clicked), 9,
                {{.at = 2, .color = 0x000007}, {.at = 11, .color = 0xA5ACB9}},
                tolerance);
  expect_column(mark(false, ControlState::disabled), 9,
                {{.at = 2, .color = 0xC9CCD2}, {.at = 11, .color = 0xD6D9DE}},
                tolerance);
  EXPECT_TRUE(is_near(mark(false, on | ControlState::disabled).at(9, 10),
                      rgb(0xA6AAB1), edge));
  const test::Image between = mark(false, ControlState::partially_activated);
  EXPECT_LT(between.at(7, 9).g, 0x20);
  EXPECT_LT(between.at(11, 9).g, 0x20);
  EXPECT_GT(between.at(9, 6).g, 0x80);
  EXPECT_TRUE(
      is_near(mark(false, ControlState::focused).at(9, 1), rgb(0x73A4D1)));

  const test::Image round = mark(true, {});
  expect_column(round, 9,
                {{.at = 1, .color = window_color},
                 {.at = 2, .color = 0x989BA1},
                 {.at = 4, .color = 0xF9F9FA},
                 {.at = 9, .color = 0xD6D9DF},
                 {.at = 15, .color = 0x515359}},
                16);
  EXPECT_TRUE(is_near(round.at(2, 2), rgb(window_color)));
  const test::Image chosen = mark(true, on);
  expect_column(chosen, 9,
                {{.at = 8, .color = 0x1D1D1E},
                 {.at = 9, .color = 0x020202},
                 {.at = 10, .color = 0x0B0B0D},
                 {.at = 12, .color = 0xA3B8CB}},
                36);
  EXPECT_TRUE(
      is_near(mark(true, ControlState::focused).at(9, 1), rgb(0x73A4D1), 40));
}

TEST(NimbusLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color; the same of a pressed button, and of a disabled button and a
  //   disabled check box that are on.
  // Success criteria: drawn once each; both colors as given, the measured gray
  //   when disabled, whether on or not; the text's color for the control.
  // Why it matters: the gray is how one sees that a control cannot be used;
  //   a label that ignored its color would vanish on what is chosen.
  const OneGlyphText text;
  const look::Palette palette = nimbuslook::nimbus_palette(false);
  const gfx::Color black = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = nimbuslook::create_nimbus_look();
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
      {.name = "panel", .flags = {}, .ink = &black, .expected = 0x000000},
      {.name = "own color", .flags = {}, .ink = &white, .expected = 0xFFFFFF},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .ink = &black,
       .expected = 0x8E8F91},
      {.name = "pressed",
       .flags = ControlState::is_control | ControlState::clicked,
       .ink = &black,
       .expected = 0x000000},
      {.name = "disabled and on",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = &black,
       .expected = 0x8E8F91},
      {.name = "check box",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = nullptr,
       .expected = 0x8E8F91},
      {.name = "control",
       .flags = ControlState::is_control,
       .ink = nullptr,
       .expected = 0x000000}};
  for (int way = 0; way < 4; way++) {
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << way << ' ' << check.name);
      const std::vector<Rgba8> runs = written(way, check.flags, check.ink);
      ASSERT_EQ(runs.size(), 1U);
      EXPECT_TRUE(is_near(runs[0], rgb(check.expected)));
    }
  }
}

TEST(NimbusLookTest, DrawsTheIconOfAToolButton) {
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

TEST(NimbusLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 40 x 20, off and on.
  // Success criteria: off, the thumb of a slider is at the left and the gray of
  //   its track beside it; on, the thumb is at the right and the rest has the
  //   accent.
  // Why it matters: NewGUI has this control and Nimbus has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  // the thumb is blue in both
  const test::Image off = toggle({});
  EXPECT_GT(off.at(12, 10).b, off.at(12, 10).r + 20);
  EXPECT_LE(off.at(30, 10).b, off.at(30, 10).r + 16);
  EXPECT_LT(off.at(30, 10).g, 0xD0);
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(12, 10), rgb(0x39698A), 4));
  EXPECT_GT(on.at(28, 10).r, 0x90);
}

TEST(NimbusLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 100 x 24 filled to 40, one whose
  //   position lies beyond its end, and one in another color.
  // Success criteria: the measured pixels: a box of 15 with two gradients, one
  //   above the other; up to the position they are orange and glow around the
  //   box; the color never leaves the box; a blue bar has blue lines.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, const gfx::Color& bar) {
    return drawn(100, 24,
                 [&](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, bar, position);
                 });
  };
  constexpr int tolerance = 6;
  const gfx::Color orange =
      nimbuslook::nimbus_palette(false).get(ColorRole::status_bar);
  const test::Image part = progress(40, orange);
  // the box lies from (2, 4) to (98, 19)
  expect_column(part, 20,
                {{.at = 1, .color = window_color},
                 {.at = 4, .color = 0x983E00},
                 {.at = 5, .color = 0xECD1B3},
                 {.at = 6, .color = 0xDEAE76},
                 {.at = 9, .color = 0xD28F45},
                 {.at = 11, .color = 0xCB7F2A},
                 {.at = 12, .color = 0xC26802},
                 {.at = 14, .color = 0xD17711},
                 {.at = 16, .color = 0xE18721},
                 {.at = 17, .color = 0xF29D37},
                 {.at = 18, .color = 0x862E0B},
                 {.at = 22, .color = window_color}},
                tolerance);
  EXPECT_GT(part.at(20, 3).r, part.at(20, 3).b + 40);
  EXPECT_GT(part.at(20, 2).r, part.at(20, 2).b + 8);
  EXPECT_TRUE(is_near(part.at(39, 11), rgb(0x913A02), 12));
  expect_column(part, 70,
                {{.at = 3, .color = window_color},
                 {.at = 4, .color = 0x888B91},
                 {.at = 5, .color = 0xFFFFFF},
                 {.at = 6, .color = 0xEDEEF0},
                 {.at = 9, .color = 0xDFE0E2},
                 {.at = 12, .color = 0xD3D5D9},
                 {.at = 16, .color = 0xE0E2E6},
                 {.at = 17, .color = 0xF9FBFF},
                 {.at = 18, .color = 0xABAEB4}},
                tolerance);
  const test::Image full = progress(1e6F, orange);
  EXPECT_GT(full.at(97, 11).r, full.at(97, 11).b + 80);
  const Rgba8 blue = progress(40, color(0x39698A)).at(20, 14);
  EXPECT_GT(blue.b, blue.r + 40);
}

TEST(NimbusLookTest, SlidersMoveAThumbOnATrack) {
  // What is tested: a slider's bar of 100 x 7 in a view of 120 x 27, with the
  //   look's color and with a blue before the value at 40 percent, horizontal
  //   and vertical, with the focus and disabled, and its thumb of 17 x 17.
  // Success criteria: the measured track of 5, darker above, with a light row
  //   below; up to the value, from below when vertical, the given blue; a blue
  //   disk of 13, with a blue ring when it has the focus; gray instead of blue
  //   when disabled.
  // Why it matters: the thumb is the slider's value; its ring says which slider
  //   the keys move.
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
                               filled ? color(0x39698A) : bar, bar, 0.4F, flags,
                               orientation);
          gfx::Rect thumb =
              horizontal ? gfx::Rect{41, 5, 58, 22} : gfx::Rect{5, 61, 22, 78};
          look.draw_slider_thumb(context, thumb, {}, flags, orientation);
        });
  };
  constexpr int tolerance = 7;
  const test::Image plain = slider(true, false, {});
  // the track lies from (10, 11) to (110, 16)
  expect_column(plain, 80,
                {{.at = 10, .color = window_color},
                 {.at = 11, .color = 0x91959D},
                 {.at = 12, .color = 0x9BA0A8},
                 {.at = 13, .color = 0xAAAEB7},
                 {.at = 14, .color = 0xB4B8C2},
                 {.at = 15, .color = 0xBBC0CA},
                 {.at = 16, .color = 0xEDEEF1},
                 {.at = 17, .color = window_color}},
                tolerance);
  // the thumb lies from (43, 7) to (56, 20)
  expect_column(plain, 49,
                {{.at = 6, .color = window_color},
                 {.at = 7, .color = 0x62778A},
                 {.at = 14, .color = 0xA3B8CB},
                 {.at = 19, .color = 0x293E50}},
                tolerance);
  // smoothed at the edge
  EXPECT_TRUE(is_near(plain.at(49, 8), rgb(0xF9FBFC), 12));
  expect_row(plain, 13,
             {{.at = 43, .color = 0x485D70},
              {.at = 49, .color = 0xA3B8CB},
              {.at = 55, .color = 0x485D70}},
             12);
  const test::Image across = slider(true, true, {});
  EXPECT_TRUE(is_near(across.at(30, 14), rgb(0x39698A), 5));
  EXPECT_GT(across.at(70, 13).r, 0xA0);
  const test::Image upright = slider(false, true, {});
  EXPECT_TRUE(is_near(upright.at(14, 100), rgb(0x39698A), 5));
  EXPECT_GT(upright.at(13, 40).r, 0xA0);
  EXPECT_TRUE(is_near(slider(true, false, ControlState::focused).at(49, 6),
                      rgb(0x73A4D1), 5));
  const test::Image disabled = slider(true, true, ControlState::disabled);
  EXPECT_LE(std::abs(disabled.at(30, 14).b - disabled.at(30, 14).r), 10);
  expect_column(disabled, 80,
                {{.at = 11, .color = 0xC1C4CB}, {.at = 15, .color = 0xCDD0D8}},
                tolerance);

  const auto look = nimbuslook::create_nimbus_look();
  const auto size = look->slider_thumb_size(text::TextSystem::get_default(),
                                            layout::Orientation::horizontal);
  if (!size.has_value()) {
    FAIL() << "the look names no size";
  }
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  EXPECT_EQ(*size,
            (gfx::Size{std::round(17 * factor), std::round(17 * factor)}));
}

TEST(NimbusLookTest, PutsTheMarksOfASliderBesideItsThumb) {
  // What is tested: the marks of a slider's bar of 101 x 7, eleven above and
  //   below, and a million of them.
  // Success criteria: 7 long and black, right outside the room of the thumb,
  //   the first at the left end and the last at the right one; the drawing ends
  //   however many an application asks for.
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
  // the thumb lies from 6 to 23
  for (const std::int32_t y : {0, 5, 23, 29}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(0x232830), 12)) << y;
    EXPECT_TRUE(is_near(few.at(1, y), rgb(window_color))) << y;
    EXPECT_TRUE(is_near(few.at(99, y), rgb(window_color))) << y;
    EXPECT_TRUE(is_near(few.at(100, y), rgb(0x232830), 12)) << y;
  }
  EXPECT_TRUE(is_near(few.at(0, 6), rgb(window_color)));
  EXPECT_TRUE(is_near(few.at(0, 22), rgb(window_color)));
  EXPECT_TRUE(is_near(few.at(5, 24), rgb(window_color)));
  EXPECT_TRUE(is_near(marks(1000000).at(0, 24), rgb(0x232830), 12));
}

TEST(NimbusLookTest, KeepsTheFocusInsideATab) {
  // What is tested: the selected tab of 60 x 29 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ by a blue ring inside the tab, and not in
  // the
  //   band at its page or at its outer edge.
  // Why it matters: a line there would look like a part of the page's edge.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const std::int32_t width = level ? 60 : 29;
    const std::int32_t height = level ? 29 : 60;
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
    int changed = 0;
    for (std::int32_t y = 0; y < height; ++y) {
      for (std::int32_t x = 0; x < width; ++x) {
        if (is_near(focused.at(x, y), rest.at(x, y))) {
          continue;
        }
        EXPECT_GE(from_page(x, y), 5) << x << ' ' << y;
        EXPECT_LE(from_page(x, y), 24) << x << ' ' << y;
        EXPECT_GT(focused.at(x, y).b, focused.at(x, y).r);
        ++changed;
      }
    }
    EXPECT_GT(changed, 100);
    EXPECT_LT(changed, 60 * 29 / 2);
  }
}

TEST(NimbusLookTest, FillsTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the measured ones, whatever the side: both begin 3 from
  // the
  //   bar's edge; the selected one is blue and goes on into the blue band at
  //   the page; the other one is light gray and ends at the band's black line.
  // Why it matters: tabs can be at any side of their page; nothing but the
  //   color says which is selected.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(
          40, 40,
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
    // the pixel \a depth from the bar's outer edge, in its middle
    const auto at_depth = [side](const test::Image& image, std::int32_t depth) {
      constexpr std::int32_t middle = 20;
      switch (side) {
        case look::Border::top:
          return image.at(middle, depth);
        case look::Border::bottom:
          return image.at(middle, 39 - depth);
        case look::Border::left:
          return image.at(depth, middle);
        case look::Border::right:
          return image.at(39 - depth, middle);
      }
      return Rgba8{};
    };
    // light from above or from the left at each side of the page
    const bool outwards =
        side == look::Border::top || side == look::Border::left;
    const auto expect_depths = [&](const test::Image& image,
                                   const std::vector<Row>& rows) {
      for (const Row& row : rows) {
        EXPECT_TRUE(is_near(at_depth(image, row.at), rgb(row.color), 8))
            << row.at;
      }
    };
    const std::vector<Row> page{
        {.at = 0, .color = window_color}, {.at = 2, .color = window_color},
        {.at = 36, .color = 0xB7CCDF},    {.at = 37, .color = 0xBACFE2},
        {.at = 38, .color = 0xBDD2E5},    {.at = 39, .color = 0x000012}};
    const test::Image selected = tab(true);
    expect_depths(selected, page);
    const Rgba8 joint = at_depth(selected, 35);
    EXPECT_GT(joint.b, joint.r + 20);
    const Rgba8 middle = at_depth(selected, 19);
    EXPECT_GT(middle.b, middle.r + 10);
    const test::Image behind = tab(false);
    expect_depths(behind, page);
    expect_depths(behind, {{.at = 35, .color = 0x000012}});
    EXPECT_LE(at_depth(behind, 19).b, at_depth(behind, 19).r + 8);
    EXPECT_GT(at_depth(behind, 19).g, 0xDA);
    if (outwards) {
      expect_depths(selected, {{.at = 4, .color = 0xF6F8FA}});
      expect_depths(behind, {{.at = 4, .color = 0xFBFBFC}});
    }
    if (side == look::Border::top) {
      expect_depths(selected, {{.at = 3, .color = 0x213649},
                               {.at = 28, .color = 0xA4B9CC}});
      expect_depths(behind, {{.at = 3, .color = 0x676A70},
                             {.at = 34, .color = 0xD7DAE0}});
    }
  }
}

TEST(NimbusLookTest, LaysTheThumbIntoATrough) {
  // What is tested: a scroll bar of 15 x 120 and one of 120 x 15 with a thumb
  //   from 30 to 70, at rest and with nothing to scroll.
  // Success criteria: the measured ones: a trough that is dark at the left or
  //   above; the blue thumb is flat at that side and round at the other, with a
  //   dark line and a gradient across the bar; with nothing to scroll a light
  //   gradient in the whole bar.
  // Why it matters: the length of the thumb says how much there is to see.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 15 : 120, upright ? 120 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          if (!flags.has(ControlState::disabled)) {
            gfx::Rect thumb =
                upright ? gfx::Rect{1, 30, 14, 70} : gfx::Rect{30, 1, 70, 14};
            look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                       look::KnobStyle::none);
          }
        });
  };
  constexpr int tolerance = 9;
  const test::Image upright = bar(true, {});
  const test::Image across = bar(false, {});
  // \a rows across the bar, at \a along it
  const auto expect_across = [&](std::int32_t along,
                                 const std::vector<Row>& rows) {
    expect_row(upright, along, rows, tolerance);
    expect_column(across, along, rows, tolerance);
  };
  expect_across(21, {{.at = 0, .color = 0x68696D},
                     {.at = 2, .color = 0xAAADB2},
                     {.at = 6, .color = 0xC8CAD0},
                     {.at = 10, .color = 0xD2D4DA},
                     {.at = 14, .color = 0xD6D9DF}});
  expect_across(50, {{.at = 1, .color = 0xF9FBFC},
                     {.at = 3, .color = 0xCCD9E4},
                     {.at = 5, .color = 0xABC0D3},
                     {.at = 8, .color = 0xBED3E6},
                     {.at = 13, .color = 0xE5F8FB},
                     {.at = 14, .color = 0x33485B}});
  // flat at one side, round at the other
  EXPECT_LT(upright.at(1, 30).g, 0x90);
  EXPECT_GT(upright.at(13, 31).g, 0xB0);
  EXPECT_LT(across.at(30, 1).g, 0x90);
  EXPECT_GT(across.at(31, 13).g, 0xB0);
  const test::Image full = bar(true, ControlState::disabled);
  for (const std::int32_t y : {21, 60, 99}) {
    expect_row(full, y,
               {{.at = 0, .color = 0xBFC0C1},
                {.at = 2, .color = 0xCECFD0},
                {.at = 9, .color = 0xF3F3F4},
                {.at = 14, .color = 0xFDFDFD}},
               tolerance);
  }
  EXPECT_TRUE(nimbuslook::create_nimbus_look()->has_scroll_bar_arrows());
}

TEST(NimbusLookTest, PointsTheButtonsOfAScrollBar) {
  // What is tested: the button at the end of a scroll bar, 13 x 13 inside the
  //   bar's line, in every direction, at rest, pressed and disabled.
  // Success criteria: a box over that line with a dark triangle of 7 x 7, whose
  //   base, which has more pixels, lies on the side it does not point to;
  //   darker when pressed; the window's color and no triangle when disabled.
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
  struct Half {
    int above = 0;
    int left = 0;
    int all = 0;
  };
  const auto dark_in = [](const test::Image& image) {
    Half dark;
    for (std::int32_t y = 0; y < 15; y++) {
      for (std::int32_t x = 0; x < 15; x++) {
        if (image.at(x, y).g < 0x90) {
          dark.all++;
          dark.above += y < 7 ? 1 : 0;
          dark.left += x < 7 ? 1 : 0;
        }
      }
    }
    return dark;
  };
  const Half up = dark_in(end(Direction::up, {}, false));
  EXPECT_LT(up.above, up.all - up.above);
  const Half down = dark_in(end(Direction::down, {}, false));
  EXPECT_GT(down.above, down.all - down.above);
  const Half left = dark_in(end(Direction::left, {}, false));
  EXPECT_LT(left.left, left.all - left.left);
  const Half right = dark_in(end(Direction::right, {}, false));
  EXPECT_GT(right.left, right.all - right.left);
  for (const Half& half : {up, down, left, right}) {
    // half of 7 x 7 pixels but for the slanting sides
    EXPECT_GE(half.all, 14);
    EXPECT_LE(half.all, 34);
  }
  const test::Image rest = end(Direction::down, {}, false);
  expect_row(rest, 13,
             {{.at = 0, .color = 0x939598},
              {.at = 1, .color = 0xE8E9EA},
              {.at = 14, .color = 0xF4F8FB}},
             6);
  const test::Image pressed = end(Direction::down, {}, true);
  EXPECT_LT(pressed.at(7, 13).g, rest.at(7, 13).g);
  const test::Image disabled =
      end(Direction::down, ControlState::disabled, true);
  EXPECT_EQ(dark_in(disabled).all, 0);
  EXPECT_TRUE(is_near(disabled.at(7, 7), rgb(window_color)));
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

TEST(NimbusLookTest, PointsTrianglesWhereAsked) {
  // What is tested: draw_arrow_shape() in all eight directions in an area of
  //   21 x 21, and downwards in one 3 wide; downwards on the color of the
  //   window, as beside a color.
  // Success criteria: a gray triangle whose base, which has more pixels, lies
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
  EXPECT_LT(arrow(21, Direction::left_up).below, 0);
  EXPECT_LT(arrow(21, Direction::left_up).right, 0);
  EXPECT_LT(arrow(21, Direction::right_up).below, 0);
  EXPECT_GT(arrow(21, Direction::right_up).right, 0);
  EXPECT_GT(arrow(21, Direction::right_down).below, 0);
  EXPECT_GT(arrow(21, Direction::right_down).right, 0);
  EXPECT_GT(arrow(21, Direction::left_down).below, 0);
  EXPECT_LT(arrow(21, Direction::left_down).right, 0);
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

TEST(NimbusLookTest, KeepsTheSignsOfADarkWindowVisible) {
  // What is tested: the triangle in the dark palette.
  // Success criteria: it is much lighter than the window.
  // Why it matters: a dark triangle on a dark window cannot be seen;
  //   then nothing would say that a button has a menu.
  const look::Palette palette = nimbuslook::nimbus_palette(true);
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
  nimbuslook::create_nimbus_look()->draw_arrow_shape(
      context, rect, {}, look::ArrowDirection::down, {}, 1);
  gfx::SkiaBackend backend;
  const auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    FAIL() << image.error().message;
  }
  EXPECT_GT(image->at(10, 10).g, image->at(1, 1).g + 80);
}

TEST(NimbusLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 24 with a
  //   line below, and an open title in it.
  // Success criteria: the measured ones: light above, the window's color below,
  // and
  //   a line; the open title is blue and has white text.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 24,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_border(context, rect, {}, BorderStyle::plain, {},
                                    look::Border::bottom);
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{4, 1, 40, 21};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  expect_column(bar(false), 22,
                {{.at = 0, .color = 0xF9FAFB},
                 {.at = 5, .color = 0xFDFDFD},
                 {.at = 11, .color = 0xEBEDF0},
                 {.at = 14, .color = 0xE2E4E8},
                 {.at = 22, .color = window_color},
                 {.at = 23, .color = 0x9297A1}},
                6);
  const test::Image open = bar(true);
  // the title lies from (4, 1) to (40, 21)
  expect_column(open, 22,
                {{.at = 1, .color = 0x39698A},
                 {.at = 20, .color = 0x39698A},
                 {.at = 22, .color = window_color}});
  expect_row(open, 10,
             {{.at = 4, .color = 0x39698A}, {.at = 39, .color = 0x39698A}});
  EXPECT_GT(open.at(41, 10).r, 0xD0);
  EXPECT_EQ(nimbuslook::create_nimbus_look()->menu_bar_item_text_color(
                nimbuslook::nimbus_palette(false)),
            color(0xFFFFFF));
}

TEST(NimbusLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 22, the mark of
  //   an item, and the triangle of a selected one with a submenu; the room for
  //   a shadow.
  // Success criteria: the measured ones: a dark line around a light menu whose
  //   first rows are lighter; the item is a blue bar inside that line, with a
  //   white check mark and a white triangle on it; there is no shadow.
  // Why it matters: the selected item is what a click chooses.
  const gfx::Color text = color(0xFFFFFF);
  const test::Image image =
      drawn(66, 60,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{0, 20, 66, 42};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {0, 20, 28, 42}, text, {});
              gfx::Rect arrow{52, 25, 64, 37};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, 1);
            });
  expect_column(image, 33,
                {{.at = 0, .color = 0x595959},
                 {.at = 1, .color = 0xFFFFFF},
                 {.at = 2, .color = 0xF4F5F7},
                 {.at = 3, .color = 0xF0F2F5},
                 {.at = 4, .color = 0xEDEFF2},
                 {.at = 19, .color = 0xEDEFF2},
                 {.at = 20, .color = 0x39698A},
                 {.at = 41, .color = 0x39698A},
                 {.at = 42, .color = 0xEDEFF2},
                 {.at = 59, .color = 0x595959}});
  expect_row(image, 10,
             {{.at = 0, .color = 0x595959}, {.at = 65, .color = 0x595959}});
  expect_row(image, 25,
             {{.at = 0, .color = 0x595959},
              {.at = 1, .color = 0x39698A},
              {.at = 64, .color = 0x39698A}});
  // the mark lies from (12, 26) to (22, 36)
  int mark = 0;
  for (std::int32_t y = 21; y < 41; y++) {
    for (std::int32_t x = 2; x < 28; x++) {
      const bool light = image.at(x, y).r > 0x80;
      mark += light ? 1 : 0;
      EXPECT_TRUE(!light || (x >= 11 && x <= 26 && y >= 25 && y <= 37))
          << x << ' ' << y;
    }
  }
  EXPECT_GE(mark, 14);
  int arrow = 0;
  for (std::int32_t y = 21; y < 41; y++) {
    for (std::int32_t x = 48; x < 64; x++) {
      arrow += image.at(x, y).r > 0x80 ? 1 : 0;
    }
  }
  EXPECT_GE(arrow, 10);
  EXPECT_EQ(nimbuslook::create_nimbus_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(NimbusLookTest, DropDownsAreButtonsWithATriangle) {
  // What is tested: a drop-down of widgets::MenuField of 100 x 25 at rest, with
  //   the focus, pressed and disabled.
  // Success criteria: the measured ones: the pixels of a button, whose right
  //   end is blue and has a black triangle of 7 x 5; a blue ring with the
  //   focus; faint when disabled.
  // Why it matters: the triangle is what tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(100, 25,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   gfx::Rect bar = rect.inset_by_copy(2, 2);
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   look.draw_menu_field_background(context, bar, base, true,
                                                   flags);
                 });
  };
  constexpr int tolerance = 8;
  const test::Image rest = field({});
  expect_column(rest, 30,
                {{.at = 1, .color = window_color},
                 {.at = 2, .color = 0x95989E},
                 {.at = 3, .color = 0xFBFBFC},
                 {.at = 11, .color = 0xDFE2E7},
                 {.at = 16, .color = 0xD6D9DF},
                 {.at = 21, .color = 0xEDF0F6},
                 {.at = 22, .color = 0x585B61}},
                tolerance);
  // the blue end begins at 81
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  const auto from = static_cast<std::int32_t>(97 - std::round(16 * factor));
  expect_column(rest, from + 2,
                {{.at = 2, .color = 0x62778A},
                 {.at = 3, .color = 0xF6F8FA},
                 {.at = 8, .color = 0xC0CFDB},
                 {.at = 15, .color = 0xA4B8CB},
                 {.at = 22, .color = 0x253A4D}},
                tolerance);
  expect_row(rest, 13, {{.at = from - 1, .color = 0xDDE0E5}}, tolerance);
  EXPECT_LT(rest.at(from, 13).g, 0xB4);
  int arrow = 0;
  for (std::int32_t y = 4; y < 21; y++) {
    for (std::int32_t x = from + 2; x < 96; x++) {
      arrow += rest.at(x, y).g < 0x60 ? 1 : 0;
    }
  }
  EXPECT_GE(arrow, 12);
  EXPECT_LE(arrow, 34);
  EXPECT_TRUE(is_near(field(ControlState::focused).at(30, 1), rgb(0x73A4D1)));
  EXPECT_LT(field(ControlState::clicked).at(30, 13).g, 0xC0);
  // the line goes around the blue end, too, whose corners are round
  expect_row(rest, 13,
             {{.at = 97, .color = 0x44596C}, {.at = 98, .color = window_color}},
             tolerance);
  EXPECT_GT(rest.at(97, 2).g, 0xC0);
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 2), rgb(0xCACDD3), 5));
  EXPECT_GT(disabled.at(from + 8, 12).g, 0x80);
}

TEST(NimbusLookTest, SpinnerButtonsAnswerTheMouse) {
  // What is tested: the two buttons of a spinner, 22 x 13 and 22 x 14 above
  //   each other, at rest, pressed as NewGUI's spinner says it (activated) and
  //   as other controls do (clicked), and disabled.
  // Success criteria: the measured ones: together a blue box with one gradient
  //   from top to bottom and a line in the middle, a triangle in each half; the
  //   pressed half is darker, but not a disabled one.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  using Direction = look::ArrowDirection;
  const auto spinner = [](ControlStateFlags upper) {
    return drawn(
        22, 27,
        [upper](const look::ControlLook& look, look::DrawContext& context,
                gfx::Rect& /*rect*/) {
          gfx::Rect above{0, 0, 22, 13};
          gfx::Rect below{0, 13, 22, 27};
          look.draw_stepper_button(context, above, {}, upper, Direction::up);
          look.draw_stepper_button(context, below, {}, {}, Direction::down);
        });
  };
  EXPECT_TRUE(nimbuslook::create_nimbus_look()->has_stepper());
  const test::Image rest = spinner({});
  expect_column(rest, 5,
                {{.at = 1, .color = window_color},
                 {.at = 2, .color = 0x62778A},
                 {.at = 3, .color = 0xF6F8FA},
                 {.at = 7, .color = 0xD8E1E9},
                 {.at = 11, .color = 0xBCCCD9},
                 {.at = 17, .color = 0xA4B9CC},
                 {.at = 24, .color = 0x253A4D},
                 {.at = 26, .color = window_color}},
                14);
  EXPECT_LT(rest.at(5, 12).g, 0x80);
  int above = 0;
  int below = 0;
  for (std::int32_t x = 6; x < 16; x++) {
    for (std::int32_t y = 4; y < 11; y++) {
      above += rest.at(x, y).g < 0x90 ? 1 : 0;
      below += rest.at(x, y + 12).g < 0x90 ? 1 : 0;
    }
  }
  EXPECT_GE(above, 6);
  EXPECT_GE(below, 6);
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    const test::Image image = spinner(held);
    EXPECT_LT(image.at(5, 10).g, rest.at(5, 10).g - 40);
    EXPECT_EQ(image.at(5, 17), rest.at(5, 17));
  }
  EXPECT_TRUE(is_near(
      spinner(ControlState::activated | ControlState::disabled).at(5, 10),
      rgb(0xD2D7DF), 5));
}

TEST(NimbusLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 27 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the measured ones: white with square corners, dark rows
  // at
  //   its upper edge and fainter lines at the others; a blue ring with the
  //   focus; almost the window's color when disabled; a red line when
  //   invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::vector<Row> rows;
    std::uint32_t side = 0;
    std::uint32_t inside = 0xFFFFFF;
    std::uint32_t around = window_color;
  };
  const std::vector<Row> measured{
      {.at = 2, .color = 0x8D8E8F},  {.at = 3, .color = 0xCBCBCC},
      {.at = 4, .color = 0xE5E5E6},  {.at = 5, .color = 0xFFFFFF},
      {.at = 23, .color = 0xFFFFFF}, {.at = 24, .color = 0xC0C0C1}};
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .rows = measured, .side = 0xB8B8B9},
      {.name = "focus",
       .flags = ControlState::focused,
       .rows = measured,
       .side = 0xB8B8B9,
       .around = 0x73A4D1},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::invalid,
       .rows = {{.at = 2, .color = 0xC7CACF},
                {.at = 3, .color = 0xD4D6DB},
                {.at = 4, .color = 0xD9DCE0},
                {.at = 5, .color = 0xDEE1E5}},
       .side = 0xCED0D4,
       .inside = 0xDEE1E5},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .rows = {{.at = 2, .color = 0xA92E22}, {.at = 24, .color = 0xA92E22}},
       .side = 0xA92E22}};
  constexpr int tolerance = 7;
  const auto look = nimbuslook::create_nimbus_look();
  const look::Palette palette = nimbuslook::nimbus_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 27,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    expect_column(image, 50, check.rows, tolerance);
    expect_row(image, 13,
               {{.at = 1, .color = check.around},
                {.at = 2, .color = check.side},
                {.at = 3, .color = check.inside},
                {.at = 97, .color = check.side}},
               tolerance);
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(check.around)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.inside)));
  }
}

TEST(NimbusLookTest, FramesGroups) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: the measured shadow that ends within 4 pixels, darkest
  // above,
  //   and the window's color inside; the content begins inside both; the label
  //   stands above the frame.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  expect_column(group, 30,
                {{.at = 0, .color = 0x939599},
                 {.at = 1, .color = 0xADB0B5},
                 {.at = 2, .color = 0xBEC1C6},
                 {.at = 3, .color = 0xCACED3},
                 {.at = 20, .color = window_color}},
                6);
  expect_row(group, 20,
             {{.at = 0, .color = 0xA9ACB1},
              {.at = 1, .color = 0xBDBFC5},
              {.at = 2, .color = 0xCACED3},
              {.at = 3, .color = 0xD2D4DA},
              {.at = 5, .color = window_color}},
             4);
  EXPECT_GE(inside.x0, 4);
  EXPECT_LE(inside.y1, 36);
  EXPECT_TRUE(nimbuslook::create_nimbus_look()
                  ->group_background(nimbuslook::nimbus_palette(false))
                  .has_value());
}

TEST(NimbusLookTest, LabelsOfGroupsAreBold) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: those of groups are bold, all others plain, as in Nimbus,
  //   whether a list is sorted by a column or not; the look wants the desktop's
  //   font.
  // Why it matters: a title that only becomes bold when chosen would move the
  //   others; without the font of its settings a program stands out on the
  //   desktop.
  const auto look = nimbuslook::create_nimbus_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(nimbuslook::nimbus_palette(false)),
            color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(NimbusLookTest, FillsSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is blue from edge to edge, its text
  //   white; the mouse marks nothing; every list is white, the sidebars
  //   too.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = nimbuslook::create_nimbus_look();
  const look::Palette palette = nimbuslook::nimbus_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(0x39698A)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(0x39698A)));
    EXPECT_TRUE(is_near(image.at(99, 21), rgb(0x39698A)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 0), rgb(window_color)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(NimbusLookTest, TurnsTheHandleOfATree) {
  // What is tested: the sign of an open and of a closed row in 16 x 16, and of
  //   a selected one.
  // Success criteria: a gray triangle that points down when open and to the
  //   right when closed; a light one on a selected row.
  // Why it matters: where it points is what says whether a row has more to
  //   show.
  const auto latch = [](bool expanded, ControlStateFlags flags) {
    return drawn(16, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_list_latch(context, rect, {}, expanded, flags,
                                        look::ListKind::outline);
                 });
  };
  // where the triangle has more of its pixels: at its base
  const Balance open = balance_of(latch(true, {}), 16, 16);
  EXPECT_GT(open.count, 10);
  EXPECT_LT(open.below, 0);
  const Balance closed = balance_of(latch(false, {}), 16, 16);
  EXPECT_LT(closed.right, 0);
  EXPECT_LT(latch(true, {}).at(8, 7).g, 0x70);
  EXPECT_GT(latch(true, ControlState::activated).at(8, 7).g, 0xF0);
}

TEST(NimbusLookTest, ColumnTitlesAreButtons) {
  // What is tested: the title of a column of 80 x 22 at rest and pressed, and
  //   the lines between two titles and below them.
  // Success criteria: the measured gradient with a line at the right and one
  //   below; the color of a pressed button when pressed; the same lines
  //   between two and below.
  // Why it matters: a click on it sorts the list, and nothing but the surface
  //   and the answer to the click says so.
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 22,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  const test::Image rest = title({});
  expect_column(rest, 40,
                {{.at = 0, .color = 0xFBFBFC}, {.at = 21, .color = 0x747980}},
                6);
  EXPECT_LT(rest.at(40, 13).g, rest.at(40, 1).g);
  EXPECT_TRUE(is_near(rest.at(79, 10), rgb(0x878C93)));
  EXPECT_LT(title(ControlState::clicked).at(40, 12).g, 0xC0);
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 3,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 1), rgb(window_color)));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(0x878C93)));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 1), rgb(window_color)));
  EXPECT_TRUE(is_near(below.at(1, 2), rgb(0x747980)));
}

TEST(NimbusLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: the measured 27, 25, 27, 29 and 18 pixels and 34 x 18
  // times
  //   the font's size over 12, rounded; text fields have room for their line
  //   inside the shadow at their edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = nimbuslook::create_nimbus_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(27 * factor));
  EXPECT_GE(height(look::ControlKind::menu_field), std::round(25 * factor));
  EXPECT_GE(height(look::ControlKind::text_control), std::round(27 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(29 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(18 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(34 * factor), std::round(18 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 5);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(NimbusLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = nimbuslook::create_nimbus_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = nimbuslook::nimbus_palette(false);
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
