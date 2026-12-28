// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboxygenlook/oxygen_look.hpp>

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
  const look::Palette palette = oxygenlook::oxygen_palette(dark);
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
  draw(*oxygenlook::create_oxygen_look(), context, rect);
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
  return drawn(dark, 84, 34,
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

TEST(OxygenLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_oxygen_look() twice in one registry, and find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "oxygen", the name
  //   "Oxygen" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(oxygenlook::register_oxygen_look(registry).has_value());
  const auto again = oxygenlook::register_oxygen_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(oxygenlook::oxygen_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "oxygen");
  EXPECT_EQ(info.display_name, "Oxygen");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(OxygenLookTest, SuppliesTheThemesColors) {
  // What is tested: oxygen_palette() light and dark, without an accent and
  //   with the theme's own ones, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; dark is recognized as dark; the own accent given as accent
  //   changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = oxygenlook::oxygen_palette(false);
  const look::Palette dark = oxygenlook::oxygen_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  struct Expected {
    ColorRole role;
    std::uint32_t light;
    std::uint32_t dark;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background,
                 .light = 0xD6D2D0,
                 .dark = 0x262423},
        Expected{
            .role = ColorRole::panel_text, .light = 0x221F1E, .dark = 0xFFE8DF},
        Expected{.role = ColorRole::list_background,
                 .light = 0xFFFFFF,
                 .dark = 0x1E1D1D},
        Expected{.role = ColorRole::list_selected_background,
                 .light = 0x43ACE8,
                 .dark = 0xF79F52},
        Expected{.role = ColorRole::list_selected_item_text,
                 .light = 0xFFFFFF,
                 .dark = 0x262423},
        Expected{
            .role = ColorRole::link_text, .light = 0x0057AE, .dark = 0x58ACFF},
        Expected{.role = ColorRole::tool_tip_background,
                 .light = 0x181513,
                 .dark = 0x181513},
        Expected{
            .role = ColorRole::failure, .light = 0xBF0303, .dark = 0xE25A50}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), rgb(check.light)));
    EXPECT_TRUE(is_near(pixel(dark.get(check.role)), rgb(check.dark)));
  }

  for (const bool is_dark : {false, true}) {
    const look::Palette own = oxygenlook::oxygen_palette(
        is_dark, color(is_dark ? 0xF79F52 : 0x43ACE8));
    const look::Palette none = oxygenlook::oxygen_palette(is_dark);
    const auto supplied =
        oxygenlook::create_oxygen_look()->colors(is_dark, std::nullopt);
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

TEST(OxygenLookTest, FollowsAnotherAccent) {
  // What is tested: oxygen_palette() with an orange accent, with a yellow and
  //   with an invalid one.
  // Success criteria: focus, progress bar and selected rows are the orange,
  //   links an orange tone, the window stays gray; text on the yellow is dark;
  //   the invalid color (a NaN) gives the theme's own palette.
  // Why it matters: a blue left over beside an orange selection would look
  //   broken, white on yellow could not be read, a NaN would draw nothing.
  const gfx::Color orange = color(0xF37329);
  const look::Palette palette = oxygenlook::oxygen_palette(false, orange);
  for (const ColorRole role :
       {ColorRole::keyboard_navigation, ColorRole::status_bar,
        ColorRole::list_selected_background}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
  }
  const gfx::Color link = palette.get(ColorRole::link_text);
  EXPECT_GT(link.r, link.b);
  EXPECT_LT(link.r, orange.r);
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xD6D2D0));
  EXPECT_LT(oxygenlook::oxygen_palette(false, color(0xF9C440))
                .get(ColorRole::list_selected_item_text)
                .r,
            0.5F);

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      oxygenlook::oxygen_palette(false, broken).get(ColorRole::status_bar),
      color(0x43ACE8));
}

