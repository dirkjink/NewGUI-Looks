// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfusionlook/fusion_look.hpp>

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
#include <tuple>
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
  const look::Palette palette = fusionlook::fusion_palette(dark);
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
  draw(*fusionlook::create_fusion_look(), context, rect);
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

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 24,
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

TEST(FusionLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_fusion_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "fusion",
  //   the name "Fusion" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(fusionlook::register_fusion_look(registry).has_value());
  const auto again = fusionlook::register_fusion_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(fusionlook::fusion_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "fusion");
  EXPECT_EQ(info.display_name, "Fusion");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(FusionLookTest, SuppliesTheColorsOfFusion) {
  // What is tested: fusion_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the colors Fusion has where no desktop names others;
  //   the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = fusionlook::fusion_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xEFEFEF},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::control_border, .color = 0xABABAB},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x308CC6},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_item_text, .color = 0x000000},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x308CC6},
        Expected{.role = ColorRole::menu_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::status_bar, .color = 0x308CC6},
        Expected{.role = ColorRole::keyboard_navigation, .color = 0x26709E},
        Expected{.role = ColorRole::window_border, .color = 0x1B4E6E},
        Expected{.role = ColorRole::window_tab, .color = 0x308CC6},
        Expected{.role = ColorRole::window_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::window_inactive_border, .color = 0x989898},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0xEFEFEF},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xFFFFDC},
        Expected{.role = ColorRole::link_text, .color = 0x0000FF}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      fusionlook::create_fusion_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(FusionLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text, and of 3 : 1 on what is chosen and for links, as
  //   Fusion's own blue has; what it stands on is darker.
  // Why it matters: a role that kept its light color would be dark text on a
  //   dark window.
  const look::Palette palette = fusionlook::fusion_palette(true);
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

TEST(FusionLookTest, FollowsAnotherAccent) {
  // What is tested: fusion_palette() with a dark green accent, a light
  //   yellow one and an invalid one.
  // Success criteria: progress bars, title bars and what is chosen are the
  //   accent, with white text on the green and black text on the yellow; the
  //   bars of a list let their text through; windows and menus keep their
  //   colors; the invalid color (a NaN) gives Fusion's own.
  // Why it matters: text in the color of what it stands on could not be read, a
  //   NaN would draw nothing.
  const gfx::Color accent = color(0x2A6A04);
  const look::Palette own = fusionlook::fusion_palette(false);
  const look::Palette palette = fusionlook::fusion_palette(false, accent);
  const look::Palette yellow =
      fusionlook::fusion_palette(false, color(0xF9E440));
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::list_selected_item_text), color(0xFFFFFF));
  EXPECT_EQ(yellow.get(ColorRole::list_selected_item_text), color(0x000000));
  EXPECT_LT(palette.get(ColorRole::control_highlight).a, 0.6F);
  EXPECT_EQ(palette.get(ColorRole::control_highlight).g, accent.g);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::control_border, ColorRole::window_inactive_tab}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      fusionlook::fusion_palette(false, broken).get(ColorRole::status_bar),
      own.get(ColorRole::status_bar));
}

