// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libenlightenmentlook/enlightenment_look.hpp>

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
test::Image drawn(bool dark, float width, float height, const Drawing& draw,
                  const std::optional<gfx::Color>& accent = std::nullopt) {
  const look::Palette palette =
      enlightenmentlook::enlightenment_palette(dark, accent);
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
  draw(*enlightenmentlook::create_enlightenment_look(), context, rect);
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

test::Image button(bool dark, ControlStateFlags flags,
                   const std::optional<gfx::Color>& accent = std::nullopt) {
  return drawn(
      dark, 80, 31,
      [flags](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
        const gfx::Color base{};
        look.draw_button_frame(context, rect, base, base, flags);
        look.draw_button_background(context, rect, base, flags);
      },
      accent);
}

std::vector<test::LookCall> every_call(const look::ControlLook& look) {
  std::vector<test::LookCall> calls = test::every_look_call(look);
  for (test::LookCall& call : test::every_added_look_call(look)) {
    calls.push_back(std::move(call));
  }
  return calls;
}

TEST(EnlightenmentLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_enlightenment_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "enlightenment", the name
  //   "Enlightenment" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(
      enlightenmentlook::register_enlightenment_look(registry).has_value());
  const auto again = enlightenmentlook::register_enlightenment_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found = registry.find(enlightenmentlook::enlightenment_look_id,
                                   gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "enlightenment");
  EXPECT_EQ(info.display_name, "Enlightenment");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(EnlightenmentLookTest, SuppliesTheThemesColors) {
  // What is tested: enlightenment_palette() light and dark, without an accent
  //   and with the theme's own one, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; dark is recognized as dark; the theme's gray (light) and blue
  //   (dark) given as accent change nothing; the look supplies the same
  //   palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = enlightenmentlook::enlightenment_palette(false);
  const look::Palette dark = enlightenmentlook::enlightenment_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  struct Expected {
    ColorRole role;
    std::uint32_t light;
    std::uint32_t dark;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background,
                 .light = 0xD8D8D8,
                 .dark = 0x404040},
        Expected{
            .role = ColorRole::panel_text, .light = 0x505050, .dark = 0xA0A0A0},
        Expected{.role = ColorRole::control_background,
                 .light = 0xF0F0F0,
                 .dark = 0x606060},
        Expected{.role = ColorRole::document_background,
                 .light = 0xCCCCCC,
                 .dark = 0x303030},
        Expected{.role = ColorRole::list_selected_background,
                 .light = 0x778899,
                 .dark = 0x3399FF},
        Expected{.role = ColorRole::list_selected_item_text,
                 .light = 0xE0E0E0,
                 .dark = 0xFFFFFF},
        Expected{.role = ColorRole::menu_selected_background,
                 .light = 0x778899,
                 .dark = 0x202020},
        Expected{
            .role = ColorRole::window_tab, .light = 0x778899, .dark = 0x202020},
        Expected{
            .role = ColorRole::link_text, .light = 0x778899, .dark = 0x3399FF},
        Expected{.role = ColorRole::tool_tip_background,
                 .light = 0x878787,
                 .dark = 0x181818}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), rgb(check.light)));
    EXPECT_TRUE(is_near(pixel(dark.get(check.role)), rgb(check.dark)));
  }

  for (const bool is_dark : {false, true}) {
    const look::Palette own = enlightenmentlook::enlightenment_palette(
        is_dark, color(is_dark ? 0x3399FF : 0x778899));
    const look::Palette none =
        enlightenmentlook::enlightenment_palette(is_dark);
    const auto supplied =
        enlightenmentlook::create_enlightenment_look()->colors(is_dark,
                                                               std::nullopt);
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

TEST(EnlightenmentLookTest, FollowsAnotherAccent) {
  // What is tested: enlightenment_palette() with an orange accent, the default
  //   button and the text on it with it and with a yellow one, and an invalid
  //   accent.
  // Success criteria: focus, progress bar, links and selections are the
  //   orange, open menu items and the title bar in the light variant only; the
  //   window stays gray; the text is dark on the yellow; the invalid color (a
  //   NaN) gives the theme's own palette.
  // Why it matters: a blue left over beside an orange button would look
  //   broken, a NaN would draw nothing.
  const gfx::Color orange = color(0xF37329);
  const look::Palette palette =
      enlightenmentlook::enlightenment_palette(false, orange);
  const look::Palette night =
      enlightenmentlook::enlightenment_palette(true, orange);
  for (const ColorRole role :
       {ColorRole::keyboard_navigation, ColorRole::status_bar,
        ColorRole::link_text, ColorRole::list_selected_background,
        ColorRole::scroll_bar_thumb}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
    EXPECT_EQ(night.get(role), orange) << static_cast<int>(role);
  }
  for (const ColorRole role :
       {ColorRole::menu_selected_background, ColorRole::window_tab}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
    EXPECT_EQ(night.get(role), color(0x202020)) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xD8D8D8));
  EXPECT_TRUE(
      is_near(button(false, ControlState::default_button, orange).at(40, 15),
              rgb(0xF37329)));
  EXPECT_EQ(enlightenmentlook::enlightenment_palette(true, color(0xF9C440))
                .get(ColorRole::list_selected_item_text),
            color(0x202020));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(enlightenmentlook::enlightenment_palette(false, broken)
                .get(ColorRole::status_bar),
            color(0x778899));
}

