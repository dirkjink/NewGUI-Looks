// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libdeepinlook/deepin_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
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
test::Image drawn(bool dark, float width, float height, const Drawing& draw) {
  const look::Palette palette = deepinlook::deepin_palette(dark);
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
  draw(*deepinlook::create_deepin_look(), context, rect);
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
  return drawn(dark, 80, 36,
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

TEST(DeepinLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_deepin_look() twice in one registry, and
  // find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "deepin", the name
  //   "Deepin" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(deepinlook::register_deepin_look(registry).has_value());
  const auto again = deepinlook::register_deepin_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(deepinlook::deepin_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "deepin");
  EXPECT_EQ(info.display_name, "Deepin");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(DeepinLookTest, SuppliesTheThemesColors) {
  // What is tested: deepin_palette() light and dark, without an accent and
  //   with Deepin's own blue, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; dark is recognized as dark; that blue given as accent
  //   changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = deepinlook::deepin_palette(false);
  const look::Palette dark = deepinlook::deepin_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  struct Expected {
    ColorRole role;
    std::uint32_t light;
    std::uint32_t dark;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background,
                 .light = 0xF8F8F8,
                 .dark = 0x252525},
        Expected{
            .role = ColorRole::panel_text, .light = 0x4A4A4A, .dark = 0xBEBEBE},
        Expected{.role = ColorRole::control_background,
                 .light = 0xE5E5E5,
                 .dark = 0x444444},
        Expected{.role = ColorRole::list_background,
                 .light = 0xFFFFFF,
                 .dark = 0x282828},
        Expected{.role = ColorRole::list_selected_background,
                 .light = 0x0081FF,
                 .dark = 0x024CCA},
        Expected{.role = ColorRole::list_selected_item_text,
                 .light = 0xFFFFFF,
                 .dark = 0xFFFFFF},
        Expected{.role = ColorRole::menu_item_text,
                 .light = 0x000000,
                 .dark = 0xFFFFFF},
        Expected{
            .role = ColorRole::link_text, .light = 0x0082FA, .dark = 0x0082FA},
        Expected{.role = ColorRole::tool_tip_background,
                 .light = 0xFFFFFF,
                 .dark = 0x2D2D2D},
        Expected{
            .role = ColorRole::failure, .light = 0xFF5736, .dark = 0xE43F2E}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), rgb(check.light)));
    EXPECT_TRUE(is_near(pixel(dark.get(check.role)), rgb(check.dark)));
  }

  for (const bool is_dark : {false, true}) {
    const look::Palette own = deepinlook::deepin_palette(
        is_dark, color(is_dark ? 0x024CCA : 0x0081FF));
    const look::Palette none = deepinlook::deepin_palette(is_dark);
    const auto supplied =
        deepinlook::create_deepin_look()->colors(is_dark, std::nullopt);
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

TEST(DeepinLookTest, FollowsAnotherAccent) {
  // What is tested: deepin_palette() with an orange accent, with a yellow and
  //   with an invalid one.
  // Success criteria: focus, progress bar and selections are the orange, links
  //   an orange tone, the window stays gray; text on the yellow is dark; the
  //   invalid color (a NaN) gives the theme's own palette.
  // Why it matters: a blue left over beside an orange selection would look
  //   broken, white on yellow could not be read, a NaN would draw nothing.
  const gfx::Color orange = color(0xF37329);
  const look::Palette palette = deepinlook::deepin_palette(false, orange);
  for (const ColorRole role :
       {ColorRole::keyboard_navigation, ColorRole::status_bar,
        ColorRole::list_selected_background,
        ColorRole::menu_selected_background}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
  }
  const gfx::Color link = palette.get(ColorRole::link_text);
  EXPECT_GT(link.r, link.b);
  EXPECT_LT(link.r, orange.r);
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xF8F8F8));
  EXPECT_LT(deepinlook::deepin_palette(false, color(0xF9C440))
                .get(ColorRole::list_selected_item_text)
                .r,
            0.5F);

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      deepinlook::deepin_palette(false, broken).get(ColorRole::status_bar),
      color(0x0081FF));
}

