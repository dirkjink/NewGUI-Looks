// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmaterialook/materia_look.hpp>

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
  const look::Palette palette = materialook::materia_palette(dark);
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
  draw(*materialook::create_materia_look(), context, rect);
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
  return drawn(dark, 80, 42,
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

TEST(MateriaLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_materia_look() twice in one registry, and
  // find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "materia", the name
  //   "Materia" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(materialook::register_materia_look(registry).has_value());
  const auto again = materialook::register_materia_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(materialook::materia_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "materia");
  EXPECT_EQ(info.display_name, "Materia");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(MateriaLookTest, SuppliesTheThemesColors) {
  // What is tested: materia_palette() light and dark, without an accent and
  //   with the blue of its light variant, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; dark is recognized as dark; that blue given as accent
  //   changes nothing; the look supplies
  //   the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = materialook::materia_palette(false);
  const look::Palette dark = materialook::materia_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  struct Expected {
    ColorRole role;
    std::uint32_t light;
    std::uint32_t dark;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background,
                 .light = 0xF9F9F9,
                 .dark = 0x121212},
        Expected{
            .role = ColorRole::panel_text, .light = 0x212121, .dark = 0xE2E2E2},
        Expected{.role = ColorRole::list_background,
                 .light = 0xFFFFFF,
                 .dark = 0x1E1E1E},
        Expected{.role = ColorRole::list_selected_background,
                 .light = 0xC8DAF4,
                 .dark = 0x384252},
        Expected{.role = ColorRole::list_selected_item_text,
                 .light = 0x212121,
                 .dark = 0xE2E2E2},
        Expected{.role = ColorRole::menu_selected_background,
                 .light = 0xEBEBEB,
                 .dark = 0x3E3E3E},
        Expected{
            .role = ColorRole::link_text, .light = 0x1967D2, .dark = 0x8AB4F8},
        Expected{.role = ColorRole::tool_tip_background,
                 .light = 0x6F6F6F,
                 .dark = 0x595959},
        Expected{
            .role = ColorRole::failure, .light = 0xD93025, .dark = 0xF28B82}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), rgb(check.light)));
    EXPECT_TRUE(is_near(pixel(dark.get(check.role)), rgb(check.dark)));
  }

  for (const bool is_dark : {false, true}) {
    const look::Palette own =
        materialook::materia_palette(is_dark, color(0x1967D2));
    const look::Palette none = materialook::materia_palette(is_dark);
    const auto supplied =
        materialook::create_materia_look()->colors(is_dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_TRUE(is_near(pixel(own.get(role)), pixel(none.get(role)))) << i;
      EXPECT_EQ(supplied->get(role), none.get(role)) << i;
    }
  }
}

TEST(MateriaLookTest, FollowsAnotherAccent) {
  // What is tested: materia_palette() with an orange accent, light and dark,
  //   and with an invalid one.
  // Success criteria: focus, progress bar and links are the orange, in the dark
  //   variant a paler one; selections are tinted with it, the window stays as
  //   it is; the invalid color (a NaN) gives the theme's own palette.
  // Why it matters: a blue left over beside an orange selection would look
  //   broken, a NaN would draw nothing.
  const gfx::Color orange = color(0xF37329);
  const look::Palette palette = materialook::materia_palette(false, orange);
  const look::Palette dark = materialook::materia_palette(true, orange);
  for (const ColorRole role : {ColorRole::keyboard_navigation,
                               ColorRole::status_bar, ColorRole::link_text}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
    EXPECT_GT(dark.get(role).b, orange.b) << static_cast<int>(role);
    EXPECT_GT(dark.get(role).r, dark.get(role).b) << static_cast<int>(role);
  }
  const gfx::Color selected = palette.get(ColorRole::list_selected_background);
  EXPECT_GT(selected.r, selected.b);
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xF9F9F9));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      materialook::materia_palette(false, broken).get(ColorRole::status_bar),
      color(0x1967D2));
}

