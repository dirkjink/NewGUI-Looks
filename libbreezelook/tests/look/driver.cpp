// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libbreezelook/breeze_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/image_registry.hpp>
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
test::Image drawn(bool dark, float width, float height, const Drawing& draw) {
  const look::Palette palette = breezelook::breeze_palette(dark);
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
  draw(*breezelook::create_breeze_look(), context, rect);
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

test::Image button(bool dark, ControlStateFlags flags) {
  return drawn(dark, 80, 34,
               [flags](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                 const gfx::Color base{};
                 look.draw_button_frame(context, rect, base, base, flags);
                 look.draw_button_background(context, rect, base, flags);
               });
}

std::vector<test::LookCall> every_call(const look::ControlLook& look) {
  std::vector<test::LookCall> calls = test::every_look_call(look);
  for (test::LookCall& call : test::every_added_look_call(look)) {
    calls.push_back(std::move(call));
  }
  return calls;
}

TEST(BreezeLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_breeze_look() twice in one registry, and find()
  // for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "breeze", the name
  //   "Breeze" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(breezelook::register_breeze_look(registry).has_value());
  const auto again = breezelook::register_breeze_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(breezelook::breeze_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "breeze");
  EXPECT_EQ(info.display_name, "Breeze");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(BreezeLookTest, SuppliesTheThemesColors) {
  // What is tested: breeze_palette() light and dark, without an accent and with
  //   Breeze's own blue, and ControlLook::colors().
  // Success criteria: the measured window, text, selection and menu colors;
  //   dark is recognized as dark; the blue given as accent changes nothing; the
  //   look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = breezelook::breeze_palette(false);
  const look::Palette dark = breezelook::breeze_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  EXPECT_EQ(light.get(ColorRole::panel_background), color(0xEFF0F1));
  EXPECT_EQ(dark.get(ColorRole::panel_background), color(0x202326));
  EXPECT_EQ(light.get(ColorRole::panel_text), color(0x232629));
  EXPECT_EQ(dark.get(ColorRole::panel_text), color(0xFCFCFC));
  EXPECT_EQ(light.get(ColorRole::list_selected_background), color(0x3DAEE9));
  EXPECT_TRUE(is_near(pixel(light.get(ColorRole::menu_selected_background)),
                      rgb(0xBCDFF1)));
  EXPECT_TRUE(is_near(pixel(dark.get(ColorRole::menu_selected_background)),
                      rgb(0x264A5E)));
  EXPECT_TRUE(is_near(pixel(light.get(ColorRole::menu_selected_border)),
                      rgb(0x399ACC)));
  EXPECT_TRUE(
      is_near(pixel(dark.get(ColorRole::menu_selected_border)), rgb(0x5ABAEC)));

  for (const bool is_dark : {false, true}) {
    const look::Palette own =
        breezelook::breeze_palette(is_dark, color(0x3DAEE9));
    const look::Palette none = breezelook::breeze_palette(is_dark);
    const auto supplied =
        breezelook::create_breeze_look()->colors(is_dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(own.get(role), none.get(role)) << i;
      EXPECT_EQ(supplied->get(role), none.get(role)) << i;
    }
  }
}

TEST(BreezeLookTest, FollowsAnotherAccent) {
  // What is tested: breeze_palette() with an orange accent and with an invalid
  //   one.
  // Success criteria: selection, focus and progress bar are the orange, the
  //   selected menu item an orange tone, the window stays gray; the invalid
  //   color (a NaN) gives the theme's own palette.
  // Why it matters: Plasma offers any accent; a blue left over beside an
  //   orange selection would look broken, a NaN would draw nothing.
  const gfx::Color orange = color(0xED5B00);
  const look::Palette palette = breezelook::breeze_palette(false, orange);
  for (const ColorRole role :
       {ColorRole::list_selected_background, ColorRole::keyboard_navigation,
        ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
  }
  for (const ColorRole role :
       {ColorRole::menu_selected_background, ColorRole::menu_selected_border}) {
    const gfx::Color tone = palette.get(role);
    EXPECT_GT(tone.r, tone.b) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xEFF0F1));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(breezelook::breeze_palette(false, broken)
                .get(ColorRole::control_highlight),
            color(0x3DAEE9));
}

TEST(BreezeLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 34 in every state, light and dark: the
  //   border in the middle of its left side, the surface in its middle, and
  //   the row of pixels below its frame.
  // Success criteria: the colors measured in the theme; a line of shadow only
  //   below a button that is neither pressed nor on nor disabled; the row above
  //   the frame and the corner are the window's.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone.
  struct Colors {
    std::uint32_t line;
    std::uint32_t fill;
    std::uint32_t below;
  };
  struct Case {
    const char* name;
    ControlStateFlags flags;
    Colors light;
    Colors dark;
  };
  constexpr std::uint32_t accent = 0x3DAEE9;
  constexpr std::uint32_t window = 0xEFF0F1;
  constexpr std::uint32_t dark_window = 0x202326;
  constexpr std::uint32_t shadow = 0xD1D2D3;
  constexpr std::uint32_t dark_shadow = 0x1C1F21;
  const ControlStateFlags standard = ControlState::default_button;
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .light = {.line = 0xD1D1D2, .fill = 0xFCFCFC, .below = shadow},
       .dark = {.line = 0x535659, .fill = 0x292C30, .below = dark_shadow}},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = {.line = accent, .fill = 0xFCFCFC, .below = shadow},
       .dark = {.line = accent, .fill = 0x292C30, .below = dark_shadow}},
      {.name = "focus",
       .flags = ControlState::focused,
       .light = {.line = accent, .fill = 0xFCFCFC, .below = shadow},
       .dark = {.line = accent, .fill = 0x292C30, .below = dark_shadow}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = {.line = accent, .fill = 0xC3E5F6, .below = window},
       .dark = {.line = accent, .fill = 0x2F5368, .below = dark_window}},
      {.name = "on",
       .flags = ControlState::activated,
       .light = {.line = 0xD1D1D2, .fill = 0xE1E1E2, .below = window},
       .dark = {.line = 0x535659, .fill = 0x43464A, .below = dark_window}},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = {.line = 0xE2E2E2, .fill = 0xF0F0F0, .below = window},
       .dark = {.line = 0x35383B, .fill = 0x272A2E, .below = dark_window}},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .light = {.line = 0xE2E2E2, .fill = 0xE7E7E7, .below = window},
       .dark = {.line = 0x35383B, .fill = 0x303336, .below = dark_window}},
      {.name = "default",
       .flags = standard,
       .light = {.line = 0x87C0DD, .fill = 0xD6ECF8, .below = shadow},
       .dark = {.line = 0x4882A1, .fill = 0x2D4655, .below = dark_shadow}},
      {.name = "default, hover",
       .flags = standard | ControlState::hover,
       .light = {.line = accent, .fill = 0xD6ECF8, .below = shadow},
       .dark = {.line = accent, .fill = 0x2D4655, .below = dark_shadow}},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = {.line = 0xE2E3E4, .fill = 0xEEEEEE, .below = window},
       .dark = {.line = 0x2A2D30, .fill = 0x25282C, .below = dark_window}},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Colors& expected = dark ? check.dark : check.light;
      const test::Image image = button(dark, check.flags);
      EXPECT_TRUE(is_near(image.at(0, 17), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(40, 1), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(40, 32), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(40, 2), rgb(expected.fill)));
      EXPECT_TRUE(is_near(image.at(40, 17), rgb(expected.fill)));
      EXPECT_TRUE(is_near(image.at(40, 33), rgb(expected.below)));
      const Rgba8 around = rgb(dark ? dark_window : window);
      EXPECT_TRUE(is_near(image.at(40, 0), around));
      EXPECT_TRUE(is_near(image.at(0, 1), around));
    }
  }
}