TEST(FusionLookTest, DrawsButtonsAsFusion) {
  // What is tested: a button of 80 x 24 in every state: rows of pixels from
  //   its upper to its lower line, the pixels at its left side, and a corner.
  // Success criteria: the measured ones: a gradient inside a line and a
  //   lighter one, round corners; lighter under the mouse; one darker color
  //   when pressed or on; a blue line with the focus, and a blue surface too
  //   for the default button; a lighter line when disabled.
  // Why it matters: these are the measured pixels; a change of a rule would
  //   change every control unnoticed.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::array<std::uint32_t, 6> rows;
  };
  constexpr std::uint32_t line = 0xABABAB;
  constexpr std::uint32_t blue = 0x26709E;
  constexpr std::uint32_t faint = 0xC4C4C4;
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .rows = {line, 0xFDFDFD, 0xFDFDFD, 0xF4F4F4, 0xEEEEEE, line}},
      {.name = "hover",
       .flags = ControlState::hover,
       .rows = {line, 0xFEFEFE, 0xFEFEFE, 0xFAFAFA, 0xF7F7F7, line}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .rows = {line, 0xDFDFDF, 0xDBDBDB, 0xDBDBDB, 0xDFDFDF, line}},
      {.name = "on",
       .flags = ControlState::activated,
       .rows = {line, 0xDFDFDF, 0xDBDBDB, 0xDBDBDB, 0xDFDFDF, line}},
      {.name = "focus",
       .flags = ControlState::focused,
       .rows = {blue, 0xFDFDFD, 0xFDFDFD, 0xF4F4F4, 0xEEEEEE, blue}},
      {.name = "default",
       .flags = ControlState::default_button,
       .rows = {blue, 0xFCFCFD, 0xFAFBFC, 0xE9EEF2, 0xDDE5EA, blue}},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::hover,
       .rows = {faint, 0xFDFDFD, 0xFDFDFD, 0xF4F4F4, 0xEEEEEE, faint}}};
  constexpr std::array<std::int32_t, 6> places{0, 1, 2, 12, 22, 23};
  constexpr int tolerance = 3;
  for (const Case& check : cases) {
    const test::Image image = button(check.flags);
    for (std::size_t i = 0; i < places.size(); i++) {
      SCOPED_TRACE(testing::Message() << check.name << ' ' << places.at(i));
      EXPECT_TRUE(is_near(image.at(40, places.at(i)), rgb(check.rows.at(i)),
                          tolerance));
    }
  }
  const test::Image rest = button({});
  EXPECT_TRUE(is_near(rest.at(0, 12), rgb(line)));
  EXPECT_TRUE(is_near(rest.at(1, 12), rgb(0xF6F6F6)));
  EXPECT_TRUE(is_near(rest.at(2, 12), rgb(0xF5F5F5)));
  EXPECT_TRUE(is_near(rest.at(79, 12), rgb(line)));
  // the corner is round
  EXPECT_GT(rest.at(0, 0).g, 0xD0);
  EXPECT_GT(rest.at(79, 23).g, 0xD0);
}

TEST(FusionLookTest, DrawsButtonsInDarkColors) {
  // What is tested: the same button in the dark palette, at rest, pressed and
  //   the default one.
  // Success criteria: the measured pixels.
  // Why it matters: the colors of both schemes follow from the same rules; a
  //   rule that only fits light colors would be seen here.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::array<std::uint32_t, 6> rows;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .rows = {0x242424, 0x5C5C5C, 0x464646, 0x404040, 0x525252, 0x242424}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .rows = {0x242424, 0x4F4F4F, 0x373737, 0x373737, 0x4F4F4F, 0x242424}},
      {.name = "default",
       .flags = ControlState::default_button,
       .rows = {0x26709E, 0x5B656B, 0x454F56, 0x3F484F, 0x51595E, 0x26709E}}};
  constexpr std::array<std::int32_t, 6> places{0, 1, 2, 12, 22, 23};
  constexpr int tolerance = 4;
  for (const Case& check : cases) {
    const test::Image image = button(check.flags, true);
    for (std::size_t i = 0; i < places.size(); i++) {
      SCOPED_TRACE(testing::Message() << check.name << ' ' << places.at(i));
      EXPECT_TRUE(is_near(image.at(40, places.at(i)), rgb(check.rows.at(i)),
                          tolerance));
    }
  }
}

TEST(FusionLookTest, KeepsRoomForASignOnANarrowButton) {
  // What is tested: a button of 24 x 24, as beside NewGUI's color control, and
  //   one that has the focus but is disabled.
  // Success criteria: at least half of the width is left; no blue line on the
  //   disabled one.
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
              rgb(0xC4C4C4)));
}

TEST(FusionLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the line of any button
  //   under the mouse, its darker color when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xEFEFEF);
  EXPECT_TRUE(is_near(button(flat).at(40, 0), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 0),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 0), rgb(0xABABAB)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 13), rgb(0xDBDBDB)));
}

