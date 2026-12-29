// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkeramiklook/keramik_look.hpp>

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
  const look::Palette palette = keramiklook::keramik_palette(dark);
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
  draw(*keramiklook::create_keramik_look(), context, rect);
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
      80, 28,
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

TEST(KeramikLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_keramik_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "keramik",
  //   the name "Keramik" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(keramiklook::register_keramik_look(registry).has_value());
  const auto again = keramiklook::register_keramik_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(keramiklook::keramik_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "keramik");
  EXPECT_EQ(info.display_name, "Keramik");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(KeramikLookTest, SuppliesTheColorsOfKeramik) {
  // What is tested: keramik_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: those of KDE's color scheme "Keramik", as measured;
  //   the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = keramiklook::keramik_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xEAE9E8},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::control_background, .color = 0xE6F0F9},
        Expected{.role = ColorRole::control_border, .color = 0x535352},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0xA9D1FF},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0x000000},
        Expected{.role = ColorRole::menu_background, .color = 0xF5F4F3},
        Expected{.role = ColorRole::menu_item_text, .color = 0x000000},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0xA9D1FF},
        Expected{.role = ColorRole::menu_selected_item_text, .color = 0x000000},
        Expected{.role = ColorRole::status_bar, .color = 0xA9D1FF},
        Expected{.role = ColorRole::window_border, .color = 0x2F70B6},
        Expected{.role = ColorRole::window_tab, .color = 0x3E91EB},
        Expected{.role = ColorRole::window_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::window_inactive_border, .color = 0x86A3C2},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0xAFD6FF},
        Expected{.role = ColorRole::window_inactive_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::link_text, .color = 0x0000C0}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      keramiklook::create_keramik_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(KeramikLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text, and of 3 : 1 on what is chosen and for links; what
  //   it stands on is darker, but for what is chosen, which is light blue with
  //   black text in KDE's scheme "Dark Blue". The title of an inactive window
  //   is left out: that scheme gives it 2 : 1.
  // Why it matters: a role that kept its light color would be dark text on a
  //   dark window.
  const look::Palette palette = keramiklook::keramik_palette(true);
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
    bool light_text = true;
  };
  constexpr float chosen = 3;
  const std::vector<Pair> pairs{
      {.text = ColorRole::panel_text, .below = ColorRole::panel_background},
      {.text = ColorRole::control_text, .below = ColorRole::control_background},
      {.text = ColorRole::document_text,
       .below = ColorRole::document_background},
      {.text = ColorRole::list_item_text, .below = ColorRole::list_background},
      {.text = ColorRole::menu_item_text, .below = ColorRole::menu_background},
      {.text = ColorRole::failure, .below = ColorRole::document_background},
      {.text = ColorRole::link_text,
       .below = ColorRole::document_background,
       .contrast = chosen},
      {.text = ColorRole::window_text,
       .below = ColorRole::window_tab,
       .contrast = chosen},
      {.text = ColorRole::menu_selected_item_text,
       .below = ColorRole::menu_selected_background,
       .contrast = chosen,
       .light_text = false},
      {.text = ColorRole::list_selected_item_text,
       .below = ColorRole::list_selected_background,
       .contrast = chosen,
       .light_text = false}};
  for (const Pair& pair : pairs) {
    SCOPED_TRACE(static_cast<int>(pair.text));
    const float text = luminance(pair.text);
    const float below = luminance(pair.below);
    const float light = pair.light_text ? text : below;
    const float dark = pair.light_text ? below : text;
    EXPECT_GT(light, dark);
    EXPECT_GE((light + 0.05F) / (dark + 0.05F), pair.contrast);
  }
}

TEST(KeramikLookTest, FollowsAnotherAccent) {
  // What is tested: keramik_palette() with a dark green accent, a light
  //   yellow one and an invalid one.
  // Success criteria: progress bars, title bars and what is chosen are the
  //   accent, with white text on the green and black text on the yellow; the
  //   bars of a list let their text through; windows and menus keep their
  //   colors; the invalid color (a NaN) gives Keramik's own.
  // Why it matters: text in the color of what it stands on could not be read, a
  //   NaN would draw nothing.
  const gfx::Color accent = color(0x2A6A04);
  const look::Palette own = keramiklook::keramik_palette(false);
  const look::Palette palette = keramiklook::keramik_palette(false, accent);
  const look::Palette yellow =
      keramiklook::keramik_palette(false, color(0xF9E440));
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
      keramiklook::keramik_palette(false, broken).get(ColorRole::status_bar),
      own.get(ColorRole::status_bar));
}