TEST(BreezeLookTest, FlatButtonsShowOnlyUnderTheMouse) {
  // What is tested: a flat button at rest, under the mouse, and disabled under
  //   the mouse.
  // Success criteria: at rest and disabled only the window's color; under the
  //   mouse a blue border around it; pressed a blue surface.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xEFF0F1);
  const ControlStateFlags hover = ControlState::flat | ControlState::hover;
  for (const ControlStateFlags flags : {ControlStateFlags(ControlState::flat),
                                        hover | ControlState::disabled}) {
    const test::Image hidden = button(false, flags);
    EXPECT_TRUE(is_near(hidden.at(0, 17), window));
    EXPECT_TRUE(is_near(hidden.at(40, 17), window));
    EXPECT_TRUE(is_near(hidden.at(40, 33), window));
  }
  const test::Image shown = button(false, hover);
  EXPECT_TRUE(is_near(shown.at(0, 17), rgb(0x3DAEE9)));
  EXPECT_TRUE(is_near(shown.at(40, 17), window));
  EXPECT_TRUE(is_near(button(false, hover | ControlState::clicked).at(40, 17),
                      rgb(0xB9DCEE)));
}

TEST(BreezeLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 16 x 16, off, under the
  //   mouse, pressed, on, mixed and disabled: a pixel of the border, one of
  //   the surface and one of the mark.
  // Success criteria: the measured colors: off white with a gray border, on a
  //   light blue with a blue border and a dark mark, disabled gray.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(false, 16, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  struct Case {
    ControlStateFlags flags;
    std::uint32_t line = 0;
    std::uint32_t fill = 0;
  };
  const ControlStateFlags on = ControlState::activated;
  for (const Case& check :
       {Case{.flags = {}, .line = 0xC6C8C9, .fill = 0xFCFCFC},
        Case{.flags = ControlState::hover, .line = 0x3DAEE9, .fill = 0xFCFCFC},
        Case{
            .flags = ControlState::clicked, .line = 0x3DAEE9, .fill = 0xE5E5E5},
        Case{.flags = ControlState::disabled,
             .line = 0xD6D7D9,
             .fill = 0xF0F0F0},
        Case{.flags = on, .line = 0x3DAEE9, .fill = 0xC2E4F6},
        Case{.flags = on | ControlState::clicked,
             .line = 0x3DAEE9,
             .fill = 0xB2D4E6},
        Case{.flags = on | ControlState::disabled,
             .line = 0xE3E5E7,
             .fill = 0xECEDED}}) {
    SCOPED_TRACE(testing::Message()
                 << "line " << check.line << ", fill " << check.fill);
    const test::Image box = mark(false, check.flags);
    EXPECT_TRUE(is_near(box.at(8, 0), rgb(check.line)));
    EXPECT_TRUE(is_near(box.at(8, 2), rgb(check.fill)));
    EXPECT_TRUE(is_near(mark(true, check.flags).at(8, 3), rgb(check.fill)));
  }
  const Rgba8 dark = rgb(0x232629);
  EXPECT_TRUE(is_near(mark(true, on).at(8, 8), dark));
  // the check mark's valley
  EXPECT_TRUE(is_near(mark(false, on).at(7, 10), dark, 20));
  const test::Image mixed = mark(false, ControlState::partially_activated);
  for (const int x : {3, 7, 11}) {
    EXPECT_TRUE(is_near(mixed.at(x, 8), dark)) << x;
  }
  EXPECT_TRUE(is_near(mixed.at(5, 8), rgb(0xC2E4F6)));
}

