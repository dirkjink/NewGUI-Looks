// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libcosmiclook/cosmic_look.hpp>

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

#include <algorithm>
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
  const look::Palette palette = cosmiclook::cosmic_palette(dark);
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
  draw(*cosmiclook::create_cosmic_look(), context, rect);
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
  return drawn(dark, 80, 32,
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

TEST(CosmicLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_cosmic_look() twice in one registry, and find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "cosmic", the name
  //   "COSMIC" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(cosmiclook::register_cosmic_look(registry).has_value());
  const auto again = cosmiclook::register_cosmic_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(cosmiclook::cosmic_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "cosmic");
  EXPECT_EQ(info.display_name, "COSMIC");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(CosmicLookTest, SuppliesTheThemesColors) {
  // What is tested: cosmic_palette() light and dark, without an accent and
  //   with COSMIC's own, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; dark is recognized as dark; COSMIC's accent given as accent
  //   changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = cosmiclook::cosmic_palette(false);
  const look::Palette dark = cosmiclook::cosmic_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  struct Role {
    ColorRole which;
    std::uint32_t light;
    std::uint32_t dark;
  };
  for (const Role& role :
       {Role{.which = ColorRole::panel_background,
             .light = 0xD7D7D7,
             .dark = 0x1B1B1B},
        Role{.which = ColorRole::panel_text,
             .light = 0x121212,
             .dark = 0xE7E7E7},
        Role{.which = ColorRole::list_background,
             .light = 0xF5F5F5,
             .dark = 0x2E2E2E},
        Role{.which = ColorRole::list_selected_background,
             .light = 0xDEDEDE,
             .dark = 0x4A4A4A},
        Role{.which = ColorRole::list_selected_item_text,
             .light = 0x00525A,
             .dark = 0x63D0DF},
        Role{.which = ColorRole::menu_selected_background,
             .light = 0xDEDEDE,
             .dark = 0x434343},
        Role{
            .which = ColorRole::link_text, .light = 0x00525A, .dark = 0x63D0DF},
        Role{.which = ColorRole::tool_tip_background,
             .light = 0xBEBEBE,
             .dark = 0x161616},
        Role{.which = ColorRole::success, .light = 0x00572C, .dark = 0x5EDB8C},
        Role{.which = ColorRole::failure,
             .light = 0x890418,
             .dark = 0xFFA09A}}) {
    SCOPED_TRACE(static_cast<int>(role.which));
    EXPECT_EQ(light.get(role.which), color(role.light));
    EXPECT_EQ(dark.get(role.which), color(role.dark));
  }

  for (const bool is_dark : {false, true}) {
    const look::Palette own = cosmiclook::cosmic_palette(
        is_dark, color(is_dark ? 0x63D0DF : 0x00525A));
    const look::Palette none = cosmiclook::cosmic_palette(is_dark);
    const auto supplied =
        cosmiclook::create_cosmic_look()->colors(is_dark, std::nullopt);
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

TEST(CosmicLookTest, FollowsAnotherAccent) {
  // What is tested: cosmic_palette() with an orange accent and with an invalid
  //   one.
  // Success criteria: focus and progress bar are the orange; links are black in
  //   the light variant, as in the theme, and orange in the dark one; the
  //   window and the selection of lists stay gray; the invalid color (a NaN)
  //   gives the theme's own palette.
  // Why it matters: COSMIC lets one choose any accent; a leftover of its own
  //   beside an orange focus would look broken, a NaN would draw nothing.
  const gfx::Color orange = color(0xF37329);
  const look::Palette palette = cosmiclook::cosmic_palette(false, orange);
  for (const ColorRole role :
       {ColorRole::keyboard_navigation, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::link_text), color(0x000000));
  EXPECT_EQ(cosmiclook::cosmic_palette(true, orange).get(ColorRole::link_text),
            orange);
  EXPECT_EQ(palette.get(ColorRole::list_selected_background), color(0xDEDEDE));
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xD7D7D7));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      cosmiclook::cosmic_palette(false, broken).get(ColorRole::status_bar),
      color(0x00525A));
}

TEST(CosmicLookTest, KeepsTheTextOfABarInAListReadable) {
  // What is tested: the contrast between the bar NewGUI draws in a column of a
  //   list and the two colors of text over it, light and dark.
  // Success criteria: at least 3, WCAG's limit for large text.
  // Why it matters: the text stands on the bar; a selected row's has the
  //   accent and would vanish on a bar in the accent.
  const auto luminance = [](const gfx::Color& given) {
    const auto linear = [](float value) {
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    return (0.2126F * linear(given.r)) + (0.7152F * linear(given.g)) +
           (0.0722F * linear(given.b)) + 0.05F;
  };
  for (const bool dark : {false, true}) {
    const look::Palette palette = cosmiclook::cosmic_palette(dark);
    const float bar = luminance(palette.get(ColorRole::control_highlight));
    for (const ColorRole role :
         {ColorRole::list_item_text, ColorRole::list_selected_item_text}) {
      const float text = luminance(palette.get(role));
      EXPECT_GE(std::max(bar, text) / std::min(bar, text), 3)
          << dark << static_cast<int>(role);
    }
  }
}

TEST(CosmicLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 32 in every state, light and dark: its
  //   middle, its left end and its corner.
  // Success criteria: the colors measured in the theme, without a border; the
  //   default button in the accent, a flat one only under the mouse, pressed or
  //   on; the corner is the window's, 8 pixels from it, as only a pill has it.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t light;
    std::uint32_t dark;
  };
  const ControlStateFlags standard = ControlState::default_button;
  const ControlStateFlags flat = ControlState::flat;
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .light = 0xACACAC, .dark = 0x3D3D3D},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = 0x929292,
       .dark = 0x393939},
      {.name = "pressed",
       .flags = ControlState::activated | ControlState::hover,
       .light = 0x929292,
       .dark = 0x262626},
      {.name = "on",
       .flags = ControlState::activated,
       .light = 0x929292,
       .dark = 0x393939},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = 0xC2C2C2,
       .dark = 0x2C2C2C},
      {.name = "default",
       .flags = standard,
       .light = 0x00525A,
       .dark = 0x63D0DF},
      {.name = "default, hover",
       .flags = standard | ControlState::hover,
       .light = 0x14555C,
       .dark = 0x63BAC6},
      {.name = "default, pressed",
       .flags = standard | ControlState::activated,
       .light = 0x5F888C,
       .dark = 0x3C737A},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = 0x6B9498,
       .dark = 0x40767E},
      {.name = "flat", .flags = flat, .light = 0xD7D7D7, .dark = 0x1B1B1B},
      {.name = "flat, hover",
       .flags = flat | ControlState::hover,
       .light = 0xC0C0C0,
       .dark = 0x292929},
      {.name = "flat, pressed",
       .flags = flat | ControlState::activated | ControlState::hover,
       .light = 0xCACACA,
       .dark = 0x191919},
      {.name = "flat, on",
       .flags = flat | ControlState::activated,
       .light = 0xC0C0C0,
       .dark = 0x292929},
      {.name = "flat, disabled",
       .flags = flat | ControlState::disabled,
       .light = 0xD7D7D7,
       .dark = 0x1B1B1B},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Rgba8 expected = rgb(dark ? check.dark : check.light);
      const test::Image image = button(dark, check.flags);
      EXPECT_TRUE(is_near(image.at(40, 0), expected));
      EXPECT_TRUE(is_near(image.at(40, 16), expected));
      EXPECT_TRUE(is_near(image.at(1, 16), expected));
      EXPECT_TRUE(is_near(image.at(3, 3), rgb(dark ? 0x1B1B1B : 0xD7D7D7)));
    }
  }
}