TEST(KeramikLookTest, DrawsButtonsAsKeramik) {
  // What is tested: a button of 80 x 28 in every state and in both schemes:
  //   rows of pixels from its lit edge to its shadow, and the pixels at its
  //   sides and corners.
  // Success criteria: the measured ones: from the second row on 23 rows that
  //   shine, brightest in the fourth, over a dark line and two rows of shadow;
  //   other tones under the mouse; one row of shadow and lighter below when
  //   pressed or on; a hollow around the default button, dark above and white
  //   below; grayer when disabled; hollows along the sides, round corners.
  // Why it matters: these are the measured pixels; a change of a rule would
  //   change every control unnoticed.
  struct Case {
    const char* name;
    bool dark;
    ControlStateFlags flags;
    std::array<std::uint32_t, 10> rows;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .dark = false,
       .flags = {},
       .rows = {0xF8FFFF, 0xDEE7EF, 0xF3FAFF, 0xFBFFFF, 0xE7F0F7, 0xD5DEE6,
                0xD3DCE4, 0x2A2C2D, 0xB5B4B3, 0xD9D8D7}},
      {.name = "rest",
       .dark = true,
       .flags = {},
       .rows = {0x809BBC, 0x517198, 0x7792B5, 0x87A1C1, 0x607EA3, 0x3E608A,
                0x3E6089, 0x0C121B, 0x335072, 0x3D5F89}},
      {.name = "hover",
       .dark = false,
       .flags = ControlState::hover,
       .rows = {0xF7FFFF, 0xD7E0E8, 0xE5EEF6, 0xFDFFFF, 0xF4FCFF, 0xD6DFE7,
                0xD3DCE4, 0x3E4043, 0xB5B4B3, 0xD9D8D7}},
      {.name = "hover",
       .dark = true,
       .flags = ControlState::hover,
       .rows = {0x7D98BA, 0x3F618B, 0x58789F, 0x89A3C3, 0x7995B7, 0x3F618B,
                0x3E6089, 0x121B28, 0x335072, 0x3D5F89}},
      {.name = "pressed",
       .dark = false,
       .flags = ControlState::clicked,
       .rows = {0xFBFFFF, 0xF0F8FF, 0xFAFFFF, 0xFEFFFF, 0xF3FAFF, 0xE8F1F8,
                0xE9F1F8, 0x313335, 0xD9D8D7, 0xEAE9E8}},
      {.name = "on",
       .dark = true,
       .flags = ControlState::activated,
       .rows = {0x86A0C1, 0x728DB1, 0x819CBE, 0x8CA6C5, 0x7591B4, 0x6280A5,
                0x6582A7, 0x0E1620, 0x3D5F89, 0x426794}},
      {.name = "disabled",
       .dark = false,
       .flags = ControlState::disabled | ControlState::hover,
       .rows = {0xE2E8ED, 0xD9DFE5, 0xE1E7EC, 0xE4EAEF, 0xDCE3E9, 0xD4DBE2,
                0xD2DAE0, 0x2A2B2C, 0xB5B4B3, 0xD9D8D7}},
      {.name = "disabled",
       .dark = true,
       .flags = ControlState::disabled,
       .rows = {0x4D617B, 0x465E7C, 0x4B617B, 0x4F627A, 0x49607C, 0x435D7C,
                0x425C7C, 0x0D1219, 0x335072, 0x3D5F89}}};
  constexpr std::array<std::int32_t, 10> places{1,  2,  3,  5,  11,
                                                17, 23, 24, 25, 26};
  constexpr int tolerance = 8;
  for (const Case& check : cases) {
    const test::Image image = button(check.flags, check.dark);
    for (std::size_t i = 0; i < places.size(); i++) {
      SCOPED_TRACE(testing::Message()
                   << check.name << ' ' << check.dark << ' ' << places.at(i));
      EXPECT_TRUE(is_near(image.at(40, places.at(i)), rgb(check.rows.at(i)),
                          tolerance));
    }
  }
  const test::Image rest = button({});
  // the sides, 14 below the lit edge
  constexpr std::array<std::uint32_t, 6> sides{0x64686C, 0xCCD5DD, 0xBDC6CD,
                                               0xB4BCC3, 0xBCC4CB, 0xD0D8E1};
  for (std::size_t i = 0; i < sides.size(); i++) {
    const auto x = static_cast<std::int32_t>(i);
    EXPECT_TRUE(is_near(rest.at(x, 15), rgb(sides.at(i)), 14)) << i;
    EXPECT_TRUE(is_near(rest.at(77 - x, 15), rgb(sides.at(i)), 14)) << i;
  }
  EXPECT_TRUE(is_near(rest.at(78, 15), rgb(0xB5B4B3), tolerance));
  EXPECT_TRUE(is_near(rest.at(79, 15), rgb(0xD9D8D7), tolerance));
  // the corner is round
  EXPECT_TRUE(is_near(rest.at(0, 1), rgb(0xEAE9E8), tolerance));
  EXPECT_TRUE(is_near(rest.at(79, 26), rgb(0xEAE9E8), tolerance));

  const test::Image chosen = button(ControlState::default_button);
  EXPECT_TRUE(is_near(chosen.at(40, 0), rgb(0x3A3C3F), tolerance));
  EXPECT_TRUE(is_near(chosen.at(40, 2), rgb(0x3A3C3F), tolerance));
  EXPECT_TRUE(is_near(chosen.at(40, 3), rgb(0xF8FFFF), tolerance));
  EXPECT_TRUE(is_near(chosen.at(40, 24), rgb(0x292B2C), tolerance));
  EXPECT_TRUE(is_near(chosen.at(40, 25), rgb(0xFFFFFF), 20));
  EXPECT_TRUE(is_near(chosen.at(40, 27), rgb(0xFFFFFF), tolerance));
  EXPECT_TRUE(is_near(chosen.at(1, 15), rgb(0x949AA0), tolerance));
  EXPECT_TRUE(is_near(chosen.at(78, 15), rgb(0x949AA0), tolerance));
}

TEST(KeramikLookTest, ShowsTheFocusByDots) {
  // What is tested: a button of 80 x 28, a drop-down of 100 x 28 and a tab of
  //   60 x 25 with the focus against the same without it.
  // Success criteria: every other pixel of a frame inside the edge is black;
  //   nothing else changes; the frame of the drop-down ends before its arrow.
  //   A disabled button shows nothing.
  // Why it matters: it is the only sign of which control the keys act on.
  struct Case {
    const char* name;
    float width;
    float height;
    gfx::Rect frame;
    Drawing (*draw)(ControlStateFlags flags);
  };
  const auto as_button = [](ControlStateFlags flags) -> Drawing {
    return [flags](const look::ControlLook& look, look::DrawContext& context,
                   gfx::Rect& rect) {
      look.draw_button_frame(context, rect, {}, {}, flags);
    };
  };
  const auto as_drop_down = [](ControlStateFlags flags) -> Drawing {
    return [flags](const look::ControlLook& look, look::DrawContext& context,
                   gfx::Rect& rect) {
      look.draw_menu_field_frame(context, rect, {}, {}, flags);
    };
  };
  const auto as_tab = [](ControlStateFlags flags) -> Drawing {
    return [flags](const look::ControlLook& look, look::DrawContext& context,
                   gfx::Rect& rect) {
      look.draw_active_tab(context, rect, {}, flags, look::all_borders,
                           look::Border::top, 0, 0, 0, 1);
    };
  };
  const text::TextSystem& system = text::TextSystem::get_default();
  const float arrow =
      std::round(28 * system.font_size(text::FontRole::plain) / 12);
  for (const Case& check : {Case{.name = "button",
                                 .width = 80,
                                 .height = 28,
                                 .frame = {3, 4, 75, 22},
                                 .draw = as_button},
                            Case{.name = "drop-down",
                                 .width = 100,
                                 .height = 28,
                                 .frame = {3, 4, 97 - arrow, 22},
                                 .draw = as_drop_down},
                            Case{.name = "tab",
                                 .width = 60,
                                 .height = 25,
                                 .frame = {4, 4, 56, 21},
                                 .draw = as_tab}}) {
    SCOPED_TRACE(check.name);
    const test::Image rest = drawn(check.width, check.height, check.draw({}));
    const test::Image focused =
        drawn(check.width, check.height, check.draw(ControlState::focused));
    int dots = 0;
    for (std::int32_t y = 0; y < static_cast<std::int32_t>(check.height); y++) {
      for (std::int32_t x = 0; x < static_cast<std::int32_t>(check.width);
           x++) {
        if (is_near(focused.at(x, y), rest.at(x, y))) {
          continue;
        }
        dots++;
        const gfx::Point at{static_cast<float>(x), static_cast<float>(y)};
        EXPECT_TRUE(check.frame.contains(at)) << x << ' ' << y;
        EXPECT_FALSE(check.frame.inset_by_copy(1, 1).contains(at))
            << x << ' ' << y;
        EXPECT_TRUE(is_near(focused.at(x, y), rgb(0x000000)));
      }
    }
    const float around = 2 * (check.frame.width() + check.frame.height());
    EXPECT_NEAR(static_cast<float>(dots), around / 2, 4);
  }
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(40, 4),
              button(ControlState::disabled).at(40, 4), 0));
}