TEST(MateriaLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 42 in every state, light and dark: its
  //   surface at the top, the side and the bottom, which has 3 pixels of room
  //   around it, and the shadow in the light variant.
  // Success criteria: the colors measured in the theme, and pressed ones that
  //   the theme's wave ends in; a shadow below all but the disabled ones.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t light;
    std::uint32_t dark;
  };
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags standard = ControlState::default_button;
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .light = 0xFFFFFF, .dark = 0x2E2E2E},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = 0xF5F5F5,
       .dark = 0x363636},
      {.name = "focus",
       .flags = ControlState::focused,
       .light = 0xEBEBEB,
       .dark = 0x3F3F3F},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = 0xD7D7D7,
       .dark = 0x4E4E4E},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = 0xE5E5E5,
       .dark = 0x252525},
      {.name = "on", .flags = on, .light = 0xDAE7F8, .dark = 0x3D434E},
      {.name = "on, hover",
       .flags = on | ControlState::hover,
       .light = 0xCBDDF5,
       .dark = 0x434C5C},
      {.name = "on, disabled",
       .flags = on | ControlState::disabled,
       .light = 0xCACACA,
       .dark = 0x3F3F3F},
      {.name = "default",
       .flags = standard,
       .light = 0x1967D2,
       .dark = 0x8AB4F8},
      {.name = "default, hover",
       .flags = standard | ControlState::hover,
       .light = 0x2B73D6,
       .dark = 0x7FA6E4},
      {.name = "default, focus",
       .flags = standard | ControlState::focused,
       .light = 0x3579D7,
       .dark = 0x799EDA},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = 0xE5E5E5,
       .dark = 0x252525},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Rgba8 fill = rgb(dark ? check.dark : check.light);
      constexpr int close = 3;
      const test::Image image = button(dark, check.flags);
      EXPECT_TRUE(is_near(image.at(40, 3), fill, close));
      EXPECT_TRUE(is_near(image.at(3, 21), fill, close));
      EXPECT_TRUE(is_near(image.at(40, 38), fill, close));
      const Rgba8 window = rgb(dark ? 0x121212 : 0xF9F9F9);
      if (check.flags.has(ControlState::disabled)) {
        EXPECT_TRUE(is_near(image.at(40, 39), window));
      } else {
        EXPECT_LT(image.at(40, 39).r, window.r - (dark ? 3 : 50));
      }
      if (!dark && check.flags == ControlStateFlags{}) {
        // the shadow at rest as measured
        EXPECT_TRUE(is_near(image.at(40, 39), rgb(0xB3B3B3), 10));
        EXPECT_TRUE(is_near(image.at(40, 40), rgb(0xD1D1D1), 10));
        EXPECT_TRUE(is_near(image.at(2, 21), rgb(0xE2E2E2), 10));
      }
    }
  }
}

TEST(MateriaLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, with the
  //   focus, pressed and on.
  // Success criteria: only the window's color at rest and disabled, else the
  //   measured gray or tint of the accent, without a shadow.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xF9F9F9);
  const ControlStateFlags flat = ControlState::flat;
  struct Case {
    ControlStateFlags state;
    std::uint32_t fill = 0;
  };
  for (const Case& check :
       {Case{.state = {}, .fill = 0xF9F9F9},
        Case{.state = ControlState::disabled, .fill = 0xF9F9F9},
        Case{.state = ControlState::hover, .fill = 0xE5E5E5},
        Case{.state = ControlState::focused, .fill = 0xE5E5E5},
        Case{.state = ControlState::clicked, .fill = 0xCACACA},
        Case{.state = ControlState::activated, .fill = 0xD5E2F3}}) {
    SCOPED_TRACE(check.fill);
    const test::Image image = button(false, flat | check.state);
    EXPECT_TRUE(is_near(image.at(40, 21), rgb(check.fill)));
    EXPECT_TRUE(is_near(image.at(40, 39), window));
    EXPECT_TRUE(is_near(image.at(1, 21), window));
  }
}