TEST(CosmicLookTest, LinesTheButtonWithTheFocus) {
  // What is tested: the room around a button and the line drawn in it, on
  //   86 x 38 pixels, for a usual, a flat and a disabled button.
  // Success criteria: three pixels on every side; the accent in the outermost,
  //   two pixels of the window inside it; nothing around a disabled one.
  // Why it matters: it is the only sign of where the next key press goes.
  const auto look = cosmiclook::create_cosmic_look();
  EXPECT_EQ(look->button_focus_insets(text::TextSystem::get_default(), {}),
            (look::Insets{.left = 3, .top = 3, .right = 3, .bottom = 3}));
  const auto ring = [](ControlStateFlags flags) {
    return drawn(false, 86, 38,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_button_focus_ring(context, rect, {},
                                                flags | ControlState::focused);
                 });
  };
  const Rgba8 accent = rgb(0x00525A);
  const Rgba8 window = rgb(0xD7D7D7);
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::flat)}) {
    const test::Image line = ring(flags);
    EXPECT_TRUE(is_near(line.at(43, 0), accent));
    EXPECT_TRUE(is_near(line.at(43, 1), window));
    EXPECT_TRUE(is_near(line.at(43, 37), accent));
    EXPECT_TRUE(is_near(line.at(43, 19), window));
  }
  EXPECT_TRUE(is_near(ring(ControlState::disabled).at(43, 0), window));
}