TEST(KeramikLookTest, KeepsRoomForASignOnANarrowButton) {
  // What is tested: a button of 24 x 28, as beside NewGUI's color control, and
  //   one that has the focus but is disabled.
  // Success criteria: more than a third of the width is left; the disabled
  //   one is drawn as without the focus.
  // Why it matters: a button whose room is used up shows no sign; a disabled
  //   one with the focus would seem to take keys.
  gfx::Rect room{};
  (void)drawn(24, 28,
              [&room](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_button_frame(context, rect, {}, {}, {});
                look.draw_button_background(context, rect, {}, {});
                room = rect;
              });
  EXPECT_GE(room.width(), 9);
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(40, 1),
              rgb(0xE2E8ED), 4));
}

TEST(KeramikLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the line of any button
  //   under the mouse, its lighter surface when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xEAE9E8);
  EXPECT_TRUE(is_near(button(flat).at(40, 24), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 24),
      window));
  EXPECT_LT(button(flat | ControlState::hover).at(40, 24).g, 0x50);
  EXPECT_TRUE(is_near(button(flat | ControlState::clicked).at(40, 17),
                      rgb(0xE8F1F8), 8));
}

TEST(KeramikLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 17, off, on, between on and
  //   off, disabled, in dark colors and with the focus.
  // Success criteria: the measured pixels: a raised box of 15 with a shadow,
  //   in it a white square with a line above and at the left; a black cross of
  //   8 x 8; four lines between on and off; a disk with a white one in it and a
  //   black dot; a gray sign when disabled; black dots along the edge with the
  //   focus.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags, bool dark = false) {
    return drawn(
        17, 17,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          if (radio) {
            look.draw_radio_button(context, rect, {}, flags);
          } else {
            look.draw_check_box(context, rect, {}, flags);
          }
        },
        dark);
  };
  constexpr int tolerance = 8;
  const ControlStateFlags on = ControlState::activated;
  const Rgba8 black = rgb(0x000000);
  const Rgba8 window = rgb(0xEAE9E8);
  const test::Image off = mark(false, {});
  EXPECT_TRUE(is_near(off.at(8, 0), rgb(0xEFF7FD), 10));
  EXPECT_TRUE(is_near(off.at(8, 3), rgb(0x5D5D5D), 10));
  EXPECT_TRUE(is_near(off.at(3, 8), rgb(0x6F6F6F), 20));
  EXPECT_TRUE(is_near(off.at(8, 8), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(off.at(8, 14), rgb(0x2E3032), tolerance));
  EXPECT_TRUE(is_near(off.at(8, 16), rgb(0xD9D8D7), 16));
  // the cross as it was measured: # dark, . the box, + either
  constexpr std::array<std::string_view, 8> cross{
      "#+....+#", "+#+..+#+", ".+####+.", "..+##+..",
      "..+##+..", ".+####+.", "+#+..+#+", "#+....+#"};
  const test::Image ticked = mark(false, on);
  for (std::int32_t y = 0; y < 8; y++) {
    for (std::int32_t x = 0; x < 8; x++) {
      SCOPED_TRACE(testing::Message() << x << ' ' << y);
      const Rgba8 seen = ticked.at(x + 4, y + 4);
      const char expected =
          cross.at(static_cast<std::size_t>(y)).at(static_cast<std::size_t>(x));
      if (expected == '#') {
        EXPECT_LT(seen.g, 0x50);
      } else if (expected == '.') {
        EXPECT_GT(seen.g, 0xD0);
      }
    }
  }
  EXPECT_TRUE(is_near(mark(false, on | ControlState::disabled).at(8, 8),
                      rgb(0xC3C2C1)));
  const test::Image between = mark(false, ControlState::partially_activated);
  for (const std::int32_t y : {4, 6, 8, 10}) {
    EXPECT_TRUE(is_near(between.at(5, y), rgb(0x84878A), 16)) << y;
    EXPECT_GT(between.at(5, y + 1).g, 0xE0) << y;
  }
  const test::Image dark = mark(false, on, true);
  EXPECT_TRUE(is_near(dark.at(8, 8), black, 4));
  EXPECT_TRUE(
      is_near(mark(false, {}, true).at(8, 8), rgb(0x92ABCB), tolerance));
  EXPECT_TRUE(is_near(mark(false, ControlState::focused).at(8, 0), black));

  const test::Image round = mark(true, {});
  EXPECT_TRUE(is_near(round.at(0, 0), window));
  EXPECT_TRUE(is_near(round.at(8, 8), rgb(0xFFFFFF)));
  const test::Image chosen = mark(true, on);
  EXPECT_TRUE(is_near(chosen.at(7, 7), black));
  EXPECT_TRUE(is_near(chosen.at(7, 4), rgb(0xFFFFFF), 4));
  EXPECT_TRUE(is_near(chosen.at(4, 7), rgb(0xFFFFFF), 4));
  EXPECT_TRUE(
      is_near(mark(true, on | ControlState::disabled).at(7, 7), rgb(0xC3C2C1)));
  EXPECT_TRUE(is_near(mark(true, ControlState::focused).at(8, 0), black));
}

