// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libelementarylook/elementary_look.hpp>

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
  const look::Palette palette = elementarylook::elementary_palette(dark);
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
  draw(*elementarylook::create_elementary_look(), context, rect);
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
  return drawn(dark, 80, 25,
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

TEST(ElementaryLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_elementary_look() twice in one registry, and
  // find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "elementary", the name
  //   "elementary" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(elementarylook::register_elementary_look(registry).has_value());
  const auto again = elementarylook::register_elementary_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(elementarylook::elementary_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "elementary");
  EXPECT_EQ(info.display_name, "elementary");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(ElementaryLookTest, SuppliesTheThemesColors) {
  // What is tested: elementary_palette() light and dark, without an accent and
  //   with elementary's own blueberry, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; dark is recognized as dark; the blueberry given as accent
  //   changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = elementarylook::elementary_palette(false);
  const look::Palette dark = elementarylook::elementary_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  EXPECT_EQ(light.get(ColorRole::panel_background), color(0xFAFAFA));
  EXPECT_EQ(dark.get(ColorRole::panel_background), color(0x333333));
  EXPECT_EQ(light.get(ColorRole::panel_text), color(0x333333));
  EXPECT_EQ(dark.get(ColorRole::panel_text), color(0xFFFFFF));
  EXPECT_EQ(light.get(ColorRole::list_selected_background), color(0xE0E0E0));
  EXPECT_EQ(dark.get(ColorRole::list_selected_background), color(0x575757));
  EXPECT_EQ(light.get(ColorRole::menu_selected_background), color(0xDCDCDC));
  EXPECT_EQ(dark.get(ColorRole::menu_selected_background), color(0x515151));
  EXPECT_EQ(light.get(ColorRole::link_text), color(0x2684D6));
  EXPECT_EQ(dark.get(ColorRole::link_text), color(0x5FABF4));
  EXPECT_EQ(light.get(ColorRole::tool_tip_background), color(0x303030));
  EXPECT_EQ(light.get(ColorRole::success), color(0x3A9104));
  EXPECT_EQ(dark.get(ColorRole::success), color(0x9BDB4D));

  for (const bool is_dark : {false, true}) {
    const look::Palette own = elementarylook::elementary_palette(
        is_dark, color(is_dark ? 0x50A3F3 : 0x58AEF9));
    const look::Palette none = elementarylook::elementary_palette(is_dark);
    const auto supplied =
        elementarylook::create_elementary_look()->colors(is_dark, std::nullopt);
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

TEST(ElementaryLookTest, FollowsAnotherAccent) {
  // What is tested: elementary_palette() with an orange accent and with an
  //   invalid one.
  // Success criteria: focus and progress bar are the orange, links an orange
  //   tone, the window and the selection of lists stay gray; the invalid color
  //   (a NaN) gives the theme's own palette.
  // Why it matters: elementary OS offers ten accents and takes one from the
  //   wallpaper; a blue left over beside an orange focus would look broken, a
  //   NaN would draw nothing.
  const gfx::Color orange = color(0xF37329);
  const look::Palette palette =
      elementarylook::elementary_palette(false, orange);
  for (const ColorRole role :
       {ColorRole::control_highlight, ColorRole::keyboard_navigation,
        ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
  }
  const gfx::Color link = palette.get(ColorRole::link_text);
  EXPECT_GT(link.r, link.b);
  EXPECT_LT(link.r, orange.r);
  EXPECT_EQ(palette.get(ColorRole::list_selected_background), color(0xE0E0E0));
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xFAFAFA));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(elementarylook::elementary_palette(false, broken)
                .get(ColorRole::control_highlight),
            color(0x58AEF9));
}

TEST(ElementaryLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 25 in every state, light and dark: the
  //   border at its top, the first row of its surface, and the surface below it
  //   and at the bottom.
  // Success criteria: the colors measured in the theme; the default button in
  //   tones of the accent; the corner is the window's.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone; without its gradient the dark button would
  //   look flat beside those of other programs.
  struct Colors {
    std::uint32_t line;
    std::uint32_t first;
    std::uint32_t top;
    std::uint32_t bottom;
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
       .light = {.line = 0xC8C8C8,
                 .first = 0xFCFCFC,
                 .top = 0xFAFAFA,
                 .bottom = 0xFAFAFA},
       .dark = {.line = 0x242424,
                .first = 0x525252,
                .top = 0x474747,
                .bottom = 0x414141}},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = {.line = 0xC8C8C8,
                 .first = 0xFCFCFC,
                 .top = 0xFAFAFA,
                 .bottom = 0xFAFAFA},
       .dark = {.line = 0x242424,
                .first = 0x525252,
                .top = 0x474747,
                .bottom = 0x414141}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = {.line = 0xBEBEBE,
                 .first = 0xD9D9D9,
                 .top = 0xEEEEEE,
                 .bottom = 0xEEEEEE},
       .dark = {.line = 0x1E1E1E,
                .first = 0x272727,
                .top = 0x2B2B2B,
                .bottom = 0x2B2B2B}},
      {.name = "on",
       .flags = ControlState::activated,
       .light = {.line = 0xBEBEBE,
                 .first = 0xD9D9D9,
                 .top = 0xEEEEEE,
                 .bottom = 0xEEEEEE},
       .dark = {.line = 0x1E1E1E,
                .first = 0x272727,
                .top = 0x2B2B2B,
                .bottom = 0x2B2B2B}},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = {.line = 0xDEDEDE,
                 .first = 0xF8F8F8,
                 .top = 0xF7F7F7,
                 .bottom = 0xF7F7F7},
       .dark = {.line = 0x2B2B2B,
                .first = 0x393939,
                .top = 0x323232,
                .bottom = 0x323232}},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .light = {.line = 0xDEDEDE,
                 .first = 0xF8F8F8,
                 .top = 0xF7F7F7,
                 .bottom = 0xF7F7F7},
       .dark = {.line = 0x2B2B2B,
                .first = 0x393939,
                .top = 0x323232,
                .bottom = 0x323232}},
      {.name = "default",
       .flags = standard,
       .light = {.line = 0xA4CBED,
                 .first = 0xE5F1FB,
                 .top = 0xDAEBFA,
                 .bottom = 0xD1E6F9},
       .dark = {.line = 0x242424,
                .first = 0x446D95,
                .top = 0x38648E,
                .bottom = 0x32608A}},
      {.name = "default, pressed",
       .flags = standard | ControlState::clicked,
       .light = {.line = 0x94B7D6,
                 .first = 0xD1E6F9,
                 .top = 0xD1E6F9,
                 .bottom = 0xD1E6F9},
       .dark = {.line = 0x172D42,
                .first = 0x2F5B83,
                .top = 0x2F5B83,
                .bottom = 0x2F5B83}},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = {.line = 0xDEDEDE,
                 .first = 0xF8F8F8,
                 .top = 0xF7F7F7,
                 .bottom = 0xF7F7F7},
       .dark = {.line = 0x2B2B2B,
                .first = 0x393939,
                .top = 0x323232,
                .bottom = 0x323232}},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Colors& expected = dark ? check.dark : check.light;
      const test::Image image = button(dark, check.flags);
      constexpr int derived = 8;  // the tones of the accent are computed
      EXPECT_TRUE(is_near(image.at(40, 0), rgb(expected.line), derived));
      EXPECT_TRUE(is_near(image.at(0, 12), rgb(expected.line), derived));
      EXPECT_TRUE(is_near(image.at(40, 24), rgb(expected.line), derived));
      EXPECT_TRUE(is_near(image.at(40, 1), rgb(expected.first), derived));
      EXPECT_TRUE(is_near(image.at(40, 3), rgb(expected.top), 4));
      EXPECT_TRUE(is_near(image.at(40, 22), rgb(expected.bottom), 4));
      constexpr int smooth = 18;  // the corner is round
      EXPECT_TRUE(
          is_near(image.at(0, 0), rgb(dark ? 0x333333 : 0xFAFAFA), smooth));
    }
  }
}