TEST(CosmicLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 16 x 16 with 5 pixels
  //   around them, off, under the mouse, on, mixed, disabled and with the
  //   focus: a pixel of the border, one of the surface and one of the mark.
  // Success criteria: the measured colors: off with a dark line, on in the
  //   accent with a white mark, the check box a check mark, the radio button a
  //   dot; mixed a bar; the line of the focus outside the box.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(false, 26, 26,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   rect = {5, 5, 21, 21};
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
       {Case{.flags = {}, .line = 0x161616, .fill = 0xD3D3D3},
        Case{.flags = ControlState::hover, .line = 0x161616, .fill = 0xC7C7C7},
        Case{.flags = ControlState::disabled,
             .line = 0x767676,
             .fill = 0xD5D5D5},
        Case{.flags = on, .line = 0x00525A, .fill = 0x00525A},
        Case{.flags = on | ControlState::hover,
             .line = 0x14555C,
             .fill = 0x14555C},
        Case{.flags = on | ControlState::disabled,
             .line = 0x6B9498,
             .fill = 0x6B9498}}) {
    SCOPED_TRACE(testing::Message()
                 << "line " << check.line << ", fill " << check.fill);
    for (const bool radio : {false, true}) {
      const test::Image box = mark(radio, check.flags);
      EXPECT_TRUE(is_near(box.at(5, 13), rgb(check.line), radio ? 24 : 2));
      EXPECT_TRUE(is_near(box.at(13, 7), rgb(check.fill)));
      EXPECT_TRUE(is_near(box.at(13, 4), rgb(0xD7D7D7)));
    }
  }
  const Rgba8 white = rgb(0xFFFFFF);
  const Rgba8 accent = rgb(0x00525A);
  // the check mark's valley, right of which the box is empty again
  EXPECT_TRUE(is_near(mark(false, on).at(11, 15), white, 10));
  EXPECT_TRUE(is_near(mark(false, on).at(17, 17), accent));
  EXPECT_TRUE(is_near(mark(true, on).at(13, 13), white));
  EXPECT_TRUE(is_near(mark(true, on).at(17, 13), accent));
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(11, 13), white));
  EXPECT_TRUE(is_near(mixed.at(11, 16), accent));
  const test::Image focused = mark(false, ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(13, 2), accent));
  EXPECT_TRUE(is_near(focused.at(13, 3), rgb(0xD7D7D7)));
}

TEST(CosmicLookTest, DrawsTheIconOfAToolButton) {
  // What is tested: a flat button of 32 x 32 with an icon of 20 x 20 and no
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
      false, 32, 32,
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
  EXPECT_TRUE(is_near(tool.at(16, 16), rgb(0xFF0000)));
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xD7D7D7)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(CosmicLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 54 x 30, the room of the focus around it
  //   included, off, on, disabled and with the focus, light and dark.
  // Success criteria: off, the thumb is at the left of a gray track; on, at the
  //   right of the accent; the line of the focus lies outside the track.
  // Why it matters: the thumb's side tells the state without color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 54, 30,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    const ControlStateFlags activated = ControlState::activated;
    const Rgba8 thumb = rgb(dark ? 0x161616 : 0xBEBEBE);
    const Rgba8 accent = rgb(dark ? 0x63D0DF : 0x00525A);
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(15, 15), thumb));
    EXPECT_TRUE(is_near(off.at(40, 15), rgb(dark ? 0x808080 : 0x636363)));
    EXPECT_TRUE(is_near(off.at(27, 0), rgb(dark ? 0x1B1B1B : 0xD7D7D7)));
    const test::Image on = toggle(activated);
    EXPECT_TRUE(is_near(on.at(39, 15), thumb));
    EXPECT_TRUE(is_near(on.at(14, 15), accent));
    EXPECT_TRUE(is_near(toggle(activated | ControlState::hover).at(14, 15),
                        rgb(dark ? 0x73D5E2 : 0x004A51)));
    const test::Image fixed = toggle(activated | ControlState::disabled);
    EXPECT_TRUE(is_near(fixed.at(14, 15), rgb(dark ? 0x40767E : 0x6B9498)));
    EXPECT_TRUE(is_near(fixed.at(39, 15), rgb(dark ? 0x2B464A : 0x95A9AB)));
    EXPECT_TRUE(is_near(toggle(ControlState::focused).at(27, 0), accent));
  }
}