TEST(FusionLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 14, off, on, between on and
  //   off, pressed, disabled and with the focus.
  // Success criteria: the measured pixels: a white box in a line with a darker
  //   row at the top, a black check mark whose lowest point is at (5, 11), a
  //   gray square between on and off; a white disk with a dark dot of 6; gray
  //   when pressed; the window's color and a gray sign when disabled; a blue
  //   line with the focus.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(14, 14,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  constexpr int tolerance = 4;
  const ControlStateFlags on = ControlState::activated;
  const Rgba8 white = rgb(0xFFFFFF);
  const Rgba8 window = rgb(0xEFEFEF);
  const Rgba8 blue = rgb(0x26709E);
  const test::Image off = mark(false, {});
  EXPECT_TRUE(is_near(off.at(7, 0), rgb(0xBCBCBC), tolerance));
  EXPECT_TRUE(is_near(off.at(7, 13), rgb(0xBCBCBC), tolerance));
  EXPECT_TRUE(is_near(off.at(7, 1), rgb(0xF0F0F0), tolerance));
  EXPECT_TRUE(is_near(off.at(7, 2), white));
  EXPECT_TRUE(is_near(off.at(7, 12), white));
  const test::Image ticked = mark(false, on);
  EXPECT_TRUE(is_near(ticked.at(7, 3), white, tolerance));
  EXPECT_LT(ticked.at(7, 7).g, 0x40);
  EXPECT_LT(ticked.at(7, 8).g, 0x40);
  EXPECT_LT(ticked.at(9, 4).g, 0x60);
  EXPECT_LT(ticked.at(5, 10).g, 0x60);
  EXPECT_TRUE(is_near(ticked.at(3, 3), white, tolerance));
  EXPECT_TRUE(is_near(ticked.at(10, 10), white, tolerance));
  const test::Image disabled = mark(false, on | ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(7, 3), window, tolerance));
  EXPECT_TRUE(is_near(disabled.at(7, 8), rgb(0x9E9E9E), 24));
  const test::Image between = mark(false, ControlState::partially_activated);
  EXPECT_LT(between.at(7, 2).g, 0x50);
  EXPECT_TRUE(is_near(between.at(7, 3), rgb(0xA0A0A0), tolerance));
  EXPECT_TRUE(is_near(between.at(7, 10), rgb(0x7D7D7D), tolerance));
  EXPECT_TRUE(is_near(mark(false, ControlState::clicked).at(7, 6),
                      rgb(0xD8D8D8), tolerance));
  EXPECT_TRUE(is_near(mark(false, ControlState::focused).at(7, 0), blue));

  const test::Image round = mark(true, {});
  EXPECT_TRUE(is_near(round.at(0, 0), window));
  EXPECT_TRUE(is_near(round.at(13, 13), window));
  EXPECT_LT(round.at(7, 0).g, 0xC0);
  EXPECT_TRUE(is_near(round.at(7, 7), white));
  const test::Image chosen = mark(true, on);
  EXPECT_TRUE(is_near(chosen.at(7, 7), rgb(0x4B4B4B), tolerance));
  EXPECT_TRUE(is_near(chosen.at(7, 2), white));
  EXPECT_TRUE(is_near(chosen.at(2, 7), white));
  EXPECT_TRUE(is_near(mark(true, on | ControlState::disabled).at(7, 7),
                      rgb(0xB6B6B6), 24));
  EXPECT_TRUE(is_near(mark(true, ControlState::clicked).at(7, 7), rgb(0xD8D8D8),
                      tolerance));
  EXPECT_LT(mark(true, ControlState::focused).at(7, 0).r, 0x60);
}

TEST(FusionLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color; the same of a pressed button, and of a disabled button and a
  //   disabled check box that are on.
  // Success criteria: drawn once each; both colors as given, the measured gray
  //   when disabled, whether on or not; the text's color for the control.
  // Why it matters: the gray is how one sees that a control cannot be used;
  //   a label that ignored its color would vanish on what is chosen.
  const OneGlyphText text;
  const look::Palette palette = fusionlook::fusion_palette(false);
  const gfx::Color black = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = fusionlook::create_fusion_look();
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
       .expected = 0xBEBEBE},
      {.name = "pressed",
       .flags = ControlState::is_control | ControlState::clicked,
       .ink = &black,
       .expected = 0x000000},
      {.name = "disabled and on",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = &black,
       .expected = 0xBEBEBE},
      {.name = "check box",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = nullptr,
       .expected = 0xBEBEBE},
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

TEST(FusionLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xEFEFEF)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(FusionLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 40 x 20, off and on.
  // Success criteria: off, a knob with the surface of a button is at the left
  //   and the color of a slider's bar beside it; on, the knob is at the right
  //   and the rest has the color of a progress bar.
  // Why it matters: NewGUI has this control and Fusion has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_GT(off.at(10, 10).r, 0xF0);
  EXPECT_TRUE(is_near(off.at(19, 10), rgb(0xABABAB)));
  EXPECT_LT(off.at(30, 10).r, 0xE0);
  const test::Image on = toggle(ControlState::activated);
  EXPECT_GT(on.at(10, 10).b, on.at(10, 10).r + 80);
  EXPECT_GT(on.at(30, 10).r, 0xF0);
}