TEST(EnlightenmentLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 31 in every state, light and dark: its
  //   surface at the top, in the middle and at the bottom, and its corner.
  // Success criteria: the one color measured in the theme, four pixels inside,
  //   one more while the mouse holds it, with square corners; the default
  //   button and one that is on in the accent.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t light;
    std::uint32_t dark;
    bool held;
  };
  const ControlStateFlags standard = ControlState::default_button;
  const ControlStateFlags on = ControlState::activated;
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .light = 0xF0F0F0,
       .dark = 0x606060,
       .held = false},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = 0xF0F0F0,
       .dark = 0x606060,
       .held = false},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = 0xB8B8B8,
       .dark = 0x505050,
       .held = true},
      {.name = "on",
       .flags = on,
       .light = 0x778899,
       .dark = 0x3399FF,
       .held = false},
      {.name = "on, under the mouse",
       .flags = on | ControlState::hover,
       .light = 0xB8B8B8,
       .dark = 0x505050,
       .held = true},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = 0xD8D8D8,
       .dark = 0x404040,
       .held = false},
      {.name = "on, disabled",
       .flags = on | ControlState::disabled,
       .light = 0xD0D0D0,
       .dark = 0x383838,
       .held = false},
      {.name = "default",
       .flags = standard,
       .light = 0x778899,
       .dark = 0x3399FF,
       .held = false},
      {.name = "default, held",
       .flags = standard | ControlState::clicked,
       .light = 0xB8B8B8,
       .dark = 0x505050,
       .held = true},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = 0xD0D0D0,
       .dark = 0x383838,
       .held = false},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const test::Image image = button(dark, check.flags);
      const Rgba8 face = rgb(dark ? check.dark : check.light);
      const std::int32_t inset = check.held ? 5 : 4;
      EXPECT_TRUE(is_near(image.at(40, 15), face));
      EXPECT_TRUE(is_near(image.at(inset, inset), face));
      EXPECT_TRUE(is_near(image.at(79 - inset, 30 - inset), face));
      if (check.held) {
        EXPECT_FALSE(is_near(image.at(40, inset - 1), face));
      }
    }
  }
}

TEST(EnlightenmentLookTest, ShadesTheButtonBelow) {
  // What is tested: the shadow of a button at rest, below and above it, and of
  //   a disabled one.
  // Success criteria: the measured values, BD and C2 in the first two rows
  //   below and D1 in the row above; CA below the disabled one.
  // Why it matters: a button without a border stands out by its shadow; the
  //   disabled one, in the window's color, is seen only by it.
  const test::Image image = button(false, {});
  EXPECT_TRUE(is_near(image.at(40, 27), rgb(0xBDBDBD), 3));
  EXPECT_TRUE(is_near(image.at(40, 28), rgb(0xC2C2C2), 3));
  EXPECT_TRUE(is_near(image.at(40, 3), rgb(0xD1D1D1), 3));
  EXPECT_TRUE(is_near(button(false, ControlState::disabled).at(40, 27),
                      rgb(0xCACACA), 3));
}