TEST(KeramikLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color; the same of a pressed button, and of a disabled button and a
  //   disabled check box that are on.
  // Success criteria: drawn once each, disabled ones twice: a light copy below
  //   the measured gray, whether on or not; both colors as given; the text's
  //   color for the control.
  // Why it matters: the gray is how one sees that a control cannot be used;
  //   a label that ignored its color would vanish on what is chosen.
  const OneGlyphText text;
  const look::Palette palette = keramiklook::keramik_palette(false);
  const gfx::Color black = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = keramiklook::create_keramik_look();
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
       .expected = 0xC3C2C1},
      {.name = "pressed",
       .flags = ControlState::is_control | ControlState::clicked,
       .ink = &black,
       .expected = 0x000000},
      {.name = "disabled and on",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = &black,
       .expected = 0xC3C2C1},
      {.name = "check box",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = nullptr,
       .expected = 0xC3C2C1},
      {.name = "control",
       .flags = ControlState::is_control,
       .ink = nullptr,
       .expected = 0x000000}};
  for (int way = 0; way < 4; way++) {
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << way << ' ' << check.name);
      const std::vector<Rgba8> runs = written(way, check.flags, check.ink);
      const bool disabled = check.flags.has(ControlState::disabled);
      ASSERT_EQ(runs.size(), disabled ? 2U : 1U);
      EXPECT_TRUE(is_near(runs.back(), rgb(check.expected)));
      EXPECT_TRUE(!disabled || is_near(runs.front(), rgb(0xFFFFFF), 8));
    }
  }
}

TEST(KeramikLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xEAE9E8)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(KeramikLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 40 x 20, off and on.
  // Success criteria: off, a knob with the surface of a button is at the left
  //   and a slider's groove beside it; on, the knob is at the right and the
  //   groove has the color of what is chosen.
  // Why it matters: NewGUI has this control and Keramik has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(10, 13), rgb(0xD5DEE6), 12));
  EXPECT_LT(off.at(10, 17).g, 0x60);
  EXPECT_TRUE(is_near(off.at(30, 1), rgb(0xEAE9E8)));
  EXPECT_GT(off.at(30, 9).r, 0xD0);
  const test::Image on = toggle(ControlState::activated);
  EXPECT_LT(on.at(10, 10).r, 0xD0);
  EXPECT_GT(on.at(10, 10).b, 0xE0);
  EXPECT_LT(on.at(28, 17).g, 0x60);
}

TEST(KeramikLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 100 x 24 filled to 40, one whose
  //   position lies beyond its end, and one in dark colors.
  // Success criteria: the measured box, 23 high, in the window's color with a
  //   dark line above and at the left and a light one below; a pixel inside it,
  //   up to the position, the measured shine in a dark line; the color never
  //   leaves the box.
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
  constexpr int tolerance = 8;
  constexpr std::array<std::int32_t, 11> places{0,  1,  2,  3,  4, 10,
                                                14, 18, 20, 21, 22};
  constexpr std::array<std::uint32_t, 11> light{
      0x535352, 0xEAE9E8, 0x343F4B, 0xBFDCF8, 0xD9F4FF, 0xBBDAFD,
      0xA6C7EC, 0xBEDCFE, 0x86A5C8, 0xEAE9E8, 0xE7E7E7};
  constexpr std::array<std::uint32_t, 11> dark{
      0x162231, 0x426794, 0x20374B, 0x86C6F8, 0xA5E0FF, 0x81C3FD,
      0x68AEEC, 0x83C5FE, 0x4B8EC8, 0x426794, 0x4F7BB1};
  const test::Image part = progress(40, false);
  const test::Image dark_part = progress(40, true);
  for (std::size_t i = 0; i < places.size(); i++) {
    SCOPED_TRACE(places.at(i));
    EXPECT_TRUE(
        is_near(part.at(16, places.at(i)), rgb(light.at(i)), tolerance));
    EXPECT_TRUE(
        is_near(dark_part.at(16, places.at(i)), rgb(dark.at(i)), tolerance));
  }
  EXPECT_TRUE(is_near(part.at(2, 12), part.at(16, 12)));
  EXPECT_TRUE(is_near(part.at(39, 12), rgb(0x343F4B), tolerance));
  EXPECT_TRUE(is_near(part.at(40, 12), rgb(0xEAE9E8)));
  EXPECT_TRUE(is_near(part.at(99, 12), rgb(0xE7E7E7)));
  const test::Image full = progress(1e6F, false);
  EXPECT_TRUE(is_near(full.at(97, 12), rgb(0x343F4B), tolerance));
  EXPECT_TRUE(is_near(full.at(98, 12), rgb(0xEAE9E8)));
}