TEST(BreezeLookTest, UnderlinesTheLabelOfAFocusedCheckBox) {
  // What is tested: a label at the left of 100 x 26, as check boxes and radio
  //   buttons draw it, and one in the middle, as buttons do, with and without
  //   the focus.
  // Success criteria: with the focus a blue line below the label at the left
  //   only; without it none.
  // Why it matters: the line is the only sign of the focus of a check box; on
  //   a button, whose border shows it, it would be a second one.
  const auto has_line = [](layout::HorizontalAlignment side,
                           ControlStateFlags flags) {
    const test::Image image = drawn(
        false, 100, 26,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_label(
              context, "HHHH", 0, rect, {}, flags,
              layout::Alignment{.horizontal = side,
                                .vertical = layout::VerticalAlignment::middle},
              nullptr);
        });
    int rows = 0;
    for (int y = 0; y < 26; y++) {
      if (is_near(image.at(5, y), rgb(0x3DAEE9))) {
        EXPECT_GT(y, 17);
        rows++;
      }
    }
    return rows == 1;
  };
  using layout::HorizontalAlignment;
  const ControlStateFlags focus = ControlState::focused;
  EXPECT_TRUE(has_line(HorizontalAlignment::left, focus));
  EXPECT_FALSE(has_line(HorizontalAlignment::left, {}));
  EXPECT_FALSE(
      has_line(HorizontalAlignment::left, focus | ControlState::disabled));
  EXPECT_FALSE(has_line(HorizontalAlignment::center, focus));
}