TEST(EnlightenmentLookTest, BracketsTheButtonWithTheFocus) {
  // What is tested: the edges of a button with the focus, light and dark, of
  //   the default one, and of one that is disabled too.
  // Success criteria: four rows in the accent at the top and at the bottom,
  //   bent for eight pixels along the sides, which are free in the middle; on
  //   the default button, which is in the accent itself, in the text's color;
  //   none on the disabled button.
  // Why it matters: it is the only sign of where the next key press goes.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image = button(dark, ControlState::focused);
    const Rgba8 bracket = rgb(dark ? 0x3399FF : 0x778899);
    EXPECT_TRUE(is_near(image.at(40, 0), bracket));
    EXPECT_TRUE(is_near(image.at(40, 3), bracket));
    EXPECT_TRUE(is_near(image.at(40, 4), rgb(dark ? 0x606060 : 0xF0F0F0)));
    EXPECT_TRUE(is_near(image.at(40, 30), bracket));
    EXPECT_TRUE(is_near(image.at(3, 7), bracket));
    EXPECT_FALSE(is_near(image.at(3, 8), bracket));
    EXPECT_TRUE(is_near(image.at(76, 23), bracket));
    const test::Image standard =
        button(dark, ControlState::default_button | ControlState::focused);
    EXPECT_TRUE(is_near(standard.at(40, 1), rgb(dark ? 0xA0A0A0 : 0x505050)));
    EXPECT_TRUE(is_near(standard.at(40, 4), bracket));
  }
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(is_near(button(false, disabled | ControlState::focused).at(40, 1),
                      button(false, disabled).at(40, 1), 0));
}

TEST(EnlightenmentLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: only the window's color at rest and disabled, else the
  //   surface of a usual button in that state.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xD8D8D8);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags : {flat, flat | ControlState::disabled}) {
    const test::Image hidden = button(false, flags);
    EXPECT_TRUE(is_near(hidden.at(0, 14), window));
    EXPECT_TRUE(is_near(hidden.at(40, 14), window));
    EXPECT_TRUE(is_near(hidden.at(40, 28), window));
  }
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::activated}) {
    const test::Image shown = button(false, flat | state);
    EXPECT_TRUE(is_near(shown.at(40, 15), button(false, state).at(40, 15), 1));
    EXPECT_TRUE(is_near(shown.at(5, 15), shown.at(40, 15), 1));
  }
}