TEST(KeramikLookTest, SlidersMoveAThumbInAGroove) {
  // What is tested: a slider's bar of 100 x 7 in a view of 120 x 27, with the
  //   look's color and with a color before the value at 40 percent,
  //   horizontal and vertical, with the focus and disabled, and its thumb.
  // Success criteria: the measured groove, 13 high with its shadow, raised and
  //   shining like a button; up to the value, from below when vertical, the
  //   given color; the measured thumb of 11 x 17 in the color of what is
  //   chosen; dots around the groove with the focus; gray when disabled.
  // Why it matters: the thumb is the slider's value; the dots say which slider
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
              horizontal ? gfx::Rect{44, 4, 57, 23} : gfx::Rect{4, 64, 23, 77};
          look.draw_slider_thumb(context, thumb, {}, flags, orientation);
        });
  };
  constexpr int tolerance = 9;
  const Rgba8 window = rgb(0xEAE9E8);
  const test::Image plain = slider(true, false, {});
  // the groove lies from 7 to 20 with its shadow
  constexpr std::array<std::uint32_t, 13> groove{
      0xEDF4FB, 0xDBE3EB, 0xEFF6FD, 0xF6FDFF, 0xF0F7FE, 0xE8F0F7, 0xDCE5ED,
      0xD8E1E9, 0xD4DDE5, 0xCCD5DD, 0x2F3133, 0xB5B4B3, 0xD9D8D7};
  EXPECT_TRUE(is_near(plain.at(80, 6), window));
  EXPECT_TRUE(is_near(plain.at(80, 20), window));
  const test::Image turned = slider(false, false, {});
  for (std::size_t i = 0; i < groove.size(); i++) {
    const std::int32_t at = 7 + static_cast<std::int32_t>(i);
    EXPECT_TRUE(is_near(plain.at(80, at), rgb(groove.at(i)), tolerance)) << i;
    EXPECT_TRUE(is_near(turned.at(at, 30), rgb(groove.at(i)), tolerance)) << i;
  }
  // the thumb begins at 4
  constexpr std::array<std::int32_t, 8> places{0, 1, 3, 5, 8, 11, 15, 16};
  constexpr std::array<std::uint32_t, 8> thumb{0x8EAFD5, 0xD9F4FF, 0xCDE9FF,
                                               0xBBDAFE, 0x9DC0E9, 0x92B5DC,
                                               0x8AAACF, 0x35414F};
  for (std::size_t i = 0; i < places.size(); i++) {
    const std::int32_t at = 4 + places.at(i);
    EXPECT_TRUE(is_near(plain.at(49, at), rgb(thumb.at(i)), tolerance)) << i;
    EXPECT_TRUE(is_near(turned.at(at, 69), rgb(thumb.at(i)), tolerance)) << i;
  }
  const test::Image across = slider(true, true, {});
  EXPECT_LT(across.at(30, 14).r, 0xC0);
  EXPECT_GT(across.at(70, 14).r, 0xD0);
  const test::Image upright = slider(false, true, {});
  EXPECT_LT(upright.at(14, 95).r, 0xC0);
  EXPECT_GT(upright.at(14, 40).r, 0xD0);
  EXPECT_TRUE(is_near(slider(true, false, ControlState::focused).at(80, 7),
                      rgb(0x000000)));
  const test::Image disabled = slider(true, false, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(80, 14), rgb(0xD3DAE0), tolerance));
  EXPECT_LE(std::abs(disabled.at(49, 14).b - disabled.at(49, 14).r), 16);

  const auto look = keramiklook::create_keramik_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  // with the shadow
  const gfx::Size size{std::round(13 * factor), std::round(19 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, layout::Orientation::horizontal),
            size);
  EXPECT_EQ(look->slider_thumb_size(system, layout::Orientation::vertical),
            (gfx::Size{size.h, size.w}));
}

TEST(KeramikLookTest, PutsTheMarksOfASliderBesideItsThumb) {
  // What is tested: the marks of a slider's bar of 101 x 7, eleven above and
  //   below, and a million of them.
  // Success criteria: black, 7 long, right outside the room of the thumb,
  //   the first at the left end and the last at the right one; the drawing ends
  //   however many an application asks for.
  // Why it matters: the marks are the scale; one for each of a million would
  //   hang the application.
  const auto marks = [](std::int32_t count) {
    return drawn(101, 40,
                 [count](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   // the bar with the 6 pixels NewGUI adds
                   gfx::Rect around{0, 10, 101, 29};
                   look.draw_slider_hash_marks(context, around, {}, count,
                                               HashMarkLocation::both, {},
                                               layout::Orientation::horizontal);
                   rect = around;
                 });
  };
  const test::Image few = marks(11);
  // the thumb lies from 10 to 29
  for (const std::int32_t y : {3, 9, 29, 35}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(0x000000)));
    EXPECT_TRUE(is_near(few.at(1, y), rgb(0xEAE9E8)));
    EXPECT_TRUE(is_near(few.at(99, y), rgb(0xEAE9E8)));
    EXPECT_TRUE(is_near(few.at(100, y), rgb(0x000000)));
  }
  EXPECT_TRUE(is_near(few.at(0, 10), rgb(0xEAE9E8)));
  EXPECT_TRUE(is_near(few.at(0, 28), rgb(0xEAE9E8)));
  EXPECT_TRUE(is_near(few.at(5, 31), rgb(0xEAE9E8)));
  EXPECT_TRUE(is_near(marks(1000000).at(0, 31), rgb(0x000000)));
}

TEST(KeramikLookTest, KeepsTheFocusInsideATab) {
  // What is tested: the selected tab of 60 x 25 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ by a dotted frame inside the tab, and not
  // in
  //   the 3 pixels next to its page or at its outer edge.
  // Why it matters: a line there would look like a part of the page's edge.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const std::int32_t width = level ? 60 : 25;
    const std::int32_t height = level ? 25 : 60;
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
        EXPECT_LE(from_page(x, y), 20) << x << ' ' << y;
        EXPECT_TRUE(is_near(focused.at(x, y), rgb(0x000000)));
        ++changed;
      }
    }
    EXPECT_NEAR(changed, 52 + 17, 4);
  }
}

TEST(KeramikLookTest, FillsTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 25 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the measured ones, whatever the side: the selected one
  //   shines in the window's color up to the page, whose edge it opens; the
  //   other one is a button of its own, begins 3 lower and ends at the page's
  //   line, which is light above and at the left of the page.
  // Why it matters: tabs can be at any side of their page; nothing but the
  //   height and the color say which is selected.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const auto tab = [=](bool selected) {
      return drawn(
          level ? 40 : 25, level ? 25 : 40,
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
          return image.at(middle, 24 - depth);
        case look::Border::left:
          return image.at(depth, middle);
        case look::Border::right:
          return image.at(24 - depth, middle);
      }
      return Rgba8{};
    };
    struct Row {
      std::int32_t depth;
      std::uint32_t color;
    };
    constexpr int tolerance = 9;
    const test::Image selected = tab(true);
    for (const Row& row : {Row{.depth = 0, .color = 0x3F3F3F},
                           Row{.depth = 3, .color = 0xFFFFFF},
                           Row{.depth = 13, .color = 0xEFF0F0},
                           Row{.depth = 17, .color = 0xE5E6E6},
                           Row{.depth = 24, .color = 0xDFE0E0}}) {
      EXPECT_TRUE(
          is_near(at_depth(selected, row.depth), rgb(row.color), tolerance))
          << row.depth;
    }
    const test::Image behind = tab(false);
    const bool before = side == look::Border::top || side == look::Border::left;
    for (const Row& row :
         {Row{.depth = 0, .color = 0xEAE9E8},
          Row{.depth = 2, .color = 0xEAE9E8},
          Row{.depth = 3, .color = 0x55595C},
          Row{.depth = 6, .color = 0xE6EDF2},
          Row{.depth = 18, .color = 0xCCD2D9},
          Row{.depth = 23, .color = 0xD4DBE1},
          Row{.depth = 24, .color = before ? 0xFFFFFFU : 0x535352U}}) {
      EXPECT_TRUE(
          is_near(at_depth(behind, row.depth), rgb(row.color), tolerance))
          << row.depth;
    }
  }
}