TEST(MateriaLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 24 x 24 with 4 pixels
  //   around them, light and dark, empty, on, between and disabled: a pixel of
  //   the line, of the inside and of the sign, and the veil around them.
  // Success criteria: the measured colors; a check box that is on is filled
  //   with the accent, out of which the sign is cut, a radio button has a disk;
  //   the round veil shows only under the mouse and with the focus.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool dark, bool radio, ControlStateFlags flags) {
    return drawn(dark, 32, 32,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   rect = {4, 4, 28, 28};
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  constexpr int smooth = 24;
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const Rgba8 window = rgb(dark ? 0x121212 : 0xF9F9F9);
    const Rgba8 line = rgb(dark ? 0xA0A0A0 : 0x646464);
    const Rgba8 pale = rgb(dark ? 0x4F4F4F : 0xB9B9B9);
    const Rgba8 accent = rgb(dark ? 0x8AB4F8 : 0x1967D2);

    const test::Image empty = mark(dark, false, {});
    EXPECT_TRUE(is_near(empty.at(16, 7), line));
    EXPECT_TRUE(is_near(empty.at(16, 8), line));
    EXPECT_TRUE(is_near(empty.at(16, 9), window));
    EXPECT_TRUE(is_near(empty.at(16, 6), window));
    EXPECT_TRUE(is_near(mark(dark, true, {}).at(16, 6), line, smooth));
    EXPECT_TRUE(is_near(mark(dark, false, disabled).at(16, 7), pale));

    // the check mark's valley, the middle of the bar and of the disk
    const test::Image checked = mark(dark, false, on);
    EXPECT_TRUE(is_near(checked.at(16, 9), accent));
    EXPECT_TRUE(is_near(checked.at(14, 19), window, smooth));
    const test::Image mixed =
        mark(dark, false, ControlState::partially_activated);
    EXPECT_TRUE(is_near(mixed.at(15, 15), window));
    EXPECT_TRUE(is_near(mixed.at(15, 19), accent));
    const test::Image chosen = mark(dark, true, on);
    EXPECT_TRUE(is_near(chosen.at(16, 16), accent));
    EXPECT_TRUE(is_near(chosen.at(16, 9), window, smooth));
    const test::Image fixed = mark(dark, false, on | disabled);
    EXPECT_TRUE(is_near(fixed.at(16, 9), pale));
    EXPECT_TRUE(is_near(fixed.at(14, 19), window, smooth));

    // the veil
    const Rgba8 veil = rgb(dark ? 0x252525 : 0xE5E5E5);
    const Rgba8 tinted = rgb(dark ? 0x20252D : 0xDFE8F5);
    for (const ControlState state :
         {ControlState::hover, ControlState::focused}) {
      EXPECT_TRUE(is_near(mark(dark, false, state).at(16, 3), veil));
      EXPECT_TRUE(is_near(mark(dark, false, on | state).at(16, 3), tinted));
      EXPECT_TRUE(is_near(mark(dark, false, state).at(1, 1), window));
      EXPECT_TRUE(
          is_near(mark(dark, false, disabled | state).at(16, 3), window));
    }
  }
}

TEST(MateriaLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xF9F9F9)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(MateriaLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 48 x 32, the 6 pixels around it included, off,
  //   on and disabled, light and dark: its thumb and its track.
  // Success criteria: off, the thumb is at the left of a gray track; on, it is
  //   at the right in the accent, on a track half as strong; disabled, both are
  //   paler.
  // Why it matters: the thumb's side tells the state without color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 48, 32,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(16, 16), rgb(dark ? 0xA0A0A0 : 0xFFFFFF)));
    EXPECT_TRUE(is_near(off.at(36, 16), rgb(dark ? 0x4F4F4F : 0xB9B9B9)));
    EXPECT_TRUE(is_near(off.at(36, 7), rgb(dark ? 0x121212 : 0xF9F9F9)));
    const test::Image on = toggle(ControlState::activated);
    EXPECT_TRUE(is_near(on.at(32, 16), rgb(dark ? 0x8AB4F8 : 0x1967D2)));
    EXPECT_TRUE(is_near(on.at(12, 16), rgb(dark ? 0x4E6385 : 0x88AFE5)));
    const test::Image disabled =
        toggle(ControlState::activated | ControlState::disabled);
    EXPECT_TRUE(is_near(disabled.at(32, 16), rgb(dark ? 0x4E6385 : 0x8AB1E6)));
    EXPECT_TRUE(is_near(disabled.at(12, 16), rgb(dark ? 0x303A4B : 0xC1D5F0)));
  }
}