TEST(EnlightenmentLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 13 x 13 with 5 pixels
  //   around them, light and dark, off, on, in between, held and disabled:
  //   pixels of the surface and of the sign, and the brackets of the focus.
  // Success criteria: the measured colors: a check mark or a bar on a trough;
  //   a radio button that is on is a disk in the text's color, also when it is
  //   disabled, paler.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto mark = [dark](bool radio, ControlStateFlags flags) {
      return drawn(dark, 23, 23,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     rect = {5, 5, 18, 18};
                     if (radio) {
                       look.draw_radio_button(context, rect, {}, flags);
                     } else {
                       look.draw_check_box(context, rect, {}, flags);
                     }
                   });
    };
    const Rgba8 window = rgb(dark ? 0x404040 : 0xD8D8D8);
    const Rgba8 accent = rgb(dark ? 0x3399FF : 0x778899);
    const Rgba8 trough = rgb(dark ? 0x303030 : 0xCCCCCC);
    const Rgba8 sign = rgb(dark ? 0xA0A0A0 : 0x505050);
    const Rgba8 strong = rgb(dark ? 0xFFFFFF : 0xE0E0E0);
    const Rgba8 pale = rgb(dark ? 0x383838 : 0xD0D0D0);
    const ControlStateFlags on = ControlState::activated;
    const ControlStateFlags disabled = ControlState::disabled;

    EXPECT_TRUE(is_near(mark(false, {}).at(5, 5), trough));
    EXPECT_TRUE(is_near(mark(false, {}).at(11, 11), trough));
    EXPECT_TRUE(is_near(mark(false, disabled).at(11, 11), pale));
    const test::Image checked = mark(false, on);
    EXPECT_TRUE(is_near(checked.at(6, 16), trough));
    // the valley of the check mark
    EXPECT_TRUE(is_near(checked.at(10, 13), sign, 12));
    const test::Image held = mark(false, on | ControlState::clicked);
    EXPECT_TRUE(is_near(held.at(6, 16), rgb(dark ? 0x202020 : 0xABABAB)));
    EXPECT_TRUE(is_near(held.at(10, 13), strong, 12));
    EXPECT_TRUE(is_near(mark(false, on | disabled).at(10, 13),
                        rgb(dark ? 0x767676 : 0x838383), 12));
    const test::Image mixed = mark(false, ControlState::partially_activated);
    EXPECT_FALSE(is_near(mixed.at(11, 11), trough, 40));
    EXPECT_TRUE(is_near(mixed.at(11, 14), trough));

    EXPECT_TRUE(is_near(mark(true, {}).at(11, 11), trough));
    EXPECT_TRUE(is_near(mark(true, {}).at(5, 5), window));
    EXPECT_TRUE(is_near(mark(true, on).at(11, 11), sign));
    EXPECT_TRUE(
        is_near(mark(true, on | ControlState::clicked).at(11, 11), strong));
    EXPECT_TRUE(is_near(mark(true, on | disabled).at(11, 11),
                        rgb(dark ? 0x505050 : 0xB8B8B8)));

    for (const bool radio : {false, true}) {
      const test::Image focus = mark(radio, ControlState::focused);
      EXPECT_TRUE(is_near(focus.at(11, 1), accent));
      EXPECT_TRUE(is_near(focus.at(11, 3), window));
      EXPECT_TRUE(is_near(focus.at(1, 11), window));
      EXPECT_TRUE(is_near(
          mark(radio, disabled | ControlState::focused).at(11, 1), window));
    }
  }
}

TEST(EnlightenmentLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xD8D8D8)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(EnlightenmentLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 96 x 23, the room of its focus included, off,
  //   on, held, disabled and with the focus, light and dark.
  // Success criteria: a square knob in the accent at the left of the trough
  //   when off, at the right when on; pale when disabled; the brackets of the
  //   focus are at the edge.
  // Why it matters: the knob's side tells the state without color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 96, 23,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    const Rgba8 accent = rgb(dark ? 0x3399FF : 0x778899);
    const Rgba8 trough = rgb(dark ? 0x303030 : 0xCCCCCC);
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(4, 4), accent));
    EXPECT_TRUE(is_near(off.at(18, 11), accent));
    EXPECT_TRUE(is_near(off.at(19, 11), trough));
    const test::Image on = toggle(ControlState::activated);
    EXPECT_TRUE(is_near(on.at(4, 11), trough));
    EXPECT_TRUE(is_near(on.at(77, 11), accent));
    EXPECT_TRUE(is_near(on.at(91, 18), accent));
    EXPECT_TRUE(is_near(toggle(ControlState::clicked).at(10, 11),
                        rgb(dark ? 0xFFFFFF : 0xE0E0E0)));
    EXPECT_TRUE(is_near(toggle(ControlState::disabled).at(10, 11),
                        rgb(dark ? 0x505050 : 0xB8B8B8)));
    EXPECT_TRUE(is_near(toggle(ControlState::focused).at(48, 0), accent));
    EXPECT_TRUE(is_near(off.at(48, 0), rgb(dark ? 0x404040 : 0xD8D8D8)));
  }
}