TEST(DeepinLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 36 in every state, light and dark: the
  //   border at its top, and its surface at the top and at the bottom.
  // Success criteria: the colors measured in the theme; the default button and
  //   one that is on in tones of the accent; the corner is the window's.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone; without gradient and border they would look
  //   flat beside those of other programs.
  struct Colors {
    std::uint32_t line;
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
       .light = {.line = 0xDBDBDB, .top = 0xE6E6E6, .bottom = 0xE3E3E3},
       .dark = {.line = 0x5A5A5A, .top = 0x484848, .bottom = 0x414141}},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = {.line = 0xC5C5C5, .top = 0xCFCFCF, .bottom = 0xCCCCCC},
       .dark = {.line = 0x6A6A6A, .top = 0x5A5A5A, .bottom = 0x545454}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = {.line = 0x98A5BF, .top = 0xA0ADC8, .bottom = 0xAAB6CE},
       .dark = {.line = 0x484E70, .top = 0x343B61, .bottom = 0x313962}},
      {.name = "on",
       .flags = ControlState::activated,
       .light = {.line = 0x007BF3, .top = 0x0081FF, .bottom = 0x0081FF},
       .dark = {.line = 0x1B5ECF, .top = 0x024CCA, .bottom = 0x024CCA}},
      {.name = "on, under the mouse",
       .flags = ControlState::activated | ControlState::hover,
       .light = {.line = 0x98A5BF, .top = 0xA0ADC8, .bottom = 0xAAB6CE},
       .dark = {.line = 0x484E70, .top = 0x343B61, .bottom = 0x313962}},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = {.line = 0xE5E5E5, .top = 0xF0F0F0, .bottom = 0xEFEFEF},
       .dark = {.line = 0x434343, .top = 0x2F2F2F, .bottom = 0x2D2D2D}},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .light = {.line = 0x8EBFEF, .top = 0x94C8FA, .bottom = 0x94C8FA},
       .dark = {.line = 0x304466, .top = 0x1A3056, .bottom = 0x1A3056}},
      {.name = "default",
       .flags = standard,
       .light = {.line = 0x1889F3, .top = 0x188FFF, .bottom = 0x0081FF},
       .dark = {.line = 0x1B6AE9, .top = 0x025AE6, .bottom = 0x024CCA}},
      {.name = "default, hover",
       .flags = standard | ControlState::hover,
       .light = {.line = 0x007CF0, .top = 0x0082FB, .bottom = 0x0077E6},
       .dark = {.line = 0x1F74FC, .top = 0x0765FC, .bottom = 0x025AE8}},
      {.name = "default, pressed",
       .flags = standard | ControlState::clicked,
       .light = {.line = 0x006FDD, .top = 0x0075E7, .bottom = 0x0071DB},
       .dark = {.line = 0x1A5ACC, .top = 0x0148C5, .bottom = 0x0143B4}},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = {.line = 0x97C3EF, .top = 0x9DCDFA, .bottom = 0x94C8FA},
       .dark = {.line = 0x31486E, .top = 0x1B345E, .bottom = 0x1A3056}},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Colors& expected = dark ? check.dark : check.light;
      const test::Image image = button(dark, check.flags);
      EXPECT_TRUE(is_near(image.at(40, 0), rgb(expected.line), 5));
      EXPECT_TRUE(is_near(image.at(40, 1), rgb(expected.top), 5));
      EXPECT_TRUE(is_near(image.at(40, 34), rgb(expected.bottom), 5));
      // the corner is round
      EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x252525 : 0xF8F8F8)));
    }
  }
}

TEST(DeepinLookTest, RingsTheButtonWithTheFocus) {
  // What is tested: the first rows of a button with the focus, light and dark,
  //   and of one that is disabled too.
  // Success criteria: two rows in the accent, one in the color of documents,
  //   then the surface; no ring on the disabled button.
  // Why it matters: it is the only sign of where the next key press goes; the
  //   surface drawn over it would hide it.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image = button(dark, ControlState::focused);
    const Rgba8 ring = rgb(dark ? 0x024CCA : 0x0081FF);
    EXPECT_TRUE(is_near(image.at(40, 0), ring));
    EXPECT_TRUE(is_near(image.at(40, 1), ring));
    EXPECT_TRUE(is_near(image.at(40, 2), rgb(dark ? 0x282828 : 0xFFFFFF)));
    EXPECT_TRUE(is_near(image.at(40, 3), rgb(dark ? 0x484848 : 0xE6E6E6)));
    EXPECT_TRUE(is_near(image.at(40, 35), ring));
  }
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(is_near(button(false, disabled | ControlState::focused).at(40, 1),
                      button(false, disabled).at(40, 1), 0));
}