TEST(MateriaLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: the accent before the position,
  //   the gray groove after it; the vertical one fills from below; disabled
  //   both are gray.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x1967D2), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 3), rgb(0x1967D2)));
  EXPECT_TRUE(is_near(progress.at(30, 6), rgb(0x1967D2)));
  EXPECT_TRUE(is_near(progress.at(30, 2), rgb(0xF9F9F9)));
  EXPECT_TRUE(is_near(progress.at(50, 4), rgb(0xDCDCDC)));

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
  const Rgba8 filled = rgb(0x1967D2);
  const Rgba8 empty = rgb(0xB9B9B9);
  const test::Image across =
      slider(layout::Orientation::horizontal, 100, 10, {});
  EXPECT_TRUE(is_near(across.at(30, 4), filled));
  EXPECT_TRUE(is_near(across.at(30, 5), filled));
  EXPECT_TRUE(is_near(across.at(50, 4), empty));
  EXPECT_TRUE(is_near(across.at(50, 3), rgb(0xF9F9F9)));
  const test::Image upright =
      slider(layout::Orientation::vertical, 10, 100, {});
  EXPECT_TRUE(is_near(upright.at(4, 70), filled));
  EXPECT_TRUE(is_near(upright.at(4, 50), empty));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 10, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 4), rgb(0xB9B9B9)));
  EXPECT_TRUE(is_near(disabled.at(50, 4), rgb(0xDCDCDC)));
}

TEST(MateriaLookTest, MarksTheThumbUnderTheMouse) {
  // What is tested: a slider's thumb in its square of 32 x 32, at rest, under
  //   the mouse, pressed, with the focus and disabled: its middle and the round
  //   veil around it.
  // Success criteria: a disk of 12 in the accent, gray when disabled; the
  //   measured veil, stronger while it is pressed, none at rest.
  // Why it matters: it tells that the thumb is taken.
  struct Case {
    ControlStateFlags flags;
    std::uint32_t disk = 0;
    std::uint32_t veil = 0;
  };
  for (const Case& check :
       {Case{.flags = {}, .disk = 0x1967D2, .veil = 0xF9F9F9},
        Case{.flags = ControlState::hover, .disk = 0x1967D2, .veil = 0xDFE8F5},
        Case{
            .flags = ControlState::focused, .disk = 0x1967D2, .veil = 0xDFE8F5},
        Case{
            .flags = ControlState::clicked, .disk = 0x1967D2, .veil = 0xC6D7F0},
        Case{.flags = ControlState::disabled,
             .disk = 0xB9B9B9,
             .veil = 0xF9F9F9}}) {
    SCOPED_TRACE(testing::Message()
                 << "disk " << check.disk << ", veil " << check.veil);
    // the sizes grow with the font, so does the square
    const float side = std::round(
        32 * text::TextSystem::get_default().font_size(text::FontRole::plain) /
        (10.0F * 96 / 72));
    const test::Image image =
        drawn(false, side, side,
              [&check](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                look.draw_slider_thumb(context, rect, {}, check.flags,
                                       layout::Orientation::horizontal);
              });
    const auto middle = static_cast<std::int32_t>(side / 2);
    EXPECT_TRUE(is_near(image.at(middle, middle), rgb(check.disk)));
    EXPECT_TRUE(is_near(image.at(middle, 2), rgb(check.veil)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xF9F9F9)));
  }
}

TEST(MateriaLookTest, UnderlinesTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: the selected one has a line of 2 pixels in the accent at
  //   its page and nothing else; the other one has a veil under the mouse,
  //   which leaves the page's border free.
  // Why it matters: tabs can be at any side of their page; a line at the wrong
  //   side would point away from it.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected, ControlStateFlags flags) {
      return drawn(false, 40, 40,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     if (selected) {
                       look.draw_active_tab(context, rect, {}, flags,
                                            look::all_borders, side);
                     } else {
                       look.draw_inactive_tab(context, rect, {}, flags,
                                              look::all_borders, side);
                     }
                   });
    };
    // the pixel \a depth from the bar's outer edge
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
    const test::Image active = tab(true, {});
    const test::Image other = tab(false, {});
    const test::Image hover = tab(false, ControlState::hover);
    const Rgba8 window = rgb(0xF9F9F9);
    EXPECT_TRUE(is_near(at_depth(active, 0), window));
    EXPECT_TRUE(is_near(at_depth(active, 37), window));
    EXPECT_TRUE(is_near(at_depth(active, 38), rgb(0x1967D2)));
    EXPECT_TRUE(is_near(at_depth(active, 39), rgb(0x1967D2)));
    EXPECT_TRUE(is_near(at_depth(other, 0), window));
    EXPECT_TRUE(is_near(at_depth(other, 39), window));
    EXPECT_TRUE(is_near(at_depth(hover, 0), window));
    EXPECT_TRUE(is_near(at_depth(hover, 20), rgb(0xEFEFEF)));
    EXPECT_TRUE(is_near(at_depth(hover, 39), window));
  }
}