TEST(CosmicLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: a bar 4 high with the accent before the position and the
  //   measured gray after it; the vertical one fills from below; disabled the
  //   filled part is pale.
  // Why it matters: the bar's only message is where the color ends.
  const Rgba8 accent = rgb(0x00525A);
  const Rgba8 window = rgb(0xD7D7D7);
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x00525A), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 3), accent));
  EXPECT_TRUE(is_near(progress.at(30, 2), window));
  EXPECT_TRUE(is_near(progress.at(30, 7), window));
  EXPECT_TRUE(is_near(progress.at(50, 4), rgb(0x9E9E9E)));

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
  EXPECT_TRUE(is_near(across.at(30, 5), accent));
  EXPECT_TRUE(is_near(across.at(30, 2), window));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0x484848)));
  const test::Image upright =
      slider(layout::Orientation::vertical, 10, 100, {});
  EXPECT_TRUE(is_near(upright.at(5, 70), accent));
  EXPECT_TRUE(is_near(upright.at(5, 50), rgb(0x484848)));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 10, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 5), rgb(0x6B9498)));
}

TEST(CosmicLookTest, SurroundsTheThumbUnderTheMouse) {
  // What is tested: a slider's thumb in its rectangle of 26 x 24, at rest,
  //   under the mouse and with the focus.
  // Success criteria: the accent with a free edge of three pixels; under the
  //   mouse that edge is gray; with the focus its outermost pixel has the
  //   accent.
  // Why it matters: something drawn outside the rectangle would leave traces on
  //   the thumb's way.
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(false, 26, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          layout::Orientation::horizontal);
                 });
  };
  const Rgba8 accent = rgb(0x00525A);
  EXPECT_TRUE(is_near(thumb({}).at(13, 3), accent));
  EXPECT_TRUE(is_near(thumb({}).at(13, 2), rgb(0xD7D7D7)));
  EXPECT_TRUE(is_near(thumb(ControlState::hover).at(13, 1), rgb(0xC0C0C0)));
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(13, 0), accent));
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(13, 1), rgb(0xD7D7D7)));
}

TEST(CosmicLookTest, UnderlinesTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, and the bar behind them.
  // Success criteria: the bar has a line of the accent at the page, one pixel
  //   wide; the selected tab is gray with a line of four pixels there and round
  //   corners away from it; the other one shows only under the mouse.
  // Why it matters: tabs can be at any side of their page; a line at the wrong
  //   side would cut them off from it.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    enum class Part : std::uint8_t { bar, selected, other };
    const auto tab = [side](Part part, ControlStateFlags flags) {
      return drawn(false, 40, 40,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     switch (part) {
                       case Part::bar:
                         look.draw_tab_frame(context, rect, {}, flags, {},
                                             BorderStyle::fancy, side);
                         break;
                       case Part::selected:
                         look.draw_active_tab(context, rect, {}, flags,
                                              look::all_borders, side);
                         break;
                       case Part::other:
                         look.draw_inactive_tab(context, rect, {}, flags,
                                                look::all_borders, side);
                         break;
                     }
                   });
    };
    // the pixel \a depth from the bar's outer edge, \a along it
    const auto at = [side](const test::Image& image, std::int32_t depth,
                           std::int32_t along = 20) {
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
    const Rgba8 accent = rgb(0x00525A);
    const Rgba8 window = rgb(0xD7D7D7);
    const test::Image bar = tab(Part::bar, {});
    EXPECT_TRUE(is_near(at(bar, 39), accent));
    EXPECT_TRUE(is_near(at(bar, 38), window));
    const test::Image selected = tab(Part::selected, {});
    EXPECT_TRUE(is_near(at(selected, 0), rgb(0xC0C0C0)));
    EXPECT_TRUE(is_near(at(selected, 0, 0), window));
    EXPECT_TRUE(is_near(at(selected, 35), rgb(0xC0C0C0)));
    EXPECT_TRUE(is_near(at(selected, 36), accent));
    EXPECT_TRUE(is_near(at(selected, 39, 0), accent));
    EXPECT_TRUE(is_near(at(tab(Part::other, {}), 20), window));
    EXPECT_TRUE(
        is_near(at(tab(Part::other, ControlState::hover), 20), rgb(0xB4B4B4)));
  }
}