TEST(DeepinLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: only the window's color at rest and disabled, else the
  //   surface of a usual button in that state, without its border.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xF8F8F8);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags : {flat, flat | ControlState::disabled}) {
    const test::Image hidden = button(false, flags);
    EXPECT_TRUE(is_near(hidden.at(0, 14), window));
    EXPECT_TRUE(is_near(hidden.at(40, 14), window));
    EXPECT_TRUE(is_near(hidden.at(40, 35), window));
  }
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::activated}) {
    const test::Image shown = button(false, flat | state);
    EXPECT_TRUE(is_near(shown.at(40, 18), button(false, state).at(40, 18), 1));
    EXPECT_TRUE(is_near(shown.at(0, 18), shown.at(1, 18), 1));
  }
}

TEST(DeepinLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 16 x 16 with 5 pixels
  //   around them, light and dark, off, on, in between and disabled: a pixel
  //   of the border, of the surface and of the sign, and the ring of the focus.
  // Success criteria: the measured colors; on, both are filled with the accent;
  //   the check mark reaches out of its box at the right top.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto mark = [dark](bool radio, ControlStateFlags flags) {
      return drawn(dark, 26, 26,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     rect = {5, 5, 21, 21};
                     if (radio) {
                       look.draw_radio_button(context, rect, {}, flags);
                     } else {
                       look.draw_check_box(context, rect, {}, flags);
                     }
                   });
    };
    const Rgba8 window = rgb(dark ? 0x252525 : 0xF8F8F8);
    const Rgba8 inside = rgb(dark ? 0x121212 : 0xF8F8F8);
    const Rgba8 accent = rgb(dark ? 0x024CCA : 0x0081FF);
    const Rgba8 pale = rgb(dark ? 0x1A3056 : 0x94C8FA);
    const ControlStateFlags on = ControlState::activated;
    const ControlStateFlags disabled = ControlState::disabled;

    const test::Image off = mark(false, {});
    EXPECT_TRUE(is_near(off.at(13, 5), rgb(dark ? 0xA3A3A3 : 0x696969)));
    EXPECT_TRUE(is_near(off.at(13, 6), rgb(dark ? 0x7D7D7D : 0x696969)));
    EXPECT_TRUE(is_near(off.at(13, 13), inside));
    const test::Image checked = mark(false, on);
    EXPECT_TRUE(is_near(checked.at(8, 19), accent));
    // the valley of the check mark and its tip
    EXPECT_TRUE(is_near(checked.at(12, 16), rgb(dark ? 0xBEBEBE : 0xFDFDFD)));
    EXPECT_FALSE(is_near(checked.at(21, 4), window, 40));
    EXPECT_TRUE(is_near(off.at(21, 4), window));
    EXPECT_TRUE(is_near(mark(false, on | disabled).at(8, 19), pale));
    const test::Image mixed = mark(false, ControlState::partially_activated);
    EXPECT_TRUE(is_near(mixed.at(13, 13), rgb(dark ? 0xDBDBDB : 0x262626)));
    EXPECT_TRUE(is_near(mixed.at(13, 16), inside));

    EXPECT_TRUE(is_near(mark(true, {}).at(13, 13), inside));
    const test::Image chosen = mark(true, on);
    EXPECT_TRUE(is_near(chosen.at(7, 13), accent));
    EXPECT_TRUE(is_near(chosen.at(13, 13), rgb(dark ? 0x000000 : 0xFFFFFF)));
    EXPECT_TRUE(is_near(mark(true, on | ControlState::hover).at(7, 13),
                        rgb(dark ? 0x0B68FD : 0x339CFF), 3));
    EXPECT_TRUE(is_near(mark(true, on | ControlState::clicked).at(7, 13),
                        rgb(dark ? 0x0246B4 : 0x0077E6), 3));
    EXPECT_TRUE(is_near(mark(true, on | disabled).at(7, 13), pale));

    for (const bool radio : {false, true}) {
      const test::Image focus = mark(radio, ControlState::focused);
      EXPECT_TRUE(is_near(focus.at(13, 2), accent, 40));
      EXPECT_TRUE(is_near(focus.at(13, 3), window, 40));
      EXPECT_TRUE(is_near(
          mark(radio, disabled | ControlState::focused).at(13, 2), window));
    }
  }
}