TEST(OxygenLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 84 x 34, with the room for its shadow, in every
  //   state, light and dark: the pixels next to its surface above, below and at
  //   the side, its line of light, and its surface above and below.
  // Success criteria: the colors measured in the theme: a shadow, instead of
  //   it a glow under the mouse and with the focus, and neither on a button
  //   that is pressed or on, which has the light below it; the corner is the
  //   window's.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by the light around them alone.
  struct Colors {
    std::uint32_t above;
    std::uint32_t top;
    std::uint32_t first;
    std::uint32_t last;
    std::uint32_t below;
    std::uint32_t side;
  };
  struct Case {
    const char* name;
    ControlStateFlags flags;
    Colors light;
    Colors dark;
  };
  const ControlStateFlags standard = ControlState::default_button;
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .light = {.above = 0xCAC6C4,
                 .top = 0xFCFCFC,
                 .first = 0xF7F6F5,
                 .last = 0xE9E7E5,
                 .below = 0x82807E,
                 .side = 0xACA8A7},
       .dark = {.above = 0x242221,
                .top = 0x5C5550,
                .first = 0x544E4A,
                .last = 0x423D3A,
                .below = 0x1E1C1B,
                .side = 0x21201E}},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = {.above = 0x78D5FA,
                 .top = 0xFCFCFC,
                 .first = 0xF7F6F5,
                 .last = 0xE9E7E5,
                 .below = 0x72CFF4,
                 .side = 0x77D3F7},
       .dark = {.above = 0xE9D1BE,
                .top = 0x5C5551,
                .first = 0x544E4A,
                .last = 0x423D3A,
                .below = 0xE9D1BE,
                .side = 0xE5CEBB}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = {.above = 0xD6D2D0,
                 .top = 0x94918F,
                 .first = 0xEEEDEB,
                 .last = 0xEAE8E7,
                 .below = 0xE5E2E1,
                 .side = 0xD6D2D0},
       .dark = {.above = 0x262423,
                .top = 0x242220,
                .first = 0x4D4743,
                .last = 0x443F3B,
                .below = 0x3A3634,
                .side = 0x262423}},
      {.name = "focus",
       .flags = ControlState::focused,
       .light = {.above = 0x49ABDB,
                 .top = 0xFCFCFB,
                 .first = 0xF7F6F5,
                 .last = 0xE9E7E5,
                 .below = 0x43A5D5,
                 .side = 0x49A9D9},
       .dark = {.above = 0xDCC3B2,
                .top = 0x5C5551,
                .first = 0x544E4A,
                .last = 0x423D3A,
                .below = 0xDCC3B2,
                .side = 0xD8C0AF}},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = {.above = 0xCAC6C4,
                 .top = 0xFCFBFB,
                 .first = 0xF3F2F1,
                 .last = 0xDFDCD9,
                 .below = 0x827F7E,
                 .side = 0xACA8A6},
       .dark = {.above = 0x242221,
                .top = 0x5A534E,
                .first = 0x524C48,
                .last = 0x3F3B37,
                .below = 0x1D1C1A,
                .side = 0x211F1E}},
      {.name = "on",
       .flags = ControlState::activated,
       .light = {.above = 0xD6D2D0,
                 .top = 0x93918F,
                 .first = 0xECEAE8,
                 .last = 0xE6E4E2,
                 .below = 0xE5E2E1,
                 .side = 0xD6D2D0},
       .dark = {.above = 0x262423,
                .top = 0x23211F,
                .first = 0x494440,
                .last = 0x403C38,
                .below = 0x393533,
                .side = 0x262423}},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .light = {.above = 0xD6D2D0,
                 .top = 0x93908E,
                 .first = 0xE6E4E2,
                 .last = 0xDDDAD7,
                 .below = 0xE5E2E1,
                 .side = 0xD6D2D0},
       .dark = {.above = 0x262423,
                .top = 0x22201F,
                .first = 0x47423E,
                .last = 0x3E3936,
                .below = 0x383432,
                .side = 0x262423}},
      {.name = "default",
       .flags = standard,
       .light = {.above = 0xCAC6C4,
                 .top = 0xFCFCFC,
                 .first = 0xF9F9F8,
                 .last = 0xF0EEED,
                 .below = 0x82807E,
                 .side = 0xACA8A6},
       .dark = {.above = 0x242321,
                .top = 0x635C57,
                .first = 0x5C5651,
                .last = 0x4A4541,
                .below = 0x1F1E1C,
                .side = 0x22201F}},
      {.name = "default, hover",
       .flags = standard | ControlState::hover,
       .light = {.above = 0x78D5FA,
                 .top = 0xFCFCFC,
                 .first = 0xF9F9F8,
                 .last = 0xF0EEED,
                 .below = 0x72CFF4,
                 .side = 0x77D3F7},
       .dark = {.above = 0xE9D1BE,
                .top = 0x635C57,
                .first = 0x5C5651,
                .last = 0x4A4541,
                .below = 0xE9D1BF,
                .side = 0xE5CEBB}},
      {.name = "default, pressed",
       .flags = standard | ControlState::clicked,
       .light = {.above = 0xD6D2D0,
                 .top = 0x949290,
                 .first = 0xF2F1F0,
                 .last = 0xF1EFEE,
                 .below = 0xE5E2E1,
                 .side = 0xD6D2D0},
       .dark = {.above = 0x262423,
                .top = 0x262422,
                .first = 0x554F4A,
                .last = 0x4C4743,
                .below = 0x3D3936,
                .side = 0x262423}},
      {.name = "default, focus",
       .flags = standard | ControlState::focused,
       .light = {.above = 0x49ABDB,
                 .top = 0xFCFCFC,
                 .first = 0xF9F9F8,
                 .last = 0xF0EEED,
                 .below = 0x43A5D5,
                 .side = 0x49A9D9},
       .dark = {.above = 0xDCC3B2,
                .top = 0x635C57,
                .first = 0x5C5651,
                .last = 0x4A4541,
                .below = 0xDCC3B2,
                .side = 0xD8C0AF}},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = {.above = 0xC9C6C4,
                 .top = 0xFAF9F9,
                 .first = 0xEFEDEC,
                 .last = 0xD7D3CF,
                 .below = 0x827F7D,
                 .side = 0xABA8A6},
       .dark = {.above = 0x242221,
                .top = 0x534D49,
                .first = 0x4B4642,
                .last = 0x383431,
                .below = 0x1C1B19,
                .side = 0x201E1D}},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Colors& expected = dark ? check.dark : check.light;
      const test::Image image = button(dark, check.flags);
      // blended from several layers: some steps off
      constexpr int blended = 8;
      EXPECT_TRUE(is_near(image.at(42, 2), rgb(expected.above), blended));
      EXPECT_TRUE(is_near(image.at(42, 3), rgb(expected.top), blended));
      EXPECT_TRUE(is_near(image.at(42, 5), rgb(expected.first), blended));
      EXPECT_TRUE(is_near(image.at(42, 28), rgb(expected.last), 3));
      EXPECT_TRUE(is_near(image.at(42, 31), rgb(expected.below), blended));
      EXPECT_TRUE(is_near(image.at(2, 17), rgb(expected.side), blended));
      EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x262423 : 0xD6D2D0)));
    }
  }
}