TEST(BreezeLookTest, DrawsTheIconOfAToolButton) {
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
      false, 30, 30,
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xEFF0F1)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(BreezeLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 38 x 20, off, on and with the focus.
  // Success criteria: off, the thumb is at the left of an empty groove, on, at
  //   the right of a filled one; the focus gives the thumb a blue border.
  // Why it matters: the thumb's side is what tells the state without color.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(false, 38, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  constexpr int rounding = 20;  // of the pixels at the top of the round thumb
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(10, 10), rgb(0xFCFCFC)));
  EXPECT_TRUE(is_near(off.at(10, 1), rgb(0xD1D1D2), rounding));
  EXPECT_TRUE(is_near(off.at(28, 10), rgb(0xD2D3D5)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(10, 10), rgb(0x72C2EB)));
  EXPECT_TRUE(is_near(on.at(28, 10), rgb(0xFCFCFC)));
  EXPECT_TRUE(is_near(toggle(ControlState::focused).at(10, 1), rgb(0x3DAEE9),
                      rounding));
}

TEST(BreezeLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: the measured blue before the position and the gray after
  //   it, in the middle 6 pixels only; the vertical one fills from below; a
  //   disabled slider is gray on both sides.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x3DAEE9), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 5), rgb(0x72C2EB)));
  EXPECT_TRUE(is_near(progress.at(50, 5), rgb(0xD2D3D5)));
  EXPECT_TRUE(is_near(progress.at(30, 1), rgb(0xEFF0F1)));

  const auto slider = [](layout::Orientation orientation, float width,
                         float height, ControlStateFlags flags) {
    return drawn(false, width, height,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   look.draw_slider_bar(context, rect, {}, bar, bar, 0.4F,
                                        flags, orientation);
                 });
  };
  const test::Image across =
      slider(layout::Orientation::horizontal, 100, 10, {});
  EXPECT_TRUE(is_near(across.at(30, 5), rgb(0x72C2EB)));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0xD2D3D5)));
  const test::Image upright =
      slider(layout::Orientation::vertical, 10, 100, {});
  EXPECT_TRUE(is_near(upright.at(5, 70), rgb(0x72C2EB)));
  EXPECT_TRUE(is_near(upright.at(5, 50), rgb(0xD2D3D5)));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 10, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 5), rgb(0xD9DCDD)));
  EXPECT_TRUE(is_near(disabled.at(50, 5), rgb(0xD9DCDD)));
}

TEST(BreezeLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: the selected tab has three pixels of the accent at the
  //   side away from the page and the page's color up to the page; the other
  //   one is gray and leaves the last row to the page's border.
  // Why it matters: a line between tab and page would cut them apart, and tabs
  //   can be at any side of their page.
  struct Case {
    look::Border side;
    std::int32_t x;
    std::int32_t y;
  };
  for (const Case& check :
       {Case{.side = look::Border::top, .x = 20, .y = 1},
        Case{.side = look::Border::bottom, .x = 20, .y = 38},
        Case{.side = look::Border::left, .x = 1, .y = 20},
        Case{.side = look::Border::right, .x = 38, .y = 20}}) {
    SCOPED_TRACE(static_cast<int>(check.side));
    const auto tab = [&check](bool selected) {
      return drawn(
          false, 40, 40,
          [&check, selected](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
            if (selected) {
              look.draw_active_tab(context, rect, {}, {}, look::all_borders,
                                   check.side);
            } else {
              look.draw_inactive_tab(context, rect, {}, {}, look::all_borders,
                                     check.side);
            }
          });
    };
    // the pixel \a edge rows from the page's side
    const bool page_last =
        check.side == look::Border::top || check.side == look::Border::left;
    const auto at_page = [&check, page_last](const test::Image& image,
                                             std::int32_t edge) {
      const std::int32_t across = page_last ? 39 - edge : edge;
      return check.x == 20 ? image.at(20, across) : image.at(across, 20);
    };
    const test::Image active = tab(true);
    EXPECT_TRUE(is_near(active.at(check.x, check.y), rgb(0x3DAEE9)));
    EXPECT_TRUE(is_near(active.at(20, 20), rgb(0xF4F5F5)));
    EXPECT_TRUE(is_near(at_page(active, 0), rgb(0xF4F5F5)));
    const test::Image other = tab(false);
    EXPECT_TRUE(is_near(other.at(20, 20), rgb(0xC7C8C9)));
    EXPECT_TRUE(is_near(at_page(other, 0), rgb(0xEFF0F1)));
    EXPECT_TRUE(is_near(at_page(other, 1), rgb(0xC7C8C9)));
  }
}