TEST(DeepinLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xF8F8F8)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(DeepinLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 58 x 32, the room of its focus included, off,
  //   on, disabled and with the focus, light and dark.
  // Success criteria: off, a dark thumb (pale in the dark variant) at the left
  //   of a gray track; on, one in the accent at the right; the track does not
  //   change; the ring of the focus is at the edge.
  // Why it matters: the thumb's side tells the state without color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 58, 32,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    const Rgba8 track = rgb(dark ? 0x515151 : 0xC6C6C6);
    const Rgba8 accent = rgb(dark ? 0x024CCA : 0x0081FF);
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(16, 16), rgb(dark ? 0xCACACA : 0x3C3C3C)));
    EXPECT_TRUE(is_near(off.at(40, 16), track));
    const test::Image on = toggle(ControlState::activated);
    EXPECT_TRUE(is_near(on.at(16, 16), track));
    EXPECT_TRUE(is_near(on.at(40, 16), accent));
    const test::Image disabled =
        toggle(ControlState::activated | ControlState::disabled);
    EXPECT_TRUE(is_near(disabled.at(40, 16), rgb(dark ? 0x1A3056 : 0x94C8FA)));
    EXPECT_TRUE(is_near(toggle(ControlState::focused).at(29, 0), accent));
    EXPECT_TRUE(is_near(off.at(29, 0), rgb(dark ? 0x252525 : 0xF8F8F8)));
  }
}