TEST(KeramikLookTest, LaysTheThumbIntoATrough) {
  // What is tested: scroll bars of 16 x 120, vertical and horizontal, with a
  //   thumb of 40, and one with nothing to scroll.
  // Success criteria: the measured ones: a white trough that begins gray; a
  //   thumb from edge to edge in the color of what is chosen with lines across
  //   its middle; without anything to scroll the thumb takes the whole bar.
  // Why it matters: the thumb says where one is, and that there is more.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 16 : 120, upright ? 120 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          if (!flags.has(ControlState::disabled)) {
            gfx::Rect thumb =
                upright ? gfx::Rect{1, 30, 15, 70} : gfx::Rect{30, 1, 70, 15};
            look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                       look::KnobStyle::none);
          }
        });
  };
  constexpr int tolerance = 6;
  const test::Image upright = bar(true, {});
  const test::Image across = bar(false, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             std::uint32_t expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), rgb(expected), tolerance));
    EXPECT_TRUE(is_near(across.at(along, depth), rgb(expected), tolerance));
  };
  expect_at(0, 21, 0xA6ABAF);
  expect_at(1, 21, 0xD3D8DD);
  expect_at(4, 21, 0xEBF1F7);
  expect_at(8, 21, 0xFFFFFF);
  expect_at(15, 21, 0xA6ABAF);
  expect_at(7, 30, 0x718090);
  expect_at(0, 36, 0x738292);
  expect_at(1, 36, 0xD9F4FF);
  expect_at(2, 36, 0x98BAE0);
  expect_at(5, 36, 0xC8E5FF);
  expect_at(8, 36, 0xB8D7FA);
  expect_at(13, 36, 0x8CADD3);
  expect_at(15, 36, 0x738292);
  expect_at(7, 69, 0x718090);
  // nine dark lines with light ones between them
  int lines = 0;
  for (std::int32_t along = 35; along < 65; along++) {
    lines += upright.at(7, along).g < 0x90 ? 1 : 0;
    EXPECT_TRUE(is_near(upright.at(7, along), across.at(along, 7)));
  }
  EXPECT_EQ(lines, 9);
  const test::Image full = bar(true, ControlState::disabled);
  for (const std::int32_t y : {10, 40, 110}) {
    EXPECT_TRUE(is_near(full.at(8, y), rgb(0xB8D7FA), tolerance)) << y;
  }
  EXPECT_TRUE(keramiklook::create_keramik_look()->has_scroll_bar_arrows());
}

TEST(KeramikLookTest, PointsTheButtonsOfAScrollBar) {
  // What is tested: the button at the end of a scroll bar, 14 x 14 inside the
  //   bar's line, in every direction, at rest, pressed and disabled.
  // Success criteria: a box over that line with a black arrow of 9 x 8, whose
  // head,
  //   which has more pixels, lies on the side it points to; lighter when
  //   pressed; a gray arrow when disabled.
  // Why it matters: it says where a click scrolls, and that it does.
  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    const bool upright =
        direction == Direction::up || direction == Direction::down;
    return drawn(16, 16,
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
    for (std::int32_t y = 0; y < 16; y++) {
      for (std::int32_t x = 0; x < 16; x++) {
        if (image.at(x, y).g < 0x40) {
          dark.all++;
          dark.above += y < 8 ? 1 : 0;
          dark.left += x < 8 ? 1 : 0;
        }
      }
    }
    return dark;
  };
  const Half up = dark_in(end(Direction::up, {}, false));
  EXPECT_EQ(up.above, 24);
  const Half down = dark_in(end(Direction::down, {}, false));
  EXPECT_EQ(down.above, 20);
  const Half left = dark_in(end(Direction::left, {}, false));
  EXPECT_EQ(left.left, 24);
  const Half right = dark_in(end(Direction::right, {}, false));
  EXPECT_EQ(right.left, 20);
  for (const Half& half : {up, down, left, right}) {
    // rows of 3, 5, 7 and 9 pixels and a stem of 5 x 4
    EXPECT_EQ(half.all, 44);
  }
  const test::Image rest = end(Direction::down, {}, false);
  EXPECT_TRUE(is_near(rest.at(0, 5), rgb(0x777C80)));
  EXPECT_TRUE(is_near(rest.at(4, 2), rgb(0xFBFFFF), 5));
  EXPECT_TRUE(is_near(rest.at(13, 2), rgb(0xDBE3EB), 5));
  const test::Image pressed = end(Direction::down, {}, true);
  EXPECT_FALSE(is_near(pressed.at(13, 2), rest.at(13, 2), 5));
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
      if (!is_near(image.at(x, y), rgb(0xEAE9E8))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

TEST(KeramikLookTest, PointsTrianglesWhereAsked) {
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
              look.draw_arrow_shape(context, rect, color(0xEAE9E8),
                                    Direction::down, {}, 1);
            });
  EXPECT_LT(beside_color.at(10, 10).g, 0x70);
  EXPECT_GE(arrow(3, Direction::down).count, 2);
}