TEST(ElementaryLookTest, RingsTheButtonWithTheFocus) {
  // What is tested: the room around a button and the ring drawn in it, on
  //   84 x 29 pixels, light and dark, for a usual, a flat and a disabled
  //   button.
  // Success criteria: two pixels on every side; there the pale accent, and in
  //   the light variant the accent on the border; a flat button is filled
  //   instead; a disabled one stays as it is.
  // Why it matters: it is the only sign of where the next key press goes.
  const auto look = elementarylook::create_elementary_look();
  EXPECT_EQ(look->button_focus_insets(text::TextSystem::get_default(), {}),
            (look::Insets{.left = 2, .top = 2, .right = 2, .bottom = 2}));
  const auto ring = [](bool dark, ControlStateFlags flags) {
    return drawn(dark, 84, 29,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_button_focus_ring(context, rect, {},
                                                flags | ControlState::focused);
                 });
  };
  const test::Image light = ring(false, {});
  EXPECT_TRUE(is_near(light.at(40, 0), rgb(0xC9E3F9)));
  EXPECT_TRUE(is_near(light.at(1, 14), rgb(0xC9E3F9)));
  EXPECT_TRUE(is_near(light.at(40, 2), rgb(0x58AEF9)));
  EXPECT_TRUE(is_near(light.at(40, 14), rgb(0xFAFAFA)));
  const test::Image dark = ring(true, {});
  EXPECT_TRUE(is_near(dark.at(40, 0), rgb(0x3B546D), 4));
  EXPECT_TRUE(is_near(dark.at(40, 2), rgb(0x333333)));

  const test::Image flat = ring(false, ControlState::flat);
  EXPECT_TRUE(is_near(flat.at(40, 0), rgb(0xFAFAFA)));
  EXPECT_TRUE(is_near(flat.at(40, 14), rgb(0xD1E6F9)));
  EXPECT_TRUE(
      is_near(ring(true, ControlState::flat).at(40, 14), rgb(0x305E89), 5));
  EXPECT_TRUE(
      is_near(ring(false, ControlState::disabled).at(40, 0), rgb(0xFAFAFA)));
}