TEST(OxygenLookTest, GlowsInTheAccent) {
  // What is tested: the pixel above a button under the mouse and one with the
  //   focus in a palette with a green accent, and of a button that is disabled
  //   under the mouse.
  // Success criteria: both glows are green, the focus's darker; the disabled
  //   button has its shadow as at rest.
  // Why it matters: the glow is the only sign of where a click or the next key
  //   press goes; the theme's blue beside a green selection would look broken.
  const look::Palette palette =
      oxygenlook::oxygen_palette(false, color(0x3A9A35));
  const auto above = [&palette](ControlStateFlags flags) {
    return drawn(false, 84, 34,
                 [&](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look::DrawContext green{.canvas = context.canvas,
                                           .caps = context.caps,
                                           .palette = palette,
                                           .text = context.text,
                                           .scale = 1};
                   look.draw_button_frame(green, rect, {}, {}, flags);
                 })
        .at(42, 2);
  };
  const Rgba8 hover = above(ControlState::hover);
  const Rgba8 focus = above(ControlState::focused);
  EXPECT_GT(hover.g, hover.b + 20);
  EXPECT_GT(focus.g, focus.b + 20);
  EXPECT_LT(focus.g, hover.g);
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(above(disabled | ControlState::hover), above(disabled), 0));
}