TEST(EnlightenmentLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 27 at 60 %, and a slider's bar of
  //   100 x 9, horizontal and vertical, with the look's own color and with one
  //   the application asks for.
  // Success criteria: the progress bar, 16 pixels high, is the accent up to its
  //   position and gray after it; so is the slider's groove, unless the
  //   application names another color for the part before the thumb.
  // Why it matters: a progress bar's only message is where the color ends; an
  //   application's color on a slider must not be lost.
  const test::Image progress =
      drawn(false, 100, 27,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x778899), 60);
            });
  EXPECT_TRUE(is_near(progress.at(1, 13), rgb(0x778899)));
  EXPECT_TRUE(is_near(progress.at(58, 13), rgb(0x778899)));
  EXPECT_TRUE(is_near(progress.at(61, 13), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(progress.at(50, 4), rgb(0xD8D8D8)));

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
  const Rgba8 groove = rgb(0xCCCCCC);
  const test::Image plain = slider(across, 100, 9, false, {});
  EXPECT_TRUE(is_near(plain.at(30, 4), rgb(0x778899)));
  EXPECT_TRUE(is_near(plain.at(60, 4), groove));
  EXPECT_TRUE(is_near(plain.at(30, 0), rgb(0xD8D8D8)));
  EXPECT_TRUE(
      is_near(slider(across, 100, 9, false, ControlState::disabled).at(30, 4),
              rgb(0xB8B8B8)));
  const test::Image colored = slider(across, 100, 9, true, {});
  EXPECT_TRUE(is_near(colored.at(30, 4), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(colored.at(60, 4), groove));
  // a vertical one fills from below
  const test::Image up = slider(upright, 9, 100, true, {});
  EXPECT_TRUE(is_near(up.at(4, 90), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(up.at(4, 30), groove));
}

TEST(EnlightenmentLookTest, FillsTheSlidersThumb) {
  // What is tested: a slider's thumb of 14 x 14, at rest, held, with the focus
  //   and disabled, and the size the look asks for, horizontal and vertical.
  // Success criteria: a disk in the text's color, with the focus in the accent,
  //   disabled a pale one; a horizontal thumb is no higher than the slider has
  //   room for.
  // Why it matters: a higher thumb would be cut off at the slider's top.
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(false, 14, 14,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          layout::Orientation::horizontal);
                 });
  };
  EXPECT_TRUE(is_near(thumb({}).at(7, 1), rgb(0x505050)));
  EXPECT_TRUE(is_near(thumb({}).at(7, 7), rgb(0x505050)));
  EXPECT_TRUE(is_near(thumb({}).at(0, 0), rgb(0xD8D8D8)));
  EXPECT_TRUE(is_near(thumb(ControlState::clicked).at(7, 7), rgb(0xE0E0E0)));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(7, 7), rgb(0xB8B8B8)));
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(7, 7), rgb(0x778899)));

  const auto look = enlightenmentlook::create_enlightenment_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto across =
      look->slider_thumb_size(system, layout::Orientation::horizontal);
  const auto upright =
      look->slider_thumb_size(system, layout::Orientation::vertical);
  if (!across.has_value() || !upright.has_value()) {
    FAIL() << "the look names no size";
  }
  EXPECT_LE(across->h, 19);
  EXPECT_EQ(*across, *upright);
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