TEST(BreezeLookTest, ScrollBarsHaveALineToTheContent) {
  // What is tested: a vertical scroll bar of 21 x 100 with a thumb from 20 to
  //   60, at rest and under the mouse.
  // Success criteria: a gray line at the left also beside the thumb; the thumb
  //   8 wide in the middle of the rest, gray, blue under the mouse.
  // Why it matters: NewGUI clears the whole width for the thumb; a line with a
  //   gap would jump along while one scrolls.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(false, 21, 100,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const auto upright = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, {}, upright);
                   gfx::Rect thumb{0, 20, 21, 60};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              upright, look::KnobStyle::none);
                 });
  };
  const test::Image rest = bar({});
  for (const int y : {10, 40, 90}) {
    EXPECT_TRUE(is_near(rest.at(0, y), rgb(0xD3D4D4))) << y;
    EXPECT_TRUE(is_near(rest.at(3, y), rgb(0xFFFFFF))) << y;
  }
  EXPECT_TRUE(is_near(rest.at(11, 40), rgb(0xBCBEBF)));
  EXPECT_TRUE(is_near(rest.at(11, 22), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(bar(ControlState::hover).at(11, 40), rgb(0x9ED6F4)));
}

TEST(BreezeLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 26 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: The accent with round corners; the text has the color of
  //   selected text.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to, and dark text is hard to read on it.
  for (const bool dark : {false, true}) {
    const look::Palette palette = breezelook::breeze_palette(dark);
    const test::Image image =
        drawn(dark, 60, 26,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(30, 25), rgb(0x3DAEE9)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x202326 : 0xEFF0F1)));
    EXPECT_EQ(
        breezelook::create_breeze_look()->menu_bar_item_text_color(palette),
        color(dark ? 0xFCFCFC : 0xFFFFFF));
  }
}

TEST(BreezeLookTest, FramesTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 29 below its
  //   border, light and dark.
  // Success criteria: the measured colors of the menu, its border, the item
  //   and the item's border; the item lies clear of the menu's border.
  // Why it matters: an item drawn over the border would open the menu's frame.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image =
        drawn(dark, 66, 60,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{0, 1, 66, 30};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(0, 15), rgb(dark ? 0x4C4E51 : 0xC6C8C9)));
    EXPECT_TRUE(is_near(image.at(33, 1), rgb(dark ? 0x1C1F22 : 0xF4F5F5)));
    EXPECT_TRUE(is_near(image.at(33, 2), rgb(dark ? 0x5ABAEC : 0x399ACC)));
    EXPECT_TRUE(is_near(image.at(33, 15), rgb(dark ? 0x264A5E : 0xBCDFF1)));
    EXPECT_TRUE(is_near(image.at(33, 50), rgb(dark ? 0x1C1F22 : 0xF4F5F5)));
  }
}