TEST(OxygenLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button of 84 x 34 at rest, disabled, under the
  //   mouse, with the focus, pressed and on: its edge and its middle.
  // Success criteria: only the window's color at rest and disabled; a line in
  //   the measured colors under the mouse and with the focus; pressed the shade
  //   of a sunk edge; on, a groove's dark bottom.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xD6D2D0);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags : {flat, flat | ControlState::disabled}) {
    const test::Image hidden = button(false, flags);
    EXPECT_TRUE(is_near(hidden.at(1, 17), window));
    EXPECT_TRUE(is_near(hidden.at(42, 17), window));
    EXPECT_TRUE(is_near(hidden.at(42, 32), window));
  }
  const test::Image hover = button(false, flat | ControlState::hover);
  EXPECT_TRUE(is_near(hover.at(42, 1), rgb(0x6ED6FF)));
  EXPECT_TRUE(is_near(hover.at(42, 17), window));
  EXPECT_TRUE(is_near(button(false, flat | ControlState::focused).at(42, 1),
                      rgb(0x3AA7DD)));
  const test::Image pressed = button(false, flat | ControlState::clicked);
  EXPECT_TRUE(is_near(pressed.at(42, 1), rgb(0x908D8B)));
  EXPECT_TRUE(is_near(pressed.at(1, 17), rgb(0xB4B0AF)));
  EXPECT_TRUE(is_near(pressed.at(42, 17), window));
  EXPECT_TRUE(is_near(button(false, flat | ControlState::activated).at(42, 17),
                      rgb(0xB2AAA6)));
}

TEST(OxygenLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 23 x 23, with the room
  //   for their shadow, light, in every state: the pixel left of the surface,
  //   the line of light and the surface in the middle of the height; the signs.
  // Success criteria: the colors measured in the theme; the sign is the text's
  //   color, paler when disabled; between on and off the check mark has gaps.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(false, 23, 23,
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
    std::uint32_t around = 0;
    std::uint32_t light = 0;
    std::uint32_t fill = 0;
    std::uint32_t radio_fill = 0;
  };
  for (const Case& check : {Case{.flags = {},
                                 .around = 0xACA8A7,
                                 .light = 0xFAF9F9,
                                 .fill = 0xEDEBE9,
                                 .radio_fill = 0xD6D2CE},
                            Case{.flags = ControlState::hover,
                                 .around = 0x77D3F7,
                                 .light = 0xF9FBFB,
                                 .fill = 0xEDEBE9,
                                 .radio_fill = 0xD6D2CE},
                            Case{.flags = ControlState::disabled,
                                 .around = 0xACA8A7,
                                 .light = 0xF9F9F8,
                                 .fill = 0xE5E3E0,
                                 .radio_fill = 0xD6D2CE}}) {
    SCOPED_TRACE(check.fill);
    const test::Image box = mark(false, check.flags);
    EXPECT_TRUE(is_near(box.at(2, 11), rgb(check.around), 6));
    EXPECT_TRUE(is_near(box.at(3, 11), rgb(check.light), 3));
    EXPECT_TRUE(is_near(box.at(11, 11), rgb(check.fill), 3));
    EXPECT_TRUE(
        is_near(mark(true, check.flags).at(11, 11), rgb(check.radio_fill), 3));
  }
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(is_near(mark(true, on).at(11, 11), rgb(0x221F1E)));
  EXPECT_TRUE(is_near(mark(true, on | disabled).at(11, 11), rgb(0x969390)));
  // the pixels of the sign in the text's color, or nearly
  const auto sign_pixels = [](const test::Image& image) {
    int count = 0;
    for (std::int32_t y = 4; y < 19; y++) {
      for (std::int32_t x = 4; x < 19; x++) {
        count += image.at(x, y).r < 0x80 ? 1 : 0;
      }
    }
    return count;
  };
  const int whole = sign_pixels(mark(false, on));
  const int dashed =
      sign_pixels(mark(false, ControlState::partially_activated));
  EXPECT_EQ(sign_pixels(mark(false, {})), 0);
  EXPECT_GT(whole, 15);
  EXPECT_LT(dashed, whole);
  EXPECT_GT(dashed, 3);
}