TEST(EnlightenmentLookTest, UnderlinesTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, and the colors of labels.
  // Success criteria: the selected tab is darker, with five pixels in the
  //   accent beside its page; the other one has the window's color; only labels
  //   on the accent and on what the mouse holds have a color of their own.
  // Why it matters: tabs can be at any side of their page; a line at the wrong
  //   one would point away from it.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(
          false, 40, 40,
          [=](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
            if (selected) {
              look.draw_active_tab(context, rect, {}, {}, look::all_borders,
                                   side, 0, 0, 0, 2);
            } else {
              look.draw_inactive_tab(context, rect, {}, {}, look::all_borders,
                                     side, 0, 1, 0, 2);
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
    const test::Image active = tab(true);
    EXPECT_TRUE(is_near(at(active, 0, 0), rgb(0xABABAB)));
    EXPECT_TRUE(is_near(at(active, 34, 20), rgb(0xABABAB)));
    EXPECT_TRUE(is_near(at(active, 35, 0), rgb(0x778899)));
    EXPECT_TRUE(is_near(at(active, 39, 39), rgb(0x778899)));
    const test::Image other = tab(false);
    EXPECT_TRUE(is_near(at(other, 20, 20), rgb(0xD8D8D8)));
    EXPECT_TRUE(is_near(at(other, 39, 20), rgb(0xD8D8D8)));
  }

  // what a label is written in, the application's color being black
  const OneGlyphText text;
  const auto label = [&text](ControlStateFlags flags) {
    const look::Palette palette =
        enlightenmentlook::enlightenment_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color black = color(0x000000);
    enlightenmentlook::create_enlightenment_look()->draw_label(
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
  EXPECT_EQ(label({}), rgb(0x000000));
  // a selected tab
  EXPECT_EQ(label(selected), rgb(0x000000));
  EXPECT_EQ(label(selected | ControlState::is_control), rgb(0xE0E0E0));
  EXPECT_EQ(label(ControlState::default_button), rgb(0xE0E0E0));
  // a pressed button, which is gray, and a disabled one
  EXPECT_EQ(label(selected | ControlState::is_control | ControlState::hover),
            rgb(0x000000));
  EXPECT_EQ(label(ControlStateFlags(ControlState::is_control) |
                  ControlState::disabled),
            rgb(0x808080));
}

TEST(EnlightenmentLookTest, WidensTheScrollBarsThumb) {
  // What is tested: a scroll bar of 15 x 100 with a thumb from 20 to 60, at
  //   rest, under the mouse, pressed, and with nothing to scroll, and a
  //   horizontal one.
  // Success criteria: no trough; the thumb of 5 pixels in the accent at the
  //   outer edge, as wide as the bar under the mouse, nearly white while the
  //   mouse holds it; none with nothing to scroll.
  // Why it matters: five pixels are hard to hit; the bar must widen before one
  //   presses.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        false, upright ? 15 : 100, upright ? 100 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{0, 20, 15, 60} : gfx::Rect{20, 0, 60, 15};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const Rgba8 list = rgb(0xD8D8D8);
  const Rgba8 accent = rgb(0x778899);
  const test::Image rest = bar(true, {});
  EXPECT_TRUE(is_near(rest.at(12, 80), list));
  EXPECT_TRUE(is_near(rest.at(9, 40), list));
  EXPECT_TRUE(is_near(rest.at(10, 20), accent));
  EXPECT_TRUE(is_near(rest.at(14, 59), accent));
  EXPECT_TRUE(is_near(bar(true, ControlState::hover).at(0, 40), accent));
  EXPECT_TRUE(
      is_near(bar(true, ControlState::clicked).at(0, 40), rgb(0xE0E0E0)));
  EXPECT_TRUE(is_near(bar(true, ControlState::disabled).at(12, 40), list));
  EXPECT_TRUE(is_near(bar(false, {}).at(40, 12), accent));
  EXPECT_TRUE(is_near(bar(false, {}).at(40, 9), list));
}

TEST(EnlightenmentLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 34 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: The whole title in the accent, in the dark variant nearly
  //   black, with the text for it.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette =
        enlightenmentlook::enlightenment_palette(dark);
    const test::Image image =
        drawn(dark, 60, 34,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(30, 17), rgb(dark ? 0x202020 : 0x778899)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x202020 : 0x778899)));
    EXPECT_TRUE(is_near(pixel(enlightenmentlook::create_enlightenment_look()
                                  ->menu_bar_item_text_color(palette)),
                        rgb(dark ? 0xFFFFFF : 0xE0E0E0)));
  }
}

TEST(EnlightenmentLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 70 with a selected item of 36, 7 below its
  //   top, light and dark, and the mark of an item.
  // Success criteria: the measured colors of the menu, which has no border, and
  //   the item, which goes from edge to edge; the mark is a check mark alone in
  //   the text's color.
  // Why it matters: the selected item is what a click chooses.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const gfx::Color text = color(dark ? 0xA0A0A0 : 0x505050);
    const test::Image image =
        drawn(dark, 66, 70,
              [&text](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{0, 7, 66, 43};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
                look.draw_menu_item_mark(context, {1, 44, 34, 66}, text, {});
              });
    const Rgba8 menu = rgb(dark ? 0x404040 : 0xD8D8D8);
    const Rgba8 selected = rgb(dark ? 0x202020 : 0x778899);
    EXPECT_TRUE(is_near(image.at(0, 0), menu));
    EXPECT_TRUE(is_near(image.at(0, 25), selected));
    EXPECT_TRUE(is_near(image.at(65, 25), selected));
    EXPECT_TRUE(is_near(image.at(50, 60), menu));
    int marked = 0;
    for (std::int32_t y = 44; y < 66; y++) {
      for (std::int32_t x = 2; x < 34; x++) {
        marked += is_near(image.at(x, y), menu, 40) ? 0 : 1;
      }
    }
    EXPECT_GT(marked, 15);
    EXPECT_LT(marked, 90);
  }
}