TEST(DeepinLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 27 at 60 %, and a slider's bar of
  //   100 x 9, horizontal and vertical, with the look's own color and with one
  //   the application asks for.
  // Success criteria: the progress bar goes from the accent to a paler tone of
  //   it and is gray after its position; the slider's groove is a row of dashes
  //   in one color, two pixels on and one off, unless the application names
  //   one for the part before the thumb.
  // Why it matters: a progress bar's only message is where the color ends; an
  //   application's color on a slider must not be lost.
  const test::Image progress =
      drawn(false, 100, 27,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x0081FF), 60);
            });
  EXPECT_TRUE(is_near(progress.at(1, 13), rgb(0x0182FF), 4));
  EXPECT_TRUE(is_near(progress.at(57, 13), rgb(0x4BA8FF), 6));
  EXPECT_TRUE(is_near(progress.at(70, 13), rgb(0xE0E0E0)));
  EXPECT_TRUE(is_near(progress.at(0, 0), rgb(0xF8F8F8)));

  const auto slider = [](layout::Orientation orientation, float width,
                         float height, bool colored, ControlStateFlags flags) {
    return drawn(false, width, height,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   look.draw_slider_bar(context, rect, {},
                                        colored ? color(0xFF0000) : bar, bar,
                                        0.4F, flags, orientation);
                 });
  };
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  const Rgba8 dash = rgb(0xBFBFBF);
  const Rgba8 window = rgb(0xF8F8F8);
  const test::Image plain = slider(across, 100, 9, false, {});
  EXPECT_TRUE(is_near(plain.at(30, 4), dash));
  EXPECT_TRUE(is_near(plain.at(31, 4), dash));
  EXPECT_TRUE(is_near(plain.at(32, 4), window));
  EXPECT_TRUE(is_near(plain.at(60, 4), dash));
  EXPECT_TRUE(is_near(plain.at(30, 0), window));
  EXPECT_TRUE(
      is_near(slider(across, 100, 9, false, ControlState::disabled).at(30, 4),
              rgb(0xE1E1E1)));
  const test::Image colored = slider(across, 100, 9, true, {});
  EXPECT_TRUE(is_near(colored.at(30, 4), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(colored.at(60, 4), dash));
  // a vertical one fills from below
  const test::Image up = slider(upright, 9, 100, true, {});
  EXPECT_TRUE(is_near(up.at(4, 90), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(up.at(4, 30), dash));
}

TEST(DeepinLookTest, FillsTheSlidersThumb) {
  // What is tested: a slider's thumb of 20 x 24, at rest, with the focus and
  //   disabled, and the size the look asks for, horizontal and vertical.
  // Success criteria: the accent, disabled a pale one; with the focus a gap in
  //   it; a horizontal thumb is no higher than the slider has room for.
  // Why it matters: a higher thumb would be cut off at the slider's top.
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(false, 20, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          layout::Orientation::horizontal);
                 });
  };
  EXPECT_TRUE(is_near(thumb({}).at(10, 2), rgb(0x0081FF)));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(10, 2), rgb(0x94C8FA)));
  const test::Image focus = thumb(ControlState::focused);
  EXPECT_TRUE(is_near(focus.at(10, 0), rgb(0x0081FF)));
  EXPECT_TRUE(is_near(focus.at(10, 2), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(focus.at(10, 12), rgb(0x0081FF)));

  const auto look = deepinlook::create_deepin_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto across =
      look->slider_thumb_size(system, layout::Orientation::horizontal);
  const auto upright =
      look->slider_thumb_size(system, layout::Orientation::vertical);
  if (!across.has_value() || !upright.has_value()) {
    FAIL() << "the look names no size";
  }
  EXPECT_LE(across->h, 19);
  EXPECT_EQ(across->w, upright->h);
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

TEST(DeepinLookTest, DrawsTabsAsPills) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, and the color of the selected one's label.
  // Success criteria: a pill with a gap to its neighbors and to the line of the
  //   page, in the accent when it is selected, in gray otherwise; the label on
  //   the accent is white.
  // Why it matters: tabs can be at any side of their page; one that covered the
  //   page's line would cut it in two, and a dark label on the accent could
  //   hardly be read.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(false, 40, 40,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     if (selected) {
                       look.draw_active_tab(context, rect, {}, {},
                                            look::all_borders, side);
                     } else {
                       look.draw_inactive_tab(context, rect, {}, {},
                                              look::all_borders, side);
                     }
                   });
    };
    // the pixel \a depth from the bar's outer edge and \a along it
    const auto at = [side](const test::Image& image, std::int32_t depth,
                           std::int32_t along) {
      switch (side) {
        case look::Border::top:
          return image.at(along, depth);
        case look::Border::bottom:
          return image.at(along, 39 - depth);
        case look::Border::left:
          return image.at(depth, along);
        case look::Border::right:
          return image.at(39 - depth, along);
      }
      return Rgba8{};
    };
    const Rgba8 window = rgb(0xF8F8F8);
    const test::Image active = tab(true);
    EXPECT_TRUE(is_near(at(active, 20, 20), rgb(0x0081FF)));
    EXPECT_TRUE(is_near(at(active, 1, 20), rgb(0x0081FF)));
    EXPECT_TRUE(is_near(at(active, 37, 20), rgb(0x0081FF)));
    EXPECT_TRUE(is_near(at(active, 39, 20), window));
    EXPECT_TRUE(is_near(at(active, 20, 3), window));
    EXPECT_TRUE(is_near(at(active, 20, 36), window));
    EXPECT_TRUE(is_near(at(tab(false), 20, 20), rgb(0xF0F0F0)));
  }

  // what a label is written in, the application's color being black
  const OneGlyphText text;
  const auto label = [&text](ControlStateFlags flags) {
    const look::Palette palette = deepinlook::deepin_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color black = color(0x000000);
    deepinlook::create_deepin_look()->draw_label(
        context, "Look", area, {}, flags,
        layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                          .vertical = layout::VerticalAlignment::middle},
        &black);
    const gfx::DisplayListRef list = canvas.finish();
    std::optional<Rgba8> written;
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        written = pixel(operation.as<gfx::GlyphRunRecord>().color);
      }
    }
    return written.value_or(Rgba8{});
  };
  const ControlStateFlags selected = ControlState::activated;
  EXPECT_EQ(label(selected), rgb(0xFFFFFF));
  EXPECT_EQ(label({}), rgb(0x000000));
  // a pressed button, which is a control
  EXPECT_EQ(label(selected | ControlState::is_control | ControlState::hover),
            rgb(0x0081FF));
}