TEST(OxygenLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xD6D2D0)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(OxygenLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 42 x 21, off, on and disabled, light and dark:
  //   the middle of both halves.
  // Success criteria: off, the thumb is at the left of a groove in the measured
  //   color; on, at the right of the accent; disabled, the accent is paler.
  // Why it matters: the thumb's side tells the state without color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 42, 21,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    const Rgba8 thumb = rgb(dark ? 0x514B46 : 0xE6E3E1);
    const Rgba8 accent = rgb(dark ? 0xF79F52 : 0x43ACE8);
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(10, 10), thumb, 4));
    EXPECT_TRUE(is_near(off.at(30, 10), rgb(dark ? 0x211F1E : 0xB2AAA6)));
    const test::Image on = toggle(ControlState::activated);
    EXPECT_TRUE(is_near(on.at(31, 10), thumb, 4));
    EXPECT_TRUE(is_near(on.at(12, 10), accent));
    const test::Image disabled =
        toggle(ControlState::activated | ControlState::disabled);
    EXPECT_FALSE(is_near(disabled.at(12, 10), accent, 20));
  }
}

TEST(OxygenLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 26 at 40 %, and a slider's bar of
  //   100 x 21, at rest, disabled, and with a color for the part before the
  //   thumb.
  // Success criteria: the measured colors: tones of the accent before the
  //   position, the groove with its shade and the light below it after that;
  //   the slider's groove is one color, as in the theme, unless the application
  //   asked for two.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 26,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x43ACE8), 40);
            });
  // the bar's 25 rows begin at the first one here, at the second in the theme
  EXPECT_TRUE(is_near(progress.at(20, 12), rgb(0x59ACDB), 4));
  EXPECT_TRUE(is_near(progress.at(39, 12), rgb(0x43ABE7), 4));
  EXPECT_TRUE(is_near(progress.at(70, 0), rgb(0x77726F), 3));
  EXPECT_TRUE(is_near(progress.at(70, 12), rgb(0xB2AAA6)));
  EXPECT_TRUE(is_near(progress.at(70, 24), rgb(0xEDEBEA), 6));

  const auto slider = [](const std::optional<gfx::Color>& before,
                         ControlStateFlags flags) {
    return drawn(
        false, 100, 21,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(context, rect, {}, before.value_or(bar), bar,
                               0.4F, flags, layout::Orientation::horizontal);
        });
  };
  const test::Image rest = slider(std::nullopt, {});
  for (const std::int32_t x : {20, 70}) {
    EXPECT_TRUE(is_near(rest.at(x, 8), rgb(0x8A8481), 3));
    EXPECT_TRUE(is_near(rest.at(x, 10), rgb(0xB2AAA6)));
    EXPECT_TRUE(is_near(rest.at(x, 13), rgb(0xEDEBEA), 6));
  }
  EXPECT_TRUE(is_near(slider(std::nullopt, ControlState::disabled).at(70, 10),
                      rgb(0xBEB7B3), 3));
  const test::Image colored = slider(color(0xFF0000), {});
  EXPECT_TRUE(is_near(colored.at(20, 10), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(colored.at(70, 10), rgb(0xB2AAA6)));
}

TEST(OxygenLookTest, GlowsAroundTheThumbUnderTheMouse) {
  // What is tested: a slider's thumb in its rectangle of 21 x 21, at rest,
  //   under the mouse, pressed and disabled: the pixel above its surface, and
  //   the surface near its top and its bottom.
  // Success criteria: light above and darker below, the other way round when
  //   pressed; a glow in the measured color under the mouse, none disabled; the
  //   corners stay the window's.
  // Why it matters: it tells that the thumb is taken, and the glow must stay
  //   inside the rectangle, or it would leave traces on the way.
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(false, 21, 21,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          layout::Orientation::horizontal);
                 });
  };
  const test::Image rest = thumb({});
  EXPECT_GT(rest.at(10, 5).r, rest.at(10, 15).r + 15);
  const test::Image pressed = thumb(ControlState::clicked);
  EXPECT_LT(pressed.at(10, 5).r + 15, pressed.at(10, 15).r);
  constexpr int blended = 12;  // the thumb is round
  EXPECT_TRUE(
      is_near(thumb(ControlState::hover).at(10, 2), rgb(0x78D5FA), blended));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(is_near(thumb(disabled | ControlState::hover).at(10, 2),
                      rest.at(10, 2), 0));
  EXPECT_TRUE(is_near(thumb(ControlState::hover).at(0, 0), rgb(0xD6D2D0)));
}