TEST(BreezeLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 32 with the button for counting up in its
  //   end, 30 x 30, at rest, and under the mouse with the focus.
  // Success criteria: At rest the button shows the field; under the mouse it is
  //   a light blue; the field's blue border stays around it. The sign's area is
  //   a square in the middle.
  // Why it matters: The theme has one frame around text and buttons; the
  //   button is drawn over a part of the field.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(false, 110, 32,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                   gfx::Rect button{79, 1, 109, 31};
                   look.draw_spinner_button(context, button, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   *sign = button;
                 });
  };
  gfx::Rect sign{};
  EXPECT_TRUE(is_near(field({}, &sign).at(90, 5), rgb(0xFFFFFF)));
  const test::Image marked =
      field(ControlState::focused | ControlState::hover, &sign);
  EXPECT_TRUE(is_near(marked.at(90, 5), rgb(0xD8EFFB)));
  EXPECT_TRUE(is_near(marked.at(40, 5), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(marked.at(90, 0), rgb(0x3DAEE9)));
  EXPECT_TRUE(is_near(marked.at(109, 16), rgb(0x3DAEE9)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 30);
}

TEST(BreezeLookTest, ShowsThePressedSpinnerButton) {
  // What is tested: The middle of a spinner's button of 30 x 30, at rest,
  //   pressed as NewGUI's spinner says it (activated) and as other controls do
  //   (clicked), and disabled.
  // Success criteria: Both ways of pressing give the same color, another one
  //   than at rest; a disabled button does not show them.
  // Why it matters: The button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  const auto button = [](ControlStateFlags flags) {
    return drawn(false, 30, 30,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                 })
        .at(15, 15);
  };
  const Rgba8 pressed = button(ControlState::activated);
  EXPECT_TRUE(is_near(pressed, rgb(0xB9DCEE)));
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(BreezeLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 32 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: The measured colors of border and surface; the
  //   background of the text is the surface's; an invalid field has the
  //   palette's red.
  // Why it matters: The text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line;
    std::uint32_t dark_line;
    std::uint32_t fill;
    std::uint32_t dark_fill;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .line = 0xC6C8C9,
       .dark_line = 0x4C4E51,
       .fill = 0xFFFFFF,
       .dark_fill = 0x141618},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0x3DAEE9,
       .dark_line = 0x3DAEE9,
       .fill = 0xFFFFFF,
       .dark_fill = 0x141618},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x3DAEE9,
       .dark_line = 0x3DAEE9,
       .fill = 0xFFFFFF,
       .dark_fill = 0x141618},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xD6D7D9,
       .dark_line = 0x2D3033,
       .fill = 0xF3F3F3,
       .dark_fill = 0x131517},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .line = 0xDA4453,
       .dark_line = 0xDA4453,
       .fill = 0xFFFFFF,
       .dark_fill = 0x141618},
  };
  const auto look = breezelook::create_breeze_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette = breezelook::breeze_palette(dark);
    const gfx::Color panel = palette.get(ColorRole::panel_background);
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const test::Image image = drawn(
          dark, 100, 32,
          [&](const look::ControlLook& given, look::DrawContext& context,
              gfx::Rect& rect) {
            given.draw_text_control_border(context, rect, panel, check.flags);
          });
      const Rgba8 fill = rgb(dark ? check.dark_fill : check.fill);
      EXPECT_TRUE(
          is_near(image.at(0, 16), rgb(dark ? check.dark_line : check.line)));
      EXPECT_TRUE(is_near(image.at(1, 16), fill));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), fill));
    }
  }
}

TEST(BreezeLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: No label is bold; the titles have the usual text color;
  //   the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out in
  //   Plasma.
  const auto look = breezelook::create_breeze_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(breezelook::breeze_palette(false)),
            color(0x232629));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(BreezeLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 24 in a list and in a sidebar, selected,
  //   under the mouse and both, and the color of its text.
  // Success criteria: the measured colors in a round area a pixel in from the
  //   row's edges; white text on the selection, dark text elsewhere.
  // Why it matters: rows that touched would run together when several are
  //   selected.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 24,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = breezelook::create_breeze_look();
  const look::Palette palette = breezelook::breeze_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::sidebar_list}) {
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(0xEFF0F1)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(0x3DAEE9)));
    EXPECT_TRUE(is_near(image.at(50, 12), rgb(0x3DAEE9)));
    EXPECT_TRUE(is_near(row(kind, selected | ControlState::hover).at(50, 12),
                        rgb(0x44BFFF)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x232629));
  }
  EXPECT_TRUE(is_near(row(look::ListKind::list, ControlState::hover).at(50, 12),
                      rgb(0xC4E6F8)));
}

TEST(BreezeLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the sizes of switch and
  //   slider thumb against the plain font in use.
  // Success criteria: 34, 32, 31 and 16 pixels, 38 x 20 and 20 times the
  //   font's size over the theme's 10 pt (13.33 pixels), rounded; a text field
  //   has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = breezelook::create_breeze_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(32 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(38 * factor), std::round(20 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(BreezeLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = breezelook::create_breeze_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = breezelook::breeze_palette(dark);
    for (const test::LookCall& call : every_call(*look)) {
      for (const ControlState state :
           {ControlState::focused, ControlState::clicked,
            ControlState::activated, ControlState::hover,
            ControlState::disabled, ControlState::default_button}) {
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
}

}  // namespace