TEST(ElementaryLookTest, FlatButtonsShowOnlyWhilePressed) {
  // What is tested: a flat button at rest, under the mouse, disabled, pressed
  //   and on.
  // Success criteria: only the window's color, but pressed and on the measured
  //   grays.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xFAFAFA);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags :
       {flat, flat | ControlState::hover, flat | ControlState::disabled}) {
    const test::Image hidden = button(false, flags);
    EXPECT_TRUE(is_near(hidden.at(0, 12), window));
    EXPECT_TRUE(is_near(hidden.at(40, 12), window));
    EXPECT_TRUE(is_near(hidden.at(40, 24), window));
  }
  EXPECT_TRUE(is_near(button(false, flat | ControlState::clicked).at(40, 12),
                      rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(button(false, flat | ControlState::activated).at(40, 12),
                      rgb(0xDCDCDC)));
}

TEST(ElementaryLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 15 x 15 with 5 pixels
  //   around them, off, pressed, on, mixed, disabled and with the focus: a
  //   pixel of the border, one of the surface and one of the mark.
  // Success criteria: the measured colors: off as a button, on in the accent
  //   with a white check mark, also in the radio button; mixed a dark bar in
  //   the box of one that is off; the ring of the focus outside the box.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(false, 25, 25,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   rect = {5, 5, 20, 20};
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
       {Case{.flags = {}, .line = 0xC8C8C8, .fill = 0xFAFAFA},
        Case{.flags = ControlState::hover, .line = 0xC8C8C8, .fill = 0xFAFAFA},
        Case{
            .flags = ControlState::clicked, .line = 0xBEBEBE, .fill = 0xEEEEEE},
        Case{.flags = ControlState::disabled,
             .line = 0xDEDEDE,
             .fill = 0xF6F6F6},
        Case{.flags = on, .line = 0x468BC7, .fill = 0x74BCFA},
        Case{.flags = on | ControlState::disabled,
             .line = 0xDEDEDE,
             .fill = 0xF6F6F6}}) {
    SCOPED_TRACE(testing::Message()
                 << "line " << check.line << ", fill " << check.fill);
    constexpr int derived = 5;
    const test::Image box = mark(false, check.flags);
    EXPECT_TRUE(is_near(box.at(12, 5), rgb(check.line), derived));
    EXPECT_TRUE(is_near(box.at(12, 8), rgb(check.fill), derived));
    EXPECT_TRUE(is_near(box.at(12, 4), rgb(0xFAFAFA)));
    EXPECT_TRUE(
        is_near(mark(true, check.flags).at(12, 8), rgb(check.fill), derived));
  }
  // the check mark's valley
  const Rgba8 white = rgb(0xFFFFFF);
  EXPECT_TRUE(is_near(mark(false, on).at(11, 15), white, 10));
  EXPECT_TRUE(is_near(mark(true, on).at(11, 15), white, 10));
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(12, 12), rgb(0x333333)));
  EXPECT_TRUE(is_near(mixed.at(12, 16), rgb(0xFAFAFA)));
  const test::Image focused = mark(false, ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(12, 3), rgb(0xC9E3F9)));
  EXPECT_TRUE(is_near(focused.at(12, 5), rgb(0x58AEF9)));
}