TEST(DeepinLookTest, WidensTheScrollBarsThumb) {
  // What is tested: a scroll bar of 16 x 100 with a thumb from 20 to 60, at
  //   rest, under the mouse, pressed, and with nothing to scroll, and a
  //   horizontal one.
  // Success criteria: no trough; the thumb of 6 pixels two pixels from the
  //   outer edge, 8 wide and darker under the mouse; none with nothing to
  //   scroll.
  // Why it matters: the bar lies beside lists of the same color; at the wrong
  //   edge the thumb would touch their text.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        false, upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{0, 20, 16, 60} : gfx::Rect{20, 0, 60, 16};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const Rgba8 list = rgb(0xFFFFFF);
  const test::Image rest = bar(true, {});
  EXPECT_TRUE(is_near(rest.at(10, 80), list));
  EXPECT_TRUE(is_near(rest.at(7, 40), list));
  EXPECT_TRUE(is_near(rest.at(8, 40), rgb(0x767676)));
  EXPECT_TRUE(is_near(rest.at(10, 40), rgb(0x7C7C7C)));
  EXPECT_TRUE(is_near(rest.at(13, 40), rgb(0x767676)));
  EXPECT_TRUE(is_near(rest.at(14, 40), list));
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked}) {
    const test::Image held = bar(true, state);
    EXPECT_TRUE(is_near(held.at(6, 40), rgb(0x474747)));
    EXPECT_TRUE(is_near(held.at(10, 40), rgb(0x4B4B4B)));
  }
  EXPECT_TRUE(is_near(bar(true, ControlState::disabled).at(10, 40), list));
  EXPECT_TRUE(is_near(bar(false, {}).at(40, 10), rgb(0x7C7C7C)));
  EXPECT_TRUE(is_near(bar(false, {}).at(40, 7), list));
}

TEST(DeepinLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 34 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: A pill in a darker tone of the accent, with the bar's
  //   color above and below it; white text.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = deepinlook::deepin_palette(dark);
    const test::Image image =
        drawn(dark, 60, 34,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(30, 17), rgb(dark ? 0x0246B4 : 0x0077E6), 3));
    EXPECT_TRUE(is_near(image.at(30, 2), rgb(dark ? 0x252525 : 0xF8F8F8)));
    EXPECT_TRUE(is_near(image.at(30, 31), rgb(dark ? 0x252525 : 0xF8F8F8)));
    EXPECT_EQ(
        deepinlook::create_deepin_look()->menu_bar_item_text_color(palette),
        color(0xFFFFFF));
  }
}

TEST(DeepinLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 27, 7 below its
  //   top, light and dark, and the mark of an item.
  // Success criteria: the measured colors of the menu and the item, which keeps
  //   6 pixels from the menu's edges; the mark is a check mark alone in the
  //   text's color.
  // Why it matters: the room beside the item is what sets Deepin's menus apart.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const gfx::Color text = color(dark ? 0xFFFFFF : 0x000000);
    const test::Image image =
        drawn(dark, 66, 60,
              [&text](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{1, 7, 65, 34};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
                look.draw_menu_item_mark(context, {1, 36, 30, 58}, text, {});
              });
    const Rgba8 menu = rgb(dark ? 0x252525 : 0xF8F8F8);
    const Rgba8 accent = rgb(dark ? 0x024CCA : 0x0081FF);
    EXPECT_TRUE(is_near(image.at(5, 20), menu));
    EXPECT_TRUE(is_near(image.at(6, 20), accent));
    EXPECT_TRUE(is_near(image.at(59, 20), accent));
    EXPECT_TRUE(is_near(image.at(60, 20), menu));
    EXPECT_TRUE(is_near(image.at(50, 50), menu));
    int marked = 0;
    for (std::int32_t y = 36; y < 58; y++) {
      for (std::int32_t x = 8; x < 28; x++) {
        marked += is_near(image.at(x, y), menu, 40) ? 0 : 1;
      }
    }
    EXPECT_GT(marked, 15);
    EXPECT_LT(marked, 70);
  }
}