TEST(FusionLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 100 x 24 filled to 40, one whose
  //   position lies beyond its end, and one in dark colors.
  // Success criteria: the measured box, 20 high in the middle, white with a
  //   darker first row; up to the position the measured blue gradient in a
  //   darker line, which is that of the other controls in dark colors; the
  //   color never leaves the box.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, bool dark) {
    return drawn(
        100, 24,
        [position](const look::ControlLook& look, look::DrawContext& context,
                   gfx::Rect& rect) {
          look.draw_status_bar(context, rect, {},
                               context.palette.get(ColorRole::status_bar),
                               position);
        },
        dark);
  };
  constexpr int tolerance = 4;
  const test::Image part = progress(40, false);
  EXPECT_TRUE(is_near(part.at(20, 1), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(part.at(20, 2), rgb(0x22648D)));
  EXPECT_TRUE(is_near(part.at(20, 3), rgb(0x60B8F0), 5));
  EXPECT_TRUE(is_near(part.at(20, 4), rgb(0x39A5E9), tolerance));
  EXPECT_TRUE(is_near(part.at(20, 12), rgb(0x3598D8), tolerance));
  EXPECT_TRUE(is_near(part.at(20, 19), rgb(0x318FCA), tolerance));
  EXPECT_TRUE(is_near(part.at(20, 20), rgb(0x59A3D3), tolerance));
  EXPECT_TRUE(is_near(part.at(20, 21), rgb(0x22648D)));
  EXPECT_TRUE(is_near(part.at(20, 22), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(part.at(39, 12), rgb(0x22648D)));
  EXPECT_TRUE(is_near(part.at(70, 2), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(part.at(70, 3), rgb(0xEDEDED)));
  EXPECT_TRUE(is_near(part.at(40, 12), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(part.at(99, 12), rgb(0xABABAB)));
  const test::Image full = progress(1e6F, false);
  EXPECT_TRUE(is_near(full.at(99, 12), rgb(0x22648D)));
  EXPECT_TRUE(is_near(progress(40, true).at(20, 2), rgb(0x242424)));
}

TEST(FusionLookTest, SlidersMoveAThumbOnATrack) {
  // What is tested: a slider's bar of 100 x 7 in a view of 120 x 27, with the
  //   look's color and with the blue before the value at 40 percent,
  //   horizontal and vertical, with the focus and disabled, and its thumb of
  //   15 x 15.
  // Success criteria: the measured track of 5 with its gradient; up to the
  //   value, from below when vertical, the measured blue; a light thumb of 13
  //   with the line of a button, which is blue with the focus; gray instead of
  //   blue when disabled.
  // Why it matters: the thumb is the slider's value; its line says which slider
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
          look.draw_slider_bar(
              context, rect.inset_by_copy(10, 10), {},
              filled ? context.palette.get(ColorRole::status_bar) : bar, bar,
              0.4F, flags, orientation);
          gfx::Rect thumb =
              horizontal ? gfx::Rect{42, 6, 57, 21} : gfx::Rect{6, 62, 21, 77};
          look.draw_slider_thumb(context, thumb, {}, flags, orientation);
        });
  };
  constexpr int tolerance = 5;
  const test::Image plain = slider(true, false, {});
  // the track lies from (10, 11) to (110, 16)
  EXPECT_TRUE(is_near(plain.at(80, 10), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(plain.at(80, 11), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(plain.at(80, 12), rgb(0xD5D5D5), tolerance));
  EXPECT_TRUE(is_near(plain.at(80, 14), rgb(0xE0E0E0), tolerance));
  EXPECT_TRUE(is_near(plain.at(80, 15), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(plain.at(80, 16), rgb(0xEFEFEF)));
  // the thumb lies from (43, 7) to (56, 20)
  EXPECT_TRUE(is_near(plain.at(49, 6), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(plain.at(49, 7), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(plain.at(43, 13), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(plain.at(55, 13), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(plain.at(49, 19), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(plain.at(49, 8), rgb(0xFFFFFF)));
  EXPECT_GT(plain.at(49, 13).r, 0xF8);
  const test::Image across = slider(true, true, {});
  EXPECT_TRUE(is_near(across.at(30, 11), rgb(0x22648D)));
  EXPECT_TRUE(is_near(across.at(30, 13), rgb(0x38A1E3), 10));
  EXPECT_TRUE(is_near(across.at(30, 15), rgb(0x22648D)));
  EXPECT_LT(across.at(70, 13).b, 0xF0);
  EXPECT_GT(across.at(70, 13).r, 0xD0);
  const test::Image upright = slider(false, true, {});
  EXPECT_LT(upright.at(13, 100).r, 0x60);
  EXPECT_GT(upright.at(13, 40).r, 0xD0);
  EXPECT_TRUE(is_near(slider(true, false, ControlState::focused).at(49, 7),
                      rgb(0x26709E)));
  const Rgba8 gray = slider(true, true, ControlState::disabled).at(30, 13);
  EXPECT_LE(std::abs(gray.b - gray.r), 2);

  const auto look = fusionlook::create_fusion_look();
  const auto size = look->slider_thumb_size(text::TextSystem::get_default(),
                                            layout::Orientation::horizontal);
  if (!size.has_value()) {
    FAIL() << "the look names no size";
  }
  EXPECT_EQ(*size, (gfx::Size{15, 15}));
}

TEST(FusionLookTest, PutsTheMarksOfASliderBesideItsThumb) {
  // What is tested: the marks of a slider's bar of 101 x 7, eleven above and
  //   below, and a million of them.
  // Success criteria: 4 long, right outside the room of the thumb,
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
  // the thumb lies from 7 to 22
  for (const std::int32_t y : {3, 6, 22, 25}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(0xABABAB)));
    EXPECT_TRUE(is_near(few.at(1, y), rgb(0xEFEFEF)));
    EXPECT_TRUE(is_near(few.at(99, y), rgb(0xEFEFEF)));
    EXPECT_TRUE(is_near(few.at(100, y), rgb(0xABABAB)));
  }
  EXPECT_TRUE(is_near(few.at(0, 7), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(few.at(0, 21), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(few.at(5, 24), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(marks(1000000).at(0, 24), rgb(0xABABAB)));
}

TEST(FusionLookTest, KeepsTheFocusInsideATab) {
  // What is tested: the selected tab of 60 x 26 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ by a blue frame inside the tab, and not in
  //   the 3 pixels next to its page or at its outer edge.
  // Why it matters: a line there would look like a part of the page's edge.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const std::int32_t width = level ? 60 : 26;
    const std::int32_t height = level ? 26 : 60;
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
        EXPECT_GE(from_page(x, y), 3) << x << ' ' << y;
        EXPECT_LE(from_page(x, y), 21) << x << ' ' << y;
        EXPECT_GT(focused.at(x, y).b, focused.at(x, y).r);
        ++changed;
      }
    }
    EXPECT_EQ(changed, 52 * 19);
  }
}

TEST(FusionLookTest, FillsTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the measured ones, whatever the side: the selected one
  //   is light up to the page, whose edge has the same color; the other one is
  //   darker, begins 2 lower and ends at the page's line.
  // Why it matters: tabs can be at any side of their page; nothing but the
  //   height and the color say which is selected.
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
    const Rgba8 window = rgb(0xEFEFEF);
    const Rgba8 page = rgb(0xFBFBFB);
    const Rgba8 other = rgb(0xE8E8E8);
    const Rgba8 line = rgb(0xABABAB);
    const test::Image selected = tab(true);
    EXPECT_TRUE(is_near(at_depth(selected, 0), line));
    for (const std::int32_t depth : {1, 2, 20, 37, 38, 39}) {
      EXPECT_TRUE(is_near(at_depth(selected, depth), page)) << depth;
    }
    const test::Image behind = tab(false);
    EXPECT_TRUE(is_near(at_depth(behind, 0), window));
    EXPECT_TRUE(is_near(at_depth(behind, 1), window));
    EXPECT_TRUE(is_near(at_depth(behind, 2), line));
    EXPECT_TRUE(is_near(at_depth(behind, 3), rgb(0xEBEBEB)));
    EXPECT_TRUE(is_near(at_depth(behind, 20), other));
    EXPECT_TRUE(is_near(at_depth(behind, 37), other));
    EXPECT_TRUE(is_near(at_depth(behind, 38), line));
    EXPECT_TRUE(is_near(at_depth(behind, 39), page));
  }
}

TEST(FusionLookTest, LaysTheThumbIntoATrough) {
  // What is tested: a scroll bar of 14 x 120 and one of 120 x 14 with a thumb
  //   from 30 to 70, at rest and with nothing to scroll.
  // Success criteria: the measured ones: a gray trough with a line and a darker
  //   one at the left or above; the thumb is lighter and has a line and a
  //   gradient across the bar; with nothing to scroll the whole bar looks like
  //   the thumb.
  // Why it matters: the length of the thumb says how much there is to see.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 14 : 120, upright ? 120 : 14,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          if (!flags.has(ControlState::disabled)) {
            gfx::Rect thumb =
                upright ? gfx::Rect{1, 30, 13, 70} : gfx::Rect{30, 1, 70, 13};
            look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                       look::KnobStyle::none);
          }
        });
  };
  constexpr int tolerance = 5;
  const test::Image upright = bar(true, {});
  const test::Image across = bar(false, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             std::uint32_t expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), rgb(expected), tolerance));
    EXPECT_TRUE(is_near(across.at(along, depth), rgb(expected), tolerance));
  };
  expect_at(0, 21, 0xC0C0C0);
  expect_at(1, 21, 0xDDDDDD);
  expect_at(2, 21, 0xE6E6E6);
  expect_at(12, 21, 0xE6E6E6);
  expect_at(13, 21, 0xD9D9D9);
  expect_at(7, 30, 0xC0C0C0);
  expect_at(0, 40, 0xC4C4C4);
  expect_at(1, 40, 0xFDFDFD);
  expect_at(7, 40, 0xF8F8F8);
  expect_at(12, 40, 0xF4F4F4);
  expect_at(13, 40, 0xC0C0C0);
  expect_at(7, 69, 0xC0C0C0);
  expect_at(7, 71, 0xE6E6E6);
  const test::Image full = bar(true, ControlState::disabled);
  for (const std::int32_t y : {21, 60, 99}) {
    EXPECT_TRUE(is_near(full.at(7, y), rgb(0xF8F8F8), tolerance)) << y;
  }
  EXPECT_TRUE(fusionlook::create_fusion_look()->has_scroll_bar_arrows());
}