TEST(CosmicLookTest, DrawsScrollBarsAsPills) {
  // What is tested: a vertical scroll bar of 12 x 100 with a thumb from 20 to
  //   60, at rest, under the mouse, and with nothing to scroll.
  // Success criteria: a pale trough 8 wide with a gray thumb as wide, the same
  //   under the mouse; neither with nothing to scroll.
  // Why it matters: a trough alone would look like a thumb over the whole
  //   length.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(false, 12, 100,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const auto upright = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, flags,
                                               upright);
                   gfx::Rect thumb{0, 20, 12, 60};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              upright, look::KnobStyle::none);
                 });
  };
  const Rgba8 window = rgb(0xD7D7D7);
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    const test::Image image = bar(flags);
    EXPECT_TRUE(is_near(image.at(1, 40), window));
    EXPECT_TRUE(is_near(image.at(2, 40), rgb(0x828282)));
    EXPECT_TRUE(is_near(image.at(9, 40), rgb(0x828282)));
    EXPECT_TRUE(is_near(image.at(6, 80), rgb(0xCDCDCD)));
  }
  const test::Image idle = bar(ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(6, 40), window));
  EXPECT_TRUE(is_near(idle.at(6, 80), window));
}

TEST(CosmicLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 26 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: A pill in the measured gray; the text keeps the color of
  //   menus.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    const look::Palette palette = cosmiclook::cosmic_palette(dark);
    const test::Image image =
        drawn(dark, 60, 26,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(30, 25), rgb(dark ? 0x434343 : 0xF6F6F6)));
    EXPECT_TRUE(is_near(image.at(1, 1), rgb(dark ? 0x1B1B1B : 0xD7D7D7)));
    EXPECT_EQ(
        cosmiclook::create_cosmic_look()->menu_bar_item_text_color(palette),
        color(dark ? 0xC0C0C0 : 0x272727));
  }
}

TEST(CosmicLookTest, MarksMenuItems) {
  // What is tested: a menu of 66 x 100 with a selected item from 10 to 46 and a
  //   checked one from 50 to 86, light and dark.
  // Success criteria: the measured colors of the menu, its border and the item,
  //   which fills the menu's width; the check mark has the accent and lies in
  //   the margin the look asks for.
  // Why it matters: an item drawn over the border would open the menu's frame,
  //   a mark beyond the margin would lie in the label.
  const auto look = cosmiclook::create_cosmic_look();
  const float left =
      look->menu_item_margins(text::TextSystem::get_default()).left;
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image image =
        drawn(dark, 66, 100,
              [left](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                given.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{1, 10, 65, 46};
                given.draw_menu_item_background(context, item, {},
                                                ControlState::activated);
                given.draw_menu_item_mark(context, {0, 50, left, 86}, {}, {});
              });
    EXPECT_TRUE(is_near(image.at(0, 15), rgb(dark ? 0x3C3C3C : 0xB4B4B4)));
    EXPECT_TRUE(is_near(image.at(1, 15), rgb(dark ? 0x434343 : 0xDEDEDE)));
    EXPECT_TRUE(is_near(image.at(64, 15), rgb(dark ? 0x434343 : 0xDEDEDE)));
    EXPECT_TRUE(is_near(image.at(33, 48), rgb(dark ? 0x2E2E2E : 0xF5F5F5)));
    bool marked = false;
    for (std::int32_t y = 50; y < 86; y++) {
      for (std::int32_t x = 1; x < 65; x++) {
        if (is_near(image.at(x, y), rgb(dark ? 0x63D0DF : 0x00525A), 8)) {
          marked = true;
          EXPECT_LT(static_cast<float>(x), left);
        }
      }
    }
    EXPECT_TRUE(marked);
  }
}