TEST(ElementaryLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xFAFAFA)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(ElementaryLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 56 x 31, the room of the focus around it
  //   included, off, on and with the focus, light and dark.
  // Success criteria: off, the thumb is at the left of a gray track; on, at the
  //   right of the accent; the ring lies outside the track.
  // Why it matters: the thumb's side tells the state without color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 56, 31,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    const Rgba8 thumb = rgb(dark ? 0x444444 : 0xFAFAFA);
    const Rgba8 track = rgb(dark ? 0x2E2E2E : 0xEEEEEE);
    const Rgba8 accent = rgb(dark ? 0x50A4F3 : 0x68B6FA);
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(15, 15), thumb));
    EXPECT_TRUE(is_near(off.at(42, 15), track));
    const test::Image on = toggle(ControlState::activated);
    EXPECT_TRUE(is_near(on.at(40, 15), thumb));
    EXPECT_TRUE(is_near(on.at(12, 15), accent, 4));
    EXPECT_TRUE(is_near(on.at(28, 0), rgb(dark ? 0x333333 : 0xFAFAFA)));
    EXPECT_TRUE(is_near(toggle(ControlState::focused).at(35, 0),
                        rgb(dark ? 0x3B546D : 0xC9E3F9), 4));
  }
}

TEST(ElementaryLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: the accent before the position of the progress bar, dark
  //   gray before that of the slider, which has no accent in the theme; after
  //   it the pale groove; the vertical one fills from below; disabled the
  //   filled part is pale.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x58AEF9), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 4), rgb(0x72BAFA), 6));
  EXPECT_TRUE(is_near(progress.at(30, 0), rgb(0x468BC7)));
  EXPECT_TRUE(is_near(progress.at(50, 4), rgb(0xFAFAFA)));
  EXPECT_TRUE(is_near(progress.at(50, 0), rgb(0xC8C8C8)));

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
  EXPECT_TRUE(is_near(across.at(30, 5), rgb(0x656565)));
  EXPECT_TRUE(is_near(across.at(30, 2), rgb(0x414141)));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(across.at(50, 2), rgb(0xBEBEBE)));
  const test::Image upright =
      slider(layout::Orientation::vertical, 10, 100, {});
  EXPECT_TRUE(is_near(upright.at(5, 70), rgb(0x656565)));
  EXPECT_TRUE(is_near(upright.at(5, 50), rgb(0xEEEEEE)));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 10, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 5), rgb(0xBEBEBE)));
  EXPECT_TRUE(is_near(disabled.at(50, 5), rgb(0xEEEEEE)));
}