TEST(FusionLookTest, PointsTheButtonsOfAScrollBar) {
  // What is tested: the button at the end of a scroll bar, 12 x 12 inside the
  //   bar's line, in every direction, at rest, pressed and disabled.
  // Success criteria: a box over that line with a dark triangle of 8 x 4, whose
  //   base, which has more pixels, lies on the side it does not point to; one
  //   color when pressed; a light triangle when disabled.
  // Why it matters: it says where a click scrolls, and that it does.
  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    const bool upright =
        direction == Direction::up || direction == Direction::down;
    return drawn(14, 14,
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
    for (std::int32_t y = 0; y < 14; y++) {
      for (std::int32_t x = 0; x < 14; x++) {
        if (image.at(x, y).g < 0x70) {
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
    // rows of 8, 6, 4 and 2 pixels but for the slanting sides
    EXPECT_GE(half.all, 10);
    EXPECT_LE(half.all, 20);
  }
  const test::Image rest = end(Direction::down, {}, false);
  EXPECT_TRUE(is_near(rest.at(0, 3), rgb(0xC4C4C4), 5));
  EXPECT_TRUE(is_near(rest.at(2, 11), rgb(0xFBFBFB)));
  const test::Image pressed = end(Direction::down, {}, true);
  EXPECT_TRUE(is_near(pressed.at(2, 11), pressed.at(11, 11)));
  EXPECT_LT(pressed.at(2, 11).g, rest.at(2, 11).g);
  EXPECT_EQ(dark_in(end(Direction::down, ControlState::disabled, true)).all, 0);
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
      if (!is_near(image.at(x, y), rgb(0xEFEFEF))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

TEST(FusionLookTest, PointsTrianglesWhereAsked) {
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
              look.draw_arrow_shape(context, rect, color(0xEFEFEF),
                                    Direction::down, {}, 1);
            });
  EXPECT_LT(beside_color.at(10, 10).g, 0x70);
  EXPECT_GE(arrow(3, Direction::down).count, 2);
}

TEST(FusionLookTest, KeepsTheSignsOfADarkWindowVisible) {
  // What is tested: the triangle in the dark palette.
  // Success criteria: it is much lighter than the window.
  // Why it matters: a dark triangle on a dark window cannot be seen;
  //   then nothing would say that a button has a menu.
  const look::Palette palette = fusionlook::fusion_palette(true);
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
  fusionlook::create_fusion_look()->draw_arrow_shape(
      context, rect, {}, look::ArrowDirection::down, {}, 1);
  gfx::SkiaBackend backend;
  const auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    FAIL() << image.error().message;
  }
  EXPECT_GT(image->at(10, 10).g, image->at(1, 1).g + 80);
}

TEST(FusionLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 20 with a
  //   line below, and an open title in it.
  // Success criteria: the measured ones: the window's color with a light line
  //   below it; the open title is blue inside a darker line and has white
  //   text.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 20,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_border(context, rect, {}, BorderStyle::plain, {},
                                    look::Border::bottom);
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{4, 1, 40, 17};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  const test::Image closed = bar(false);
  EXPECT_TRUE(is_near(closed.at(22, 0), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(closed.at(22, 18), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(closed.at(22, 19), rgb(0xD6D6D6)));
  const test::Image open = bar(true);
  // the title lies from (4, 1) to (40, 17)
  EXPECT_TRUE(is_near(open.at(22, 1), rgb(0x26709E)));
  EXPECT_TRUE(is_near(open.at(4, 8), rgb(0x26709E)));
  EXPECT_TRUE(is_near(open.at(22, 2), rgb(0x308CC6)));
  EXPECT_TRUE(is_near(open.at(39, 8), rgb(0x26709E)));
  EXPECT_TRUE(is_near(open.at(22, 16), rgb(0x26709E)));
  EXPECT_EQ(fusionlook::create_fusion_look()->menu_bar_item_text_color(
                fusionlook::fusion_palette(false)),
            color(0xFFFFFF));
}

TEST(FusionLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 22, the mark of
  //   an item, and the triangle of a selected one with a submenu; the room for
  //   a shadow.
  // Success criteria: the measured ones: a gray line around a white menu; the
  //   item is a blue bar inside a darker line; a white check box of 14 with a
  //   black mark and a light triangle on it; there is no shadow.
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
  for (const auto& [x, y, expected] :
       std::vector<std::tuple<std::int32_t, std::int32_t, std::uint32_t>>{
           {33, 0, 0xABABAB},
           {33, 1, 0xFFFFFF},
           {33, 59, 0xABABAB},
           {0, 10, 0xABABAB},
           {65, 10, 0xABABAB},
           {33, 19, 0xFFFFFF},
           {33, 20, 0x26709E},
           {33, 21, 0x308CC6},
           {33, 40, 0x308CC6},
           {33, 41, 0x26709E},
           {33, 42, 0xFFFFFF},
           {0, 25, 0xABABAB},
           {1, 25, 0x26709E},
           {2, 25, 0x308CC6},
           // the check box, from (8, 24) to (22, 38)
           {7, 31, 0x308CC6},
           {10, 27, 0xFFFFFF},
           {18, 34, 0xFFFFFF},
           {22, 31, 0x308CC6}}) {
    EXPECT_TRUE(is_near(image.at(x, y), rgb(expected))) << x << ' ' << y;
  }
  EXPECT_LT(image.at(15, 31).g, 0x40);
  int arrow = 0;
  for (std::int32_t y = 21; y < 41; y++) {
    for (std::int32_t x = 48; x < 64; x++) {
      arrow += image.at(x, y).r > 0x80 ? 1 : 0;
    }
  }
  EXPECT_GE(arrow, 10);
  EXPECT_EQ(fusionlook::create_fusion_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(FusionLookTest, DropDownsAreButtonsWithATriangle) {
  // What is tested: a drop-down of widgets::MenuField of 100 x 24 at rest, with
  //   the focus, pressed and disabled.
  // Success criteria: the measured ones: the pixels of a button, and at the
  //   right end a triangle of 8 x 4; a blue line with the focus; a lighter
  //   line and triangle when disabled.
  // Why it matters: the triangle is what tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(100, 24,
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
  EXPECT_TRUE(is_near(rest.at(30, 0), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(rest.at(30, 1), rgb(0xFDFDFD)));
  EXPECT_TRUE(is_near(rest.at(30, 12), rgb(0xF4F4F4)));
  EXPECT_TRUE(is_near(rest.at(30, 22), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(rest.at(30, 23), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(rest.at(99, 12), rgb(0xABABAB)));
  int arrow = 0;
  for (std::int32_t y = 2; y < 22; y++) {
    for (std::int32_t x = 76; x < 98; x++) {
      arrow += rest.at(x, y).g < 0x70 ? 1 : 0;
    }
  }
  EXPECT_GE(arrow, 10);
  EXPECT_LE(arrow, 20);
  EXPECT_LT(rest.at(87, 11).g, 0x70);
  EXPECT_TRUE(is_near(field(ControlState::focused).at(30, 0), rgb(0x26709E)));
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(30, 12), rgb(0xDBDBDB)));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 0), rgb(0xC4C4C4)));
  EXPECT_GT(disabled.at(87, 11).g, 0xC0);
}

TEST(FusionLookTest, SpinnerButtonsAnswerTheMouse) {
  // What is tested: a spinner's button of 20 x 24 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled; the area it leaves for its sign.
  // Success criteria: a button, which is darker in both ways of pressing but
  //   not when disabled; the sign's area is what is inside.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect sign{};
  const auto spinner = [&sign](ControlStateFlags flags) {
    return drawn(20, 24,
                 [flags, &sign](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::all_borders);
                   sign = rect;
                 });
  };
  const Rgba8 surface = rgb(0xF4F4F4);
  EXPECT_TRUE(is_near(spinner({}).at(10, 0), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(spinner({}).at(10, 12), surface));
  EXPECT_EQ(sign, (gfx::Rect{1, 1, 19, 23}));
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    EXPECT_TRUE(is_near(spinner(held).at(10, 12), rgb(0xDBDBDB)));
  }
  EXPECT_TRUE(is_near(
      spinner(ControlState::activated | ControlState::disabled).at(10, 12),
      surface));
}

TEST(FusionLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 24 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the measured ones: white inside a line with round
  //   corners and a darker first row; a blue line with a light blue one inside
  //   it with the focus; the window's color when disabled; a red line when
  //   invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line = 0xABABAB;
    std::uint32_t first = 0xEDEDED;
    std::uint32_t beside = 0xFFFFFF;
    std::uint32_t inside = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x26709E,
       .first = 0xCDD9DF,
       .beside = 0xDDE9F0},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::invalid,
       .first = 0xDEDEDE,
       .beside = 0xEFEFEF,
       .inside = 0xEFEFEF},
      {.name = "invalid", .flags = ControlState::invalid, .line = 0xB00020}};
  constexpr int tolerance = 4;
  const auto look = fusionlook::create_fusion_look();
  const look::Palette palette = fusionlook::fusion_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 24,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(0, 12), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(50, 23), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(99, 12), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(check.first), tolerance));
    EXPECT_TRUE(is_near(image.at(1, 12), rgb(check.beside), tolerance));
    EXPECT_TRUE(is_near(image.at(50, 22), rgb(check.beside), tolerance));
    EXPECT_TRUE(is_near(image.at(50, 12), rgb(check.inside)));
    // the corner is round
    EXPECT_FALSE(is_near(image.at(0, 0), rgb(check.line), 20));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.inside)));
  }
}