TEST(MateriaLookTest, ColorsTheScrollBarsThumb) {
  // What is tested: a vertical scroll bar of 17 x 100 with a thumb from 20 to
  //   60, at rest, under the mouse, pressed, and with nothing to scroll.
  // Success criteria: the measured trough with a line at its left, and the
  //   thumb of 8 pixels; darker under the mouse and still darker while it is
  //   pressed; neither with nothing to scroll.
  // Why it matters: a trough alone would look like a thumb over the whole
  //   length.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(false, 17, 100,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const auto upright = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, flags,
                                               upright);
                   gfx::Rect thumb{0, 20, 17, 60};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              upright, look::KnobStyle::none);
                 });
  };
  const test::Image rest = bar({});
  EXPECT_TRUE(is_near(rest.at(0, 40), rgb(0xE1E1E1)));
  EXPECT_TRUE(is_near(rest.at(1, 80), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(16, 80), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(4, 40), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(5, 40), rgb(0x9E9E9E)));
  EXPECT_TRUE(is_near(rest.at(12, 40), rgb(0x9E9E9E)));
  EXPECT_TRUE(is_near(rest.at(13, 40), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(bar(ControlState::hover).at(8, 40), rgb(0x858585)));
  EXPECT_TRUE(is_near(bar(ControlState::clicked).at(8, 40), rgb(0x666666)));
  const test::Image idle = bar(ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(8, 40), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(idle.at(8, 80), rgb(0xFFFFFF)));
}

TEST(MateriaLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 28 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: The measured gray from edge to edge; the usual text.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = materialook::materia_palette(dark);
    const test::Image image =
        drawn(dark, 60, 28,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_background(context, rect, {}, {});
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x404040 : 0xD4D4D4)));
    EXPECT_TRUE(is_near(image.at(30, 27), rgb(dark ? 0x404040 : 0xD4D4D4)));
    EXPECT_EQ(
        materialook::create_materia_look()->menu_bar_item_text_color(palette),
        color(dark ? 0xE2E2E2 : 0x212121));
  }
}

TEST(MateriaLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 28, 4 below its
  //   top, light and dark, and the mark of an item.
  // Success criteria: the measured colors of the menu and the item, which fills
  //   the menu's width; the mark is a check box as in a window, its sign in the
  //   menu's color; the corners are round.
  // Why it matters: the selected item is what a click or Enter will do.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto text = color(dark ? 0xE2E2E2 : 0x212121);
    const test::Image image =
        drawn(dark, 66, 60,
              [&text](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{0, 4, 66, 32};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
                look.draw_menu_item_mark(context, {0, 32, 32, 58}, text, {});
              });
    const Rgba8 menu = rgb(dark ? 0x2E2E2E : 0xFFFFFF);
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x121212 : 0xF9F9F9), 6));
    EXPECT_TRUE(is_near(image.at(0, 15), rgb(dark ? 0x3E3E3E : 0xEBEBEB)));
    EXPECT_TRUE(is_near(image.at(65, 5), rgb(dark ? 0x3E3E3E : 0xEBEBEB)));
    EXPECT_TRUE(is_near(image.at(50, 50), menu));
    // the check box, which grows with the font: the accent, and in it the sign
    int accents = 0;
    int signs = 0;
    for (std::int32_t x = 10; x < 22; x++) {
      for (std::int32_t y = 39; y < 51; y++) {
        const Rgba8 found = image.at(x, y);
        accents += is_near(found, rgb(dark ? 0x8AB4F8 : 0x1967D2)) ? 1 : 0;
        signs += is_near(found, menu, 8) ? 1 : 0;
      }
    }
    EXPECT_GT(accents, 60);
    EXPECT_GT(signs, 4);
  }
}

TEST(MateriaLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 36 with the two buttons of a spinner in
  //   its end, 32 x 34 each, at rest, and pressed with the focus.
  // Success criteria: The buttons are the field's surface; pressed they have a
  //   round veil within their own area; the field's line stays below them. The
  //   sign's area is a square in the middle.
  // Why it matters: The theme has one field for text and buttons; the buttons
  //   are drawn over a part of it.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(false, 110, 36,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   const look::BorderFlags level =
                       look::Border::top | look::Border::bottom;
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                   gfx::Rect first{46, 0, 78, 34};
                   look.draw_spinner_button(context, first, {}, flags, level);
                   gfx::Rect last{78, 0, 110, 34};
                   look.draw_spinner_button(context, last, {}, flags,
                                            level | look::Border::right);
                   *sign = last;
                 });
  };
  gfx::Rect sign{};
  const test::Image rest = field({}, &sign);
  for (const std::int32_t x : {20, 47, 62, 94, 109}) {
    EXPECT_TRUE(is_near(rest.at(x, 17), rgb(0xEFEFEF))) << x;
    EXPECT_TRUE(is_near(rest.at(x, 35), rgb(0xB1B1B1))) << x;
  }
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(20, 17), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(marked.at(94, 17), rgb(0xB3B3B3)));
  EXPECT_TRUE(is_near(marked.at(94, 34), rgb(0x1967D2)));
  EXPECT_TRUE(is_near(marked.at(94, 35), rgb(0x1967D2)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 32);
}