TEST(OxygenLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the row through their middle.
  // Success criteria: the room above both is free; the selected one begins with
  //   its line of light and ends in the window's color, open to the page; the
  //   other one begins a pixel lower, has the measured colors and leaves the
  //   page's row free; under the mouse it glows along the page.
  // Why it matters: tabs can be at any side of their page; a border at the
  //   wrong side would close the selected tab.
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
    const Rgba8 window = rgb(0xD6D2D0);
    // the end of the shadow, which reaches further down than up
    EXPECT_TRUE(is_near(at_depth(active, 0), window, 10));
    EXPECT_TRUE(is_near(at_depth(active, 3), rgb(0xF6F5F5), 4));
    EXPECT_TRUE(is_near(at_depth(active, 4), rgb(0xE9E7E6), 3));
    EXPECT_TRUE(is_near(at_depth(active, 39), window));
    EXPECT_TRUE(is_near(at_depth(other, 3), window));
    EXPECT_TRUE(is_near(at_depth(other, 4), rgb(0xC3BDBA)));
    EXPECT_TRUE(is_near(at_depth(other, 20), rgb(0xCAC5C3)));
    EXPECT_TRUE(is_near(at_depth(other, 39), window));
    EXPECT_TRUE(is_near(at_depth(tab(false, ControlState::hover), 37),
                        rgb(0x7AD4F7), 4));
  }
}

TEST(OxygenLookTest, RaisesTheScrollBarsThumbInItsGroove) {
  // What is tested: a vertical scroll bar of 17 x 140 with a thumb from 20 to
  //   80, at rest, under the mouse, and with nothing to scroll, in the row
  //   through the thumb and in one below it; where the buttons are.
  // Success criteria: the measured colors of the groove and the thumb; a glow
  //   under the mouse; no thumb with nothing to scroll; the groove leaves the
  //   buttons' room free.
  // Why it matters: a groove under the buttons would show behind their arrows,
  //   which have no surface of their own.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(false, 17, 140,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const auto upright = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, flags,
                                               upright);
                   gfx::Rect thumb{0, 20, 17, 80};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              upright, look::KnobStyle::none);
                 });
  };
  const test::Image rest = bar({});
  const Rgba8 window = rgb(0xD6D2D0);
  EXPECT_TRUE(is_near(rest.at(8, 10), window));
  EXPECT_TRUE(is_near(rest.at(0, 100), window));
  EXPECT_TRUE(is_near(rest.at(2, 100), rgb(0x978F8C), 3));
  EXPECT_TRUE(is_near(rest.at(8, 100), rgb(0xB2AAA6)));
  EXPECT_TRUE(is_near(rest.at(14, 100), rgb(0x978F8C), 3));
  EXPECT_TRUE(is_near(rest.at(4, 50), rgb(0xE7E5E2)));
  EXPECT_TRUE(is_near(rest.at(8, 50), rgb(0xD7D4CF), 3));
  EXPECT_LT(rest.at(3, 50).r, 0x90);
  const test::Image hover = bar(ControlState::hover);
  EXPECT_TRUE(is_near(hover.at(3, 50), rgb(0x73CFF3), 8));
  const test::Image idle = bar(ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(8, 50), idle.at(8, 100), 0));
}

TEST(OxygenLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: the background of an open title of 60 x 28 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: the measured colors of a sunk surface with the light
  //   below it; the text keeps the window's color.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = oxygenlook::oxygen_palette(dark);
    const test::Image image =
        drawn(dark, 60, 28,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(30, 0), rgb(dark ? 0x1E1C1B : 0xA09996), 3));
    EXPECT_TRUE(is_near(image.at(30, 14), rgb(dark ? 0x201F1E : 0xB1A9A6)));
    EXPECT_TRUE(is_near(image.at(30, 27), rgb(dark ? 0x363231 : 0xD4D0CE), 24));
    EXPECT_EQ(
        oxygenlook::create_oxygen_look()->menu_bar_item_text_color(palette),
        palette.get(ColorRole::panel_text));
  }
}