TEST(KeramikLookTest, KeepsTheSignsOfADarkWindowVisible) {
  // What is tested: the triangle in the dark palette.
  // Success criteria: it is much lighter than the window.
  // Why it matters: a dark triangle on a dark window cannot be seen;
  //   then nothing would say that a button has a menu.
  const look::Palette palette = keramiklook::keramik_palette(true);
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
  keramiklook::create_keramik_look()->draw_arrow_shape(
      context, rect, {}, look::ArrowDirection::down, {}, 1);
  gfx::SkiaBackend backend;
  const auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    FAIL() << image.error().message;
  }
  EXPECT_GT(image->at(10, 10).g, image->at(1, 1).g + 80);
}

TEST(KeramikLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 20 with a
  //   line below, and an open title in it.
  // Success criteria: the measured ones: a surface that gets lighter downwards,
  //   without a line below it; the open title is a light box with a dark line
  //   above and at the left, and has black text.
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
  EXPECT_TRUE(is_near(closed.at(22, 0), rgb(0xD8E1E8), 4));
  EXPECT_TRUE(is_near(closed.at(22, 10), rgb(0xE9EEF3), 6));
  EXPECT_TRUE(is_near(closed.at(22, 19), rgb(0xFBFDFE), 4));
  const test::Image open = bar(true);
  // the title lies from (4, 1) to (40, 17)
  EXPECT_TRUE(is_near(open.at(22, 1), rgb(0x535352), 4));
  EXPECT_TRUE(is_near(open.at(4, 8), rgb(0x535352), 4));
  EXPECT_TRUE(is_near(open.at(22, 2), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(open.at(39, 16), rgb(0xFFFFFF)));
  EXPECT_EQ(keramiklook::create_keramik_look()->menu_bar_item_text_color(
                keramiklook::keramik_palette(false)),
            color(0x000000));
}

TEST(KeramikLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 22, the mark of
  //   an item, and the triangle of a selected one with a submenu; the room for
  //   a shadow.
  // Success criteria: the measured ones: a light line above and at the left of
  //   the menu, a dark one below and at the right; the item shines in the color
  //   of what is chosen from side to side; a white box of 19 x 20 with a dark
  //   line above and at the left and a black tick in it, and a black triangle;
  //   there is no shadow.
  // Why it matters: the selected item is what a click chooses.
  const gfx::Color text = color(0x000000);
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
           {33, 0, 0xFFFFFF},
           {33, 1, 0xF5F4F3},
           {33, 59, 0x535352},
           {0, 10, 0xFFFFFF},
           {65, 10, 0x535352},
           {33, 19, 0xF5F4F3},
           {33, 20, 0x82A0C2},
           {33, 21, 0xD3EFFF},
           {33, 42, 0xF5F4F3},
           {0, 25, 0xFFFFFF},
           // the box, from (3, 21) to (22, 41)
           {10, 21, 0x535352},
           {3, 30, 0x535352},
           {5, 23, 0xFFFFFF},
           {21, 40, 0xFFFFFF}}) {
    EXPECT_TRUE(is_near(image.at(x, y), rgb(expected), 5)) << x << ' ' << y;
  }
  EXPECT_LT(image.at(33, 33).r, 0xC0);
  EXPECT_GT(image.at(33, 33).b, 0xE0);
  int tick = 0;
  for (std::int32_t y = 22; y < 41; y++) {
    for (std::int32_t x = 4; x < 22; x++) {
      tick += image.at(x, y).g < 0x60 ? 1 : 0;
    }
  }
  EXPECT_GE(tick, 10);
  EXPECT_LE(tick, 30);
  int arrow = 0;
  for (std::int32_t y = 21; y < 41; y++) {
    for (std::int32_t x = 48; x < 64; x++) {
      arrow += image.at(x, y).g < 0x60 ? 1 : 0;
    }
  }
  EXPECT_GE(arrow, 10);
  EXPECT_EQ(keramiklook::create_keramik_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(KeramikLookTest, DropDownsAreButtonsWithAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 120 x 28 at rest,
  //   pressed and disabled.
  // Success criteria: the measured ones: the surface of a button; near its
  //   right end three darker lines and a black arrow under a bar; both gray
  //   when disabled.
  // Why it matters: the arrow is what tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(120, 28,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   gfx::Rect bar = rect.inset_by_copy(2, 2);
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   look.draw_menu_field_background(context, bar, base, true,
                                                   flags);
                 });
  };
  const auto black_in = [](const test::Image& image) {
    int black = 0;
    for (std::int32_t y = 3; y < 23; y++) {
      for (std::int32_t x = 80; x < 114; x++) {
        black += image.at(x, y).g < 0x30 ? 1 : 0;
      }
    }
    return black;
  };
  const test::Image rest = field({});
  const test::Image same = button({});
  for (const std::int32_t y : {1, 2, 5, 11, 17, 24, 25}) {
    EXPECT_TRUE(is_near(rest.at(40, y), same.at(40, y), 0)) << y;
  }
  // the bar of 9 above, the arrow's 44
  EXPECT_EQ(black_in(rest), 53);
  // the darker lines
  int lines = 0;
  for (std::int32_t x = 70; x < 110; x++) {
    lines += rest.at(x, 21).g < rest.at(40, 21).g - 20 ? 1 : 0;
  }
  EXPECT_EQ(lines, 3);
  EXPECT_TRUE(
      is_near(field(ControlState::clicked).at(40, 17), rgb(0xE8F1F8), 8));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(40, 17), rgb(0xD4DBE2), 8));
  EXPECT_EQ(black_in(disabled), 0);
}

TEST(KeramikLookTest, SpinnerButtonsAnswerTheMouse) {
  // What is tested: a spinner's button of 20 x 20 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled; the area it leaves for its sign.
  // Success criteria: the measured flat surface with darker sides, another one
  //   in both ways of pressing but not when disabled; the sign's area is what
  //   is inside.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect sign{};
  const auto spinner = [&sign](ControlStateFlags flags) {
    return drawn(20, 20,
                 [flags, &sign](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::all_borders);
                   sign = rect;
                 });
  };
  const Rgba8 rest = spinner({}).at(10, 10);
  EXPECT_TRUE(is_near(spinner({}).at(10, 0), rgb(0x535352), 4));
  EXPECT_TRUE(is_near(rest, rgb(0xE6F0F9)));
  EXPECT_TRUE(is_near(spinner({}).at(2, 10), rgb(0xB7BFC6), 6));
  EXPECT_TRUE(is_near(spinner({}).at(10, 3), rgb(0xF9FFFF), 6));
  EXPECT_EQ(sign, (gfx::Rect{1, 1, 19, 19}));
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    EXPECT_GT(spinner(held).at(10, 8).r, rest.r + 5);
  }
  EXPECT_TRUE(is_near(
      spinner(ControlState::activated | ControlState::disabled).at(10, 10),
      spinner(ControlState::disabled).at(10, 10), 0));
}