TEST(EnlightenmentLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 120 x 36 with the button for counting up in its
  //   end, 36 x 30, at rest, and pressed with the focus.
  // Success criteria: The field's surface goes on under the button; pressed it
  //   is darker than the field; the line of the focus goes on below it. The
  //   sign's area is a square in the middle.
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
  EXPECT_TRUE(is_near(rest.at(98, 17), rgb(0xCCCCCC)));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(98, 17), rgb(0xB8B8B8)));
  EXPECT_TRUE(is_near(marked.at(40, 17), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(marked.at(98, 34), rgb(0x778899)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 30);
}

TEST(EnlightenmentLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xB8B8B8), 3));
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(EnlightenmentLookTest, UnderlinesTextFields) {
  // What is tested: The frame of a text field of 100 x 27 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: The measured surface in every state; three rows at the
  //   bottom in the accent for the focus and in red when the field is invalid;
  //   the background of the text is the surface's.
  // Why it matters: The text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line;
    std::uint32_t dark_line;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .line = 0xCCCCCC, .dark_line = 0x303030},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xCCCCCC,
       .dark_line = 0x303030},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x778899,
       .dark_line = 0x3399FF},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xCCCCCC,
       .dark_line = 0x303030},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .line = 0xC8372D,
       .dark_line = 0xF0524F},
  };
  const auto look = enlightenmentlook::create_enlightenment_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette =
        enlightenmentlook::enlightenment_palette(dark);
    const gfx::Color panel = palette.get(ColorRole::panel_background);
    const Rgba8 fill = rgb(dark ? 0x303030 : 0xCCCCCC);
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const test::Image image = drawn(
          dark, 100, 27,
          [&](const look::ControlLook& given, look::DrawContext& context,
              gfx::Rect& rect) {
            given.draw_text_control_border(context, rect, panel, check.flags);
          });
      const Rgba8 line = rgb(dark ? check.dark_line : check.line);
      EXPECT_TRUE(is_near(image.at(0, 0), fill));
      EXPECT_TRUE(is_near(image.at(50, 23), fill));
      EXPECT_TRUE(is_near(image.at(0, 24), line));
      EXPECT_TRUE(is_near(image.at(99, 26), line));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), fill));
    }
  }
}

TEST(EnlightenmentLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: Nothing is bold, column titles have the text's color;
  //   the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = enlightenmentlook::create_enlightenment_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(
                enlightenmentlook::enlightenment_palette(false)),
            enlightenmentlook::enlightenment_palette(false).get(
                ColorRole::panel_text));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(EnlightenmentLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 25 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: the accent from edge to edge with the text for it;
  //   nothing under the mouse, as in the theme; no list has a color of its own.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 25,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = enlightenmentlook::create_enlightenment_look();
  const look::Palette palette = enlightenmentlook::enlightenment_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0x778899)));
    EXPECT_TRUE(is_near(image.at(99, 24), rgb(0x778899)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 12), rgb(0xD8D8D8)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xE0E0E0));
    EXPECT_FALSE(look->list_background(palette, kind).has_value());
  }
}

TEST(EnlightenmentLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 31, 27 and 13 pixels and 88 x 15 times the font's size
  //   over 10 pt, rounded, and 4 pixels for the focus around the switch; a text
  //   field has room for its line above the one of the focus.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = enlightenmentlook::create_enlightenment_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(27 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(88 * factor) + 8, std::round(15 * factor) + 8}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.bottom, 3);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(EnlightenmentLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = enlightenmentlook::create_enlightenment_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette =
        enlightenmentlook::enlightenment_palette(dark);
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