TEST(DeepinLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 120 x 36 with the button for counting up in its
  //   end, 36 x 30, at rest, and pressed with the focus.
  // Success criteria: The field's surface goes on under the button; pressed it
  //   has the color of a pressed button; the ring of the focus stays around the
  //   whole field. The sign's area is a square in the middle.
  // Why it matters: The button is drawn over a part of the field, whose focus
  //   it must not cover.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(false, 120, 36,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                   gfx::Rect button{81, 3, 117, 33};
                   look.draw_spinner_button(context, button, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   *sign = button;
                 });
  };
  gfx::Rect sign{};
  const test::Image rest = field({}, &sign);
  EXPECT_TRUE(is_near(rest.at(98, 17), rgb(0xE5E5E5)));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(98, 17), rgb(0xA5B1CB), 4));
  EXPECT_TRUE(is_near(marked.at(40, 17), rgb(0xE5E5E5)));
  EXPECT_TRUE(is_near(marked.at(98, 0), rgb(0x0077E6), 3));
  EXPECT_TRUE(is_near(marked.at(118, 17), rgb(0x0077E6), 3));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 30);
}

TEST(DeepinLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xA5B1CB), 4));
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(DeepinLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 32 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: The measured surface up to the edge, reddish when the
  //   field is invalid, with a ring in a tone of the accent for the focus; the
  //   background of the text is the surface's.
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
       .line = 0xE5E5E5,
       .dark_line = 0x444444,
       .fill = 0xE5E5E5,
       .dark_fill = 0x444444},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xE5E5E5,
       .dark_line = 0x444444,
       .fill = 0xE5E5E5,
       .dark_fill = 0x444444},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x0077E6,
       .dark_line = 0x0246B4,
       .fill = 0xE5E5E5,
       .dark_fill = 0x444444},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xF0F0F0,
       .dark_line = 0x2E2E2E,
       .fill = 0xF0F0F0,
       .dark_fill = 0x2E2E2E},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .line = 0xF7DBDA,
       .dark_line = 0x432726,
       .fill = 0xF7DBDA,
       .dark_fill = 0x432726},
  };
  const auto look = deepinlook::create_deepin_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette = deepinlook::deepin_palette(dark);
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
      EXPECT_TRUE(is_near(image.at(0, 16),
                          rgb(dark ? check.dark_line : check.line), 3));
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

TEST(DeepinLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: Nothing is bold, column titles have the text's color;
  //   the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = deepinlook::create_deepin_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(deepinlook::deepin_palette(false)),
            color(0x4A4A4A));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(DeepinLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 25 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: the accent from edge to edge with round corners and white
  //   text; no mark under the mouse; no list has a color of its own.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 25,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = deepinlook::create_deepin_look();
  const look::Palette palette = deepinlook::deepin_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const Rgba8 window = rgb(0xF8F8F8);
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(0, 0), window));
    EXPECT_TRUE(is_near(image.at(0, 12), rgb(0x0081FF)));
    EXPECT_TRUE(is_near(image.at(99, 12), rgb(0x0081FF)));
    EXPECT_TRUE(is_near(row(kind, ControlState::hover).at(50, 12), window));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_FALSE(look->list_background(palette, kind).has_value());
  }
}

TEST(DeepinLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 36 and 16 pixels and 50 x 24 times the font's size over
  //   10.5 pt, rounded, and 4 pixels for the focus around the switch; a text
  //   field has room for its line inside the ring of the focus.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = deepinlook::create_deepin_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.5F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(36 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(36 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(36 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(50 * factor) + 8, std::round(24 * factor) + 8}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 3);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(DeepinLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = deepinlook::create_deepin_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = deepinlook::deepin_palette(dark);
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