TEST(ElementaryLookTest, HidesTheThumbOfADisabledSlider) {
  // What is tested: a slider's thumb in its rectangle of 21 x 21, at rest, with
  //   the focus and disabled.
  // Success criteria: a pale disk with the ring's room around it; the ring in
  //   that room; nothing when disabled.
  // Why it matters: the theme shows by the missing thumb that the value cannot
  //   be moved; a ring outside the rectangle would leave traces on the way.
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(true, 21, 21,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          layout::Orientation::horizontal);
                 });
  };
  const Rgba8 window = rgb(0x333333);
  EXPECT_TRUE(is_near(thumb({}).at(10, 10), rgb(0x444444)));
  EXPECT_TRUE(is_near(thumb({}).at(10, 0), window));
  EXPECT_TRUE(
      is_near(thumb(ControlState::focused).at(10, 0), rgb(0x3B546D), 4));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(10, 10), window));
}

TEST(ElementaryLookTest, BoxesTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: the selected tab is a white box with a border, 3 pixels
  //   from the bar's outer edge and 2 from the page; the other one shows only
  //   under the mouse.
  // Why it matters: tabs can be at any side of their page; insets of the wrong
  //   side would push the box into the page.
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
    const Rgba8 window = rgb(0xFAFAFA);
    EXPECT_TRUE(is_near(at_depth(active, 2), window));
    EXPECT_TRUE(is_near(at_depth(active, 3), rgb(0xC2C2C2)));
    EXPECT_TRUE(is_near(at_depth(active, 20), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(at_depth(active, 37), rgb(0xC2C2C2)));
    EXPECT_TRUE(is_near(at_depth(active, 38), window));
    EXPECT_TRUE(is_near(tab(false, {}).at(20, 20), window));
    EXPECT_TRUE(
        is_near(tab(false, ControlState::hover).at(20, 20), rgb(0xE6E6E6)));
  }
}

TEST(ElementaryLookTest, WidensTheThumbUnderTheMouse) {
  // What is tested: a vertical scroll bar of 14 x 100 with a thumb from 20 to
  //   60, at rest, under the mouse, and with nothing to scroll.
  // Success criteria: a gray trough 8 wide; the thumb 4 wide at rest and 10
  //   under the mouse; neither with nothing to scroll.
  // Why it matters: a trough alone would look like a thumb over the whole
  //   length.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(false, 14, 100,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const auto upright = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, flags,
                                               upright);
                   gfx::Rect thumb{0, 20, 14, 60};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              upright, look::KnobStyle::none);
                 });
  };
  const Rgba8 window = rgb(0xFAFAFA);
  const test::Image rest = bar({});
  EXPECT_TRUE(is_near(rest.at(2, 40), window));
  EXPECT_TRUE(is_near(rest.at(3, 40), rgb(0xD2D2D2)));
  EXPECT_TRUE(is_near(rest.at(7, 40), rgb(0x828282), 4));
  EXPECT_TRUE(is_near(rest.at(7, 80), rgb(0xD2D2D2)));
  const test::Image wide = bar(ControlState::hover);
  EXPECT_TRUE(is_near(wide.at(2, 40), rgb(0x8E8E8E), 4));
  EXPECT_TRUE(is_near(wide.at(1, 40), window));
  const test::Image idle = bar(ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(7, 40), window));
  EXPECT_TRUE(is_near(idle.at(7, 80), window));
}

TEST(ElementaryLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 26 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: A gray area up to its corners; the text keeps the usual
  //   color.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    const look::Palette palette = elementarylook::elementary_palette(dark);
    const test::Image image =
        drawn(dark, 60, 26,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(30, 25), rgb(dark ? 0x515151 : 0xDCDCDC)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x515151 : 0xDCDCDC)));
    EXPECT_EQ(
        elementarylook::create_elementary_look()->menu_bar_item_text_color(
            palette),
        color(dark ? 0xFFFFFF : 0x333333));
  }
}