TEST(OxygenLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 80 x 157 with a selected item of 29, 31 below its
  //   top, light and dark, and the mark of an item.
  // Success criteria: the measured gradient, line of light and sunk item, which
  //   leaves that line free; the mark is in the text's color.
  // Why it matters: an item drawn over the edge would open the menu's frame.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto text = color(dark ? 0xFFE8DF : 0x221F1E);
    const test::Image image =
        drawn(dark, 80, 157,
              [&text](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{2, 31, 78, 60};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
                look.draw_menu_item_mark(context, {2, 100, 30, 129}, text, {});
              });
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(dark ? 0x4D4946 : 0xF9F9F8)));
    EXPECT_TRUE(is_near(image.at(40, 2), rgb(dark ? 0x33302F : 0xE1DFDD)));
    EXPECT_TRUE(is_near(image.at(1, 45), rgb(dark ? 0x413D3A : 0xEDEBEA)));
    EXPECT_TRUE(is_near(image.at(40, 31), rgb(dark ? 0x22211F : 0xAFA8A5), 3));
    EXPECT_TRUE(is_near(image.at(40, 45), rgb(dark ? 0x262423 : 0xC6C0BD)));
    EXPECT_TRUE(is_near(image.at(40, 150), rgb(dark ? 0x232120 : 0xC1BBB8)));
    int marked = 0;
    for (std::int32_t y = 104; y < 125; y++) {
      for (std::int32_t x = 6; x < 25; x++) {
        marked += is_near(image.at(x, y), pixel(text), 60) ? 1 : 0;
      }
    }
    EXPECT_GT(marked, 12);
    EXPECT_LT(marked, 60);
  }
}

TEST(OxygenLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: a field of 110 x 32 with the button for counting up in its
  //   end, 28 x 28, at rest, and pressed with the focus.
  // Success criteria: the field's surface goes on under the button without a
  //   line; pressed, a glow is around the sign alone; the field's own glow
  //   stays around it. The sign's area is a square in the middle.
  // Why it matters: the theme has one frame around text and buttons; the button
  //   is drawn over a part of the field.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(false, 110, 32,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                   gfx::Rect button{80, 2, 108, 30};
                   look.draw_spinner_button(context, button, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   *sign = button;
                 });
  };
  gfx::Rect sign{};
  const Rgba8 surface = rgb(0xFFFFFF);
  const test::Image rest = field({}, &sign);
  EXPECT_TRUE(is_near(rest.at(94, 16), surface));
  EXPECT_TRUE(is_near(rest.at(80, 16), surface));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_FALSE(is_near(marked.at(94, 16), surface, 20));
  EXPECT_TRUE(is_near(marked.at(83, 16), surface));
  EXPECT_TRUE(is_near(marked.at(94, 1), rgb(0x3CA7DD), 3));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 28);
}