TEST(FusionLookTest, FramesGroups) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: the measured light line and the slightly darker color
  //   inside it; the content begins inside both.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), rgb(0xD7D7D7), 4));
  EXPECT_TRUE(is_near(group.at(30, 20), rgb(0xECECEC)));
  EXPECT_TRUE(is_near(group.at(59, 20), rgb(0xD7D7D7), 4));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);
}

TEST(FusionLookTest, LabelsArePlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain, as Fusion's labels are, whether a list is
  //   sorted by a column or not; the look wants the desktop's font.
  // Why it matters: a title that only becomes bold when chosen would move the
  //   others; without the font of its settings a program stands out on the
  //   desktop.
  const auto look = fusionlook::create_fusion_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(fusionlook::fusion_palette(false)),
            color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(FusionLookTest, FillsSelectedRows) {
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
  const auto look = fusionlook::create_fusion_look();
  const look::Palette palette = fusionlook::fusion_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(0x308CC6)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(0x308CC6)));
    EXPECT_TRUE(is_near(image.at(99, 21), rgb(0x308CC6)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 0), rgb(0xEFEFEF)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(FusionLookTest, TurnsTheHandleOfATree) {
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

TEST(FusionLookTest, ColumnTitlesAreButtons) {
  // What is tested: the title of a column of 80 x 22 at rest and pressed, and
  //   the lines between two titles and below them.
  // Success criteria: the measured gradient with a light line at the right and
  //   one below; the color of a pressed button when pressed; the same lines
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
  EXPECT_TRUE(is_near(rest.at(40, 0), rgb(0xFBFBFB)));
  EXPECT_TRUE(is_near(rest.at(40, 20), rgb(0xEDEDED)));
  EXPECT_TRUE(is_near(rest.at(40, 21), rgb(0xABABAB)));
  EXPECT_LT(rest.at(79, 10).g, rest.at(78, 10).g);
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 8), rgb(0xDBDBDB)));
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 3,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 1), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(0xD6D6D6)));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 1), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(below.at(1, 2), rgb(0xABABAB)));
}

TEST(FusionLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: the measured 22, 22, 26 and 14 pixels and 32 x 16 times
  //   the font's size over 12, rounded; text fields have room for their line
  //   inside the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = fusionlook::create_fusion_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(22 * factor));
  EXPECT_GE(height(look::ControlKind::menu_field), std::round(22 * factor));
  EXPECT_GE(height(look::ControlKind::text_control), std::round(22 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(26 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(14 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(32 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(FusionLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = fusionlook::create_fusion_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = fusionlook::fusion_palette(false);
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