TEST(CosmicLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 36 with the button for counting up in its
  //   end, 32 x 32, at rest, under the mouse and pressed; NewGUI's spinner
  //   says activated for a pressed one.
  // Success criteria: The field's surface goes on under the button, which is a
  //   circle under the mouse, and a paler one while pressed. The sign's area is
  //   a square in the middle.
  // Why it matters: The buttons repeat while pressed; without a sign of it one
  //   sees only the number run.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(false, 110, 36,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), {});
                   gfx::Rect button{76, 2, 108, 34};
                   look.draw_spinner_button(context, button, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   *sign = button;
                 });
  };
  gfx::Rect sign{};
  EXPECT_TRUE(is_near(field({}, &sign).at(92, 4), rgb(0xD3D3D3)));
  const test::Image over = field(ControlState::hover, &sign);
  EXPECT_TRUE(is_near(over.at(92, 4), rgb(0xBDBDBD)));
  EXPECT_TRUE(is_near(over.at(78, 4), rgb(0xD3D3D3)));
  EXPECT_TRUE(is_near(
      field(ControlState::activated | ControlState::hover, &sign).at(92, 4),
      rgb(0xC9C9C9)));
  EXPECT_TRUE(is_near(
      field(ControlState::disabled | ControlState::hover, &sign).at(92, 4),
      rgb(0xD3D3D3)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 32);
}

TEST(CosmicLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 36 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: A border of two pixels in the measured colors: gray, the
  //   accent under the mouse and with the focus, red for an invalid field; the
  //   background of the text is the surface's.
  // Why it matters: The text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line;
    std::uint32_t dark_line;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .line = 0xB4B4B4, .dark_line = 0x3C3C3C},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0x00525A,
       .dark_line = 0x63D0DF},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x00525A,
       .dark_line = 0x63D0DF},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xB4B4B4,
       .dark_line = 0x3C3C3C},
      {.name = "invalid",
       .flags = ControlState::invalid | ControlState::focused,
       .line = 0x890418,
       .dark_line = 0xFFA09A},
  };
  const auto look = cosmiclook::create_cosmic_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette = cosmiclook::cosmic_palette(dark);
    const gfx::Color panel = palette.get(ColorRole::panel_background);
    const Rgba8 fill = rgb(dark ? 0x1F1F1F : 0xD3D3D3);
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const test::Image image = drawn(
          dark, 100, 36,
          [&](const look::ControlLook& given, look::DrawContext& context,
              gfx::Rect& rect) {
            given.draw_text_control_border(context, rect, panel, check.flags);
          });
      const Rgba8 line = rgb(dark ? check.dark_line : check.line);
      EXPECT_TRUE(is_near(image.at(0, 18), line));
      EXPECT_TRUE(is_near(image.at(1, 18), line));
      EXPECT_TRUE(is_near(image.at(2, 18), fill));
      EXPECT_TRUE(is_near(image.at(50, 18), fill));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), fill));
    }
  }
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

TEST(CosmicLookTest, WritesOnTheAccentReadably) {
  // What is tested: the color of the label of the default button on COSMIC's
  //   accent, a violet and a yellow one, light.
  // Success criteria: the theme's light text on the dark accents, its dark one
  //   on the yellow.
  // Why it matters: it is the button of the action one most likely wants; the
  //   accent is the user's choice.
  const OneGlyphText text;
  struct Case {
    std::uint32_t accent;
    std::uint32_t label;
  };
  for (const Case& check : {Case{.accent = 0x00525A, .label = 0xE1E1E1},
                            Case{.accent = 0x9141AC, .label = 0xE1E1E1},
                            Case{.accent = 0xF6D32D, .label = 0x030303}}) {
    SCOPED_TRACE(check.accent);
    const look::Palette palette =
        cosmiclook::cosmic_palette(false, color(check.accent));
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    cosmiclook::create_cosmic_look()->draw_label(
        context, "Apply", area, {}, ControlState::default_button,
        layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                          .vertical = layout::VerticalAlignment::middle});
    const gfx::DisplayListRef list = canvas.finish();
    int runs = 0;
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        runs++;
        EXPECT_TRUE(is_near(pixel(operation.as<gfx::GlyphRunRecord>().color),
                            rgb(check.label)));
      }
    }
    EXPECT_GT(runs, 0);
  }
}