TEST(OxygenLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(OxygenLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 120 x 32 and the background
  //   the look names for its text: at rest, under the mouse, with the focus and
  //   disabled, light and dark, and of an invalid one.
  // Success criteria: the measured colors of the edge, the row inside it and
  //   the surface, with a pixel of the window around; the background of the
  //   text is the surface's; an invalid field glows red over a reddish surface.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Colors {
    std::uint32_t line;
    std::uint32_t second;
    std::uint32_t side;
    std::uint32_t fill;
  };
  struct Case {
    const char* name;
    ControlStateFlags flags;
    Colors light;
    Colors dark;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .light = {.line = 0x908D8B,
                 .second = 0xDBDBDA,
                 .side = 0xB4B0AF,
                 .fill = 0xFFFFFF},
       .dark = {.line = 0x1B1918,
                .second = 0x1B1A1A,
                .side = 0x201E1D,
                .fill = 0x1E1D1D}},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = {.line = 0x70D6FE,
                 .second = 0xB3EAFF,
                 .side = 0x73D6FD,
                 .fill = 0xFFFFFF},
       .dark = {.line = 0xFBE2CD,
                .second = 0x94867B,
                .side = 0xF3DAC6,
                .fill = 0x1E1D1D}},
      {.name = "focus",
       .flags = ControlState::focused,
       .light = {.line = 0x3CA7DD,
                 .second = 0x98D1ED,
                 .side = 0x42A9DC,
                 .fill = 0xFFFFFF},
       .dark = {.line = 0xEDD2BF,
                .second = 0x8C7E74,
                .side = 0xE4CBB9,
                .fill = 0x1E1D1D}},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = {.line = 0x908D8B,
                 .second = 0xD1D1D1,
                 .side = 0xB4B0AE,
                 .fill = 0xF3F3F3},
       .dark = {.line = 0x1A1918,
                .second = 0x1A1919,
                .side = 0x1F1E1D,
                .fill = 0x1D1C1C}},
  };
  const auto look = oxygenlook::create_oxygen_look();
  const auto field = [](bool dark, ControlStateFlags flags) {
    return drawn(dark, 120, 32,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                 });
  };
  for (const bool dark : {false, true}) {
    const look::Palette palette = oxygenlook::oxygen_palette(dark);
    const gfx::Color panel = palette.get(ColorRole::panel_background);
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Colors& expected = dark ? check.dark : check.light;
      const test::Image image = field(dark, check.flags);
      EXPECT_TRUE(is_near(image.at(60, 0), pixel(panel)));
      EXPECT_TRUE(is_near(image.at(60, 1), rgb(expected.line), 3));
      EXPECT_TRUE(is_near(image.at(60, 2), rgb(expected.second), 4));
      EXPECT_TRUE(is_near(image.at(1, 16), rgb(expected.side), 14));
      EXPECT_TRUE(is_near(image.at(60, 16), rgb(expected.fill)));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), rgb(expected.fill)));
    }
    const test::Image invalid = field(dark, ControlState::invalid);
    EXPECT_GT(invalid.at(60, 1).r, invalid.at(60, 1).g + 100);
    EXPECT_GT(invalid.at(60, 16).r, invalid.at(60, 16).g + 10);
  }
}

TEST(OxygenLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: none of them is bold, column titles have the window's
  // text
  //   color; the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = oxygenlook::create_oxygen_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(oxygenlook::oxygen_palette(false)),
            color(0x221F1E));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(OxygenLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 24 in every kind of list, selected, under
  //   the mouse and both, the color of its text, and the background of a
  //   sidebar.
  // Success criteria: the measured gradients and lines in every kind, white
  //   text on the selected one; a sidebar has the window's color.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 24,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const ControlStateFlags hover = ControlState::hover;
  const auto look = oxygenlook::create_oxygen_look();
  const look::Palette palette = oxygenlook::oxygen_palette(false);
  const ControlStateFlags both = selected | hover;
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image marked = row(kind, selected);
    EXPECT_TRUE(is_near(marked.at(50, 0), rgb(0x43ACE8)));
    EXPECT_TRUE(is_near(marked.at(50, 1), rgb(0x75CCFD), 3));
    EXPECT_TRUE(is_near(marked.at(50, 22), rgb(0x46AEEA), 3));
    EXPECT_TRUE(is_near(row(kind, hover).at(50, 1), rgb(0xE3F4FE), 3));
    EXPECT_TRUE(is_near(row(kind, hover).at(50, 23), rgb(0xBBE1F7), 3));
    EXPECT_TRUE(is_near(row(kind, both).at(50, 1), rgb(0x91D7FF), 3));
    EXPECT_TRUE(is_near(row(kind, hover | ControlState::disabled).at(50, 12),
                        rgb(0xD6D2D0)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
  }
  EXPECT_FALSE(
      look->list_background(palette, look::ListKind::list).has_value());
  EXPECT_EQ(look->list_background(palette, look::ListKind::sidebar_list),
            color(0xD6D2D0));
}

TEST(OxygenLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 34, 36 and 23 pixels and 42 x 21 times the font's size
  //   over 10 pt, rounded; a text field has room for its line inside the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = oxygenlook::create_oxygen_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(36 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(23 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(42 * factor), std::round(21 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(OxygenLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = oxygenlook::create_oxygen_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = oxygenlook::oxygen_palette(dark);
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