TEST(KeramikLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 24 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the measured ones: white inside a dark line above and at
  //   the left and a light one below and at the right, whether it has the focus
  //   or not; the window's color when disabled; a red line when invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t above = 0x535352;
    std::uint32_t below = 0xE7E7E7;
    std::uint32_t inside = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus", .flags = ControlState::focused},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::invalid,
       .inside = 0xEAE9E8},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .above = 0xB00020,
       .below = 0xB00020}};
  constexpr int tolerance = 4;
  const auto look = keramiklook::create_keramik_look();
  const look::Palette palette = keramiklook::keramik_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 24,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(check.above), tolerance));
    EXPECT_TRUE(is_near(image.at(0, 12), rgb(check.above), tolerance));
    EXPECT_TRUE(is_near(image.at(50, 23), rgb(check.below), tolerance));
    EXPECT_TRUE(is_near(image.at(99, 12), rgb(check.below), tolerance));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(check.inside)));
    EXPECT_TRUE(is_near(image.at(50, 12), rgb(check.inside)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.inside)));
  }
}

TEST(KeramikLookTest, FramesGroups) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: the measured dark line with a light one below and at the
  // right of
  //   it; the content begins inside them.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), rgb(0x535352), 4));
  EXPECT_TRUE(is_near(group.at(30, 1), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(group.at(30, 20), rgb(0xEAE9E8)));
  EXPECT_TRUE(is_near(group.at(58, 20), rgb(0x535352), 4));
  EXPECT_TRUE(is_near(group.at(59, 20), rgb(0xFFFFFF)));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);
}

TEST(KeramikLookTest, LabelsArePlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain, as Keramik's labels are, whether a list is
  //   sorted by a column or not; the look wants the desktop's font.
  // Why it matters: a title that only becomes bold when chosen would move the
  //   others; without the font of its settings a program stands out on the
  //   desktop.
  const auto look = keramiklook::create_keramik_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(keramiklook::keramik_palette(false)),
            color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(KeramikLookTest, FillsSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is light blue from edge to edge, its text
  //   black; the mouse marks nothing; every list is white, the sidebars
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
  const auto look = keramiklook::create_keramik_look();
  const look::Palette palette = keramiklook::keramik_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(0xA9D1FF)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(0xA9D1FF)));
    EXPECT_TRUE(is_near(image.at(99, 21), rgb(0xA9D1FF)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 0), rgb(0xEAE9E8)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x000000));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(KeramikLookTest, SignsTheRowsOfATree) {
  // What is tested: the sign of an open and of a closed row in 16 x 16, and one
  //   in a smaller area.
  // Success criteria: the measured box of 9 with a gray line; a minus of 5 or
  //   more in it when open, a plus when closed; nothing where it does not fit.
  // Why it matters: the sign is what says whether a row has more to show.
  const auto latch = [](float side, bool expanded) {
    return drawn(side, side,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_list_latch(context, rect, {}, expanded, {},
                                        look::ListKind::outline);
                 });
  };
  const auto dark_in = [](const test::Image& image, bool row) {
    int count = 0;
    for (std::int32_t i = 0; i < 16; i++) {
      int along = 0;
      for (std::int32_t j = 0; j < 16; j++) {
        along += (row ? image.at(j, i) : image.at(i, j)).g < 0x40 ? 1 : 0;
      }
      count = std::max(count, along);
    }
    return count;
  };
  const test::Image open = latch(16, true);
  EXPECT_GE(dark_in(open, true), 5);
  EXPECT_LE(dark_in(open, false), 1);
  const test::Image closed = latch(16, false);
  EXPECT_GE(dark_in(closed, true), 5);
  EXPECT_GE(dark_in(closed, false), 5);
  EXPECT_EQ(balance_of(latch(6, false), 6, 6).count, 0);
}

TEST(KeramikLookTest, ColumnTitlesAreButtons) {
  // What is tested: the title of a column of 80 x 22 at rest and pressed, and
  //   the lines between two titles and below them.
  // Success criteria: the measured ones: a surface that shines above, with
  //   darker lines at the right and below; another one when pressed; the same
  //   lines between two and below.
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
  EXPECT_TRUE(is_near(rest.at(40, 0), rgb(0xECF3F9), 6));
  EXPECT_TRUE(is_near(rest.at(40, 2), rgb(0xFFFFFF), 6));
  EXPECT_TRUE(is_near(rest.at(40, 13), rgb(0xE2EAF0), 6));
  EXPECT_TRUE(is_near(rest.at(40, 20), rgb(0xE2E9EF), 6));
  EXPECT_TRUE(is_near(rest.at(40, 21), rgb(0xA7AEB4), 4));
  EXPECT_TRUE(is_near(rest.at(79, 10), rgb(0x8B9094), 4));
  EXPECT_TRUE(
      is_near(title(ControlState::clicked).at(40, 13), rgb(0xBEC6CD), 8));
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 3,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 1), rgb(0xEAE9E8)));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(0x8B9094), 4));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 1), rgb(0xEAE9E8)));
  EXPECT_TRUE(is_near(below.at(1, 2), rgb(0xA7AEB4), 4));
}

TEST(KeramikLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: the measured 28, 20, 25 and 17 pixels and 34 x 19 times
  //   the font's size over 12, rounded; text fields have room for their line
  //   inside the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = keramiklook::create_keramik_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(28 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(28 * factor));
  EXPECT_GE(height(look::ControlKind::text_control), std::round(20 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(25 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(17 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(34 * factor), std::round(19 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(KeramikLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = keramiklook::create_keramik_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = keramiklook::keramik_palette(false);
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