TEST(CosmicLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: Titles of columns and groups are bold, in the color of
  //   the window's text; the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = cosmiclook::create_cosmic_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::bold);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(cosmiclook::cosmic_palette(false)),
            color(0x121212));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(CosmicLookTest, DrawsGroupsAsCards) {
  // What is tested: the frame of a group of 60 x 40, as a box and with one side
  //   only, and the color its content gets.
  // Success criteria: a pale card without a border, round at its corners, in
  //   the color the content gets; with one side a line there.
  // Why it matters: controls blend their translucent colors with the color the
  //   look names; another one would leave a box around each of them.
  const auto group = [](look::BorderFlags borders) {
    return drawn(false, 60, 40,
                 [borders](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_group_frame(context, rect, {}, borders);
                 });
  };
  const test::Image card = group(look::all_borders);
  EXPECT_TRUE(is_near(card.at(0, 20), rgb(0xF5F5F5)));
  EXPECT_TRUE(is_near(card.at(30, 20), rgb(0xF5F5F5)));
  EXPECT_TRUE(is_near(card.at(0, 0), rgb(0xD7D7D7)));
  const auto content = cosmiclook::create_cosmic_look()->group_background(
      cosmiclook::cosmic_palette(false));
  if (!content.has_value()) {
    FAIL() << "the look names no surface";
  }
  EXPECT_EQ(*content, color(0xF5F5F5));
  const test::Image line = group(look::Border::top);
  EXPECT_TRUE(is_near(line.at(30, 0), rgb(0xB0B0B0)));
  EXPECT_TRUE(is_near(line.at(30, 20), rgb(0xD7D7D7)));
}

TEST(CosmicLookTest, SelectsRowsInGray) {
  // What is tested: a row of 100 x 32 in a list and in a sidebar, selected and
  //   under the mouse, the color of its text, and the background of a sidebar.
  // Success criteria: the measured grays, in a list from edge to edge, in a
  //   sidebar as a pill 8 pixels inside; the text in the accent; under the
  //   mouse only the sidebar's row changes.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 32,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const Rgba8 window = rgb(0xD7D7D7);
  const auto look = cosmiclook::create_cosmic_look();
  const look::Palette palette = cosmiclook::cosmic_palette(false);

  const test::Image list = row(look::ListKind::list, selected);
  EXPECT_TRUE(is_near(list.at(0, 0), rgb(0xDEDEDE)));
  EXPECT_TRUE(is_near(list.at(50, 16), rgb(0xDEDEDE)));
  EXPECT_TRUE(is_near(row(look::ListKind::list, ControlState::hover).at(50, 16),
                      window));
  EXPECT_FALSE(
      look->list_background(palette, look::ListKind::list).has_value());

  const test::Image sidebar = row(look::ListKind::sidebar_list, selected);
  EXPECT_TRUE(is_near(sidebar.at(7, 16), window));
  EXPECT_TRUE(is_near(sidebar.at(9, 16), rgb(0xD0D0D0)));
  EXPECT_TRUE(is_near(sidebar.at(50, 16), rgb(0xD0D0D0)));
  EXPECT_TRUE(
      is_near(row(look::ListKind::sidebar_list, ControlState::hover).at(50, 16),
              rgb(0xC2C2C2)));
  const auto panel =
      look->list_background(palette, look::ListKind::sidebar_list);
  if (!panel.has_value()) {
    FAIL() << "a sidebar has no background";
  }
  EXPECT_EQ(*panel, color(0xEBEBEB));
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::sidebar_list}) {
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x00525A));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x272727));
  }
}

TEST(CosmicLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 32, 44 and 16 pixels and 48 x 24 times the font's size
  //   over the theme's 14 pixels, rounded, and the room of the focus around the
  //   switch; a text field has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = cosmiclook::create_cosmic_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 14;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(32 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(32 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(44 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(48 * factor) + 6, std::round(24 * factor) + 6}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(CosmicLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = cosmiclook::create_cosmic_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = cosmiclook::cosmic_palette(dark);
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