TEST(MateriaLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xCACACA)));
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(MateriaLookTest, UnderlinesTextFields) {
  // What is tested: The surface of a text field of 100 x 36 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: The measured colors of the surface and of the line below
  //   it, which is 2 pixels high and in the accent with the focus, red when the
  //   text is invalid; the background of the text is the surface's.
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
       .line = 0xB1B1B1,
       .dark_line = 0x565656,
       .fill = 0xEFEFEF,
       .dark_fill = 0x1B1B1B},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xB1B1B1,
       .dark_line = 0x565656,
       .fill = 0xEFEFEF,
       .dark_fill = 0x1B1B1B},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x1967D2,
       .dark_line = 0x8AB4F8,
       .fill = 0xDDDDDD,
       .dark_fill = 0x2D2D2D},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xD3D3D3,
       .dark_line = 0x363636,
       .fill = 0xEFEFEF,
       .dark_fill = 0x1B1B1B},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .line = 0xD93025,
       .dark_line = 0xF28B82,
       .fill = 0xEFEFEF,
       .dark_fill = 0x1B1B1B},
  };
  const auto look = materialook::create_materia_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette = materialook::materia_palette(dark);
    const gfx::Color panel = palette.get(ColorRole::panel_background);
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const test::Image image = drawn(
          dark, 100, 36,
          [&](const look::ControlLook& given, look::DrawContext& context,
              gfx::Rect& rect) {
            given.draw_text_control_border(context, rect, panel, check.flags);
          });
      const Rgba8 fill = rgb(dark ? check.dark_fill : check.fill);
      const Rgba8 line = rgb(dark ? check.dark_line : check.line);
      EXPECT_TRUE(is_near(image.at(0, 18), fill));
      EXPECT_TRUE(is_near(image.at(50, 0), fill));
      EXPECT_TRUE(is_near(image.at(50, 33), fill));
      const bool focused = check.flags.has(ControlState::focused);
      EXPECT_TRUE(is_near(image.at(50, 34), focused ? line : fill));
      EXPECT_TRUE(is_near(image.at(0, 35), line));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), fill));
    }
  }
}

TEST(MateriaLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: None is bold, column titles have a paler color;
  //   the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = materialook::create_materia_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_TRUE(is_near(
      pixel(look->column_title_text_color(materialook::materia_palette(false))),
      rgb(0x666666)));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(MateriaLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 25 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a tint of the accent from edge to edge, which keeps the
  //   text's color; a paler gray under the mouse; only a sidebar has a color of
  //   its own, the window's.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 25,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = materialook::create_materia_look();
  const look::Palette palette = materialook::materia_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    EXPECT_TRUE(is_near(row(kind, selected).at(0, 0), rgb(0xC3D5EF)));
    EXPECT_TRUE(is_near(row(kind, selected).at(50, 12), rgb(0xC3D5EF)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 12), rgb(0xEFEFEF)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x212121));
    const bool sidebar = kind == look::ListKind::sidebar_list ||
                         kind == look::ListKind::sidebar_outline;
    EXPECT_EQ(look->list_background(palette, kind),
              sidebar ? std::optional(color(0xF9F9F9)) : std::nullopt);
  }
}

TEST(MateriaLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 36, 37 and 24 pixels and 36 x 20 times the font's size
  //   over 10 pt, rounded, with 3 pixels around a button and 6 around the
  //   switch; a text field has room for its text above the line.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = materialook::create_materia_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(36 * factor) + 6);
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(36 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(37 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(24 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(36 * factor) + 12, std::round(20 * factor) + 12}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.bottom, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(MateriaLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = materialook::create_materia_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = materialook::materia_palette(dark);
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