TEST(ElementaryLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 27, 7 below its
  //   top, light and dark.
  // Success criteria: the measured colors of the menu, its border and the item,
  //   which fills the menu's width.
  // Why it matters: an item drawn over the border would open the menu's frame.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image =
        drawn(dark, 66, 60,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{1, 7, 65, 34};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(0, 15), rgb(dark ? 0x0D0D0D : 0xC8C8C8)));
    EXPECT_TRUE(is_near(image.at(1, 15), rgb(dark ? 0x515151 : 0xDCDCDC)));
    EXPECT_TRUE(is_near(image.at(33, 15), rgb(dark ? 0x515151 : 0xDCDCDC)));
    EXPECT_TRUE(is_near(image.at(33, 50), rgb(dark ? 0x333333 : 0xFAFAFA)));
  }
}

TEST(ElementaryLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 32 with the button for counting up in its
  //   end, 30 x 30, at rest, and pressed with the focus.
  // Success criteria: The field's surface goes on under the button, with a line
  //   at its left; pressed it is gray; the field's border in the accent stays
  //   around it. The sign's area is a square in the middle.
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
  const test::Image rest = field({}, &sign);
  EXPECT_TRUE(is_near(rest.at(90, 15), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(79, 15), rgb(0xE6E6E6)));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(90, 15), rgb(0xF3F3F3)));
  EXPECT_TRUE(is_near(marked.at(40, 15), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(marked.at(90, 0), rgb(0x58AEF9)));
  EXPECT_TRUE(is_near(marked.at(109, 16), rgb(0x58AEF9)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 30);
}

TEST(ElementaryLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xF3F3F3)));
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(ElementaryLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 32 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: The measured colors of border and surface; the
  //   background of the text is the surface's; an invalid field has a red
  //   border.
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
       .line = 0xC8C8C8,
       .dark_line = 0x242424,
       .fill = 0xFFFFFF,
       .dark_fill = 0x3A3A3A},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xC8C8C8,
       .dark_line = 0x242424,
       .fill = 0xFFFFFF,
       .dark_fill = 0x3A3A3A},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x58AEF9,
       .dark_line = 0x242424,
       .fill = 0xFFFFFF,
       .dark_fill = 0x3A3A3A},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xC2C2C2,
       .dark_line = 0x212121,
       .fill = 0xF3F3F3,
       .dark_fill = 0x2F2F2F},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .line = 0xC6262E,
       .dark_line = 0xED5353,
       .fill = 0xFFFFFF,
       .dark_fill = 0x3A3A3A},
  };
  const auto look = elementarylook::create_elementary_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette = elementarylook::elementary_palette(dark);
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
      EXPECT_TRUE(is_near(image.at(50, 16), fill));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), fill));
    }
  }
}

TEST(ElementaryLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: Only column titles are bold, in a paler color;
  //   the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = elementarylook::create_elementary_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(
      look->column_title_text_color(elementarylook::elementary_palette(false)),
      color(0x5B5B5B));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(ElementaryLookTest, SelectsRowsInGray) {
  // What is tested: a row of 100 x 24 in a list and in a sidebar, selected and
  //   under the mouse, the color of its text, and the background of a sidebar.
  // Success criteria: the measured gray from edge to edge, not the accent; the
  //   usual text color; nothing under the mouse; a sidebar has no color of its
  //   own.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 24,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = elementarylook::create_elementary_look();
  const look::Palette palette = elementarylook::elementary_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::sidebar_list}) {
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xE0E0E0)));
    EXPECT_TRUE(is_near(image.at(50, 12), rgb(0xE0E0E0)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 12), rgb(0xFAFAFA)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x333333));
    EXPECT_FALSE(look->list_background(palette, kind).has_value());
  }
}

TEST(ElementaryLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 25, 27, 28 and 15 pixels and 52 x 27 times the font's
  //   size over the theme's 9 pt (12 pixels), rounded, and the ring's room
  //   around the switch; a text field has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = elementarylook::create_elementary_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (9.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(25 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(27 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(28 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(15 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(52 * factor) + 4, std::round(27 * factor) + 4}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(ElementaryLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = elementarylook::create_elementary_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = elementarylook::elementary_palette(dark);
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
