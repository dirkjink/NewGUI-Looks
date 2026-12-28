// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libnumixlook/numix_look.hpp>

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
  const look::Palette palette = numixlook::numix_palette(dark);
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
  draw(*numixlook::create_numix_look(), context, rect);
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
  return drawn(dark, 80, 31,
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

TEST(NumixLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_numix_look() twice in one registry, and
  // find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "numix", the name
  //   "Numix" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(numixlook::register_numix_look(registry).has_value());
  const auto again = numixlook::register_numix_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(numixlook::numix_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "numix");
  EXPECT_EQ(info.display_name, "Numix");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(NumixLookTest, SuppliesTheThemesColors) {
  // What is tested: numix_palette() light and dark, without an accent and
  //   with Numix's own red, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; dark is recognized as dark; that red given as accent
  //   changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = numixlook::numix_palette(false);
  const look::Palette dark = numixlook::numix_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  struct Expected {
    ColorRole role;
    std::uint32_t light;
    std::uint32_t dark;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background,
                 .light = 0xDEDEDE,
                 .dark = 0x444444},
        Expected{
            .role = ColorRole::panel_text, .light = 0x555555, .dark = 0xDDDDDD},
        Expected{.role = ColorRole::list_background,
                 .light = 0xFFFFFF,
                 .dark = 0x333333},
        Expected{.role = ColorRole::list_selected_background,
                 .light = 0xF0544C,
                 .dark = 0xF0544C},
        Expected{.role = ColorRole::list_selected_item_text,
                 .light = 0xFFFFFF,
                 .dark = 0xFFFFFF},
        Expected{
            .role = ColorRole::link_text, .light = 0xF26B64, .dark = 0xF26B64},
        Expected{.role = ColorRole::tool_tip_background,
                 .light = 0x444444,
                 .dark = 0x444444},
        Expected{
            .role = ColorRole::failure, .light = 0xF44336, .dark = 0xF44336}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), rgb(check.light)));
    EXPECT_TRUE(is_near(pixel(dark.get(check.role)), rgb(check.dark)));
  }

  for (const bool is_dark : {false, true}) {
    const look::Palette own =
        numixlook::numix_palette(is_dark, color(0xF0544C));
    const look::Palette none = numixlook::numix_palette(is_dark);
    const auto supplied =
        numixlook::create_numix_look()->colors(is_dark, std::nullopt);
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

TEST(NumixLookTest, FollowsAnotherAccent) {
  // What is tested: numix_palette() with a blue accent, with a yellow and
  //   with an invalid one.
  // Success criteria: focus, progress bar and selections are the blue, links
  //   a blue tone, the window stays as it is; text on the yellow is dark;
  //   the invalid color (a NaN) gives the theme's own palette.
  // Why it matters: a red left over beside a blue selection would look
  //   broken, white on yellow could not be read, a NaN would draw nothing.
  const gfx::Color blue = color(0x3584E4);
  const look::Palette palette = numixlook::numix_palette(false, blue);
  for (const ColorRole role :
       {ColorRole::keyboard_navigation, ColorRole::status_bar,
        ColorRole::list_selected_background,
        ColorRole::menu_selected_background}) {
    EXPECT_EQ(palette.get(role), blue) << static_cast<int>(role);
  }
  const gfx::Color link = palette.get(ColorRole::link_text);
  EXPECT_GT(link.b, link.r);
  EXPECT_GT(link.r, blue.r);
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xDEDEDE));
  EXPECT_LT(numixlook::numix_palette(false, color(0xF9C440))
                .get(ColorRole::list_selected_item_text)
                .r,
            0.5F);

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(numixlook::numix_palette(false, broken).get(ColorRole::status_bar),
            color(0xF0544C));
}

TEST(NumixLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 31 in every state, light and dark: its
  //   border at the top and the side, and its surface at the top and the
  //   bottom.
  // Success criteria: the colors measured in the theme; the default button in
  //   tones of the accent; the corner is the window's.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone.
  struct Colors {
    std::uint32_t line;
    std::uint32_t fill;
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
       .light = {.line = 0xB2B2B2, .fill = 0xF0F0F0},
       .dark = {.line = 0x404040, .fill = 0x525252}},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = {.line = 0x9B9B9B, .fill = 0xF6F6F6},
       .dark = {.line = 0x454545, .fill = 0x626262}},
      {.name = "focus",
       .flags = ControlState::focused,
       .light = {.line = 0x9B9B9B, .fill = 0xF6F6F6},
       .dark = {.line = 0x454545, .fill = 0x626262}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = {.line = 0x9B9B9B, .fill = 0xA7A7A7},
       .dark = {.line = 0x252525, .fill = 0x353535}},
      {.name = "on",
       .flags = ControlState::activated,
       .light = {.line = 0xB2B2B2, .fill = 0xB2B2B2},
       .dark = {.line = 0x2C2C2C, .fill = 0x393939}},
      {.name = "on, hover",
       .flags = ControlState::activated | ControlState::hover,
       .light = {.line = 0x9B9B9B, .fill = 0xA7A7A7},
       .dark = {.line = 0x252525, .fill = 0x353535}},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = {.line = 0xB2B2B2, .fill = 0xD3D3D3},
       .dark = {.line = 0x383838, .fill = 0x484848}},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .light = {.line = 0xB2B2B2, .fill = 0xD3D3D3},
       .dark = {.line = 0x383838, .fill = 0x484848}},
      {.name = "default",
       .flags = standard,
       .light = {.line = 0xEE453C, .fill = 0xF0544C},
       .dark = {.line = 0xEE453C, .fill = 0xF0544C}},
      {.name = "default, hover",
       .flags = standard | ControlState::hover,
       .light = {.line = 0xF15A52, .fill = 0xF26862},
       .dark = {.line = 0xF15A52, .fill = 0xF26862}},
      {.name = "default, pressed",
       .flags = standard | ControlState::clicked,
       .light = {.line = 0xEC291F, .fill = 0xEE3930},
       .dark = {.line = 0xEC291F, .fill = 0xEE3930}},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = {.line = 0xE57974, .fill = 0xE98B87},
       .dark = {.line = 0xA14944, .fill = 0xAB4E49}},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Colors& expected = dark ? check.dark : check.light;
      const test::Image image = button(dark, check.flags);
      EXPECT_TRUE(is_near(image.at(40, 0), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(0, 14), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(40, 1), rgb(expected.fill)));
      EXPECT_TRUE(is_near(image.at(40, 29), rgb(expected.fill)));
      constexpr int smooth = 72;  // the corner is round
      EXPECT_TRUE(
          is_near(image.at(0, 0), rgb(dark ? 0x444444 : 0xDEDEDE), smooth));
    }
  }
}

TEST(NumixLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, with
  //   the focus, pressed and on.
  // Success criteria: only the window's color at rest and disabled, else what a
  //   usual button shows in that state.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xDEDEDE);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags : {flat, flat | ControlState::disabled}) {
    const test::Image hidden = button(false, flags);
    EXPECT_TRUE(is_near(hidden.at(0, 14), window));
    EXPECT_TRUE(is_near(hidden.at(40, 14), window));
    EXPECT_TRUE(is_near(hidden.at(40, 30), window));
  }
  for (const ControlState state :
       {ControlState::hover, ControlState::focused, ControlState::clicked,
        ControlState::activated}) {
    const test::Image shown = button(false, flat | state);
    EXPECT_TRUE(is_near(shown.at(40, 14), button(false, state).at(40, 14), 0));
    EXPECT_TRUE(is_near(shown.at(0, 14), button(false, state).at(0, 14), 0));
  }
}

TEST(NumixLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 16 x 16 with 5 pixels
  //   around them, light and dark, empty, on and disabled: a pixel of the
  //   border, of the surface and of the sign, and the sign of the focus.
  // Success criteria: the measured colors; what is on is filled with the
  //   accent and has a white sign; disabled it is gray, on or not; the mouse
  //   changes nothing.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool dark, bool radio, ControlStateFlags flags) {
    return drawn(dark, 26, 26,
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
    bool dark = false;
    std::uint32_t line = 0;
    std::uint32_t fill = 0;
  };
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  for (const Case& check :
       {Case{.flags = {}, .dark = false, .line = 0xEAEAEA, .fill = 0xFFFFFF},
        Case{.flags = {}, .dark = true, .line = 0x333333, .fill = 0x363636},
        Case{.flags = ControlState::hover,
             .dark = false,
             .line = 0xEAEAEA,
             .fill = 0xFFFFFF},
        Case{.flags = disabled,
             .dark = false,
             .line = 0xAAAAAA,
             .fill = 0xAAAAAA},
        Case{.flags = disabled,
             .dark = true,
             .line = 0x3D3D3D,
             .fill = 0x3D3D3D},
        Case{.flags = on, .dark = false, .line = 0xEE4A41, .fill = 0xF0544C},
        Case{.flags = on | disabled,
             .dark = false,
             .line = 0xAAAAAA,
             .fill = 0xAAAAAA},
        Case{.flags = on | disabled,
             .dark = true,
             .line = 0x3D3D3D,
             .fill = 0x3D3D3D}}) {
    SCOPED_TRACE(testing::Message()
                 << "line " << check.line << ", fill " << check.fill);
    const test::Image box = mark(check.dark, false, check.flags);
    EXPECT_TRUE(is_near(box.at(12, 5), rgb(check.line)));
    EXPECT_TRUE(is_near(box.at(12, 7), rgb(check.fill)));
    EXPECT_TRUE(is_near(box.at(12, 4), rgb(check.dark ? 0x444444 : 0xDEDEDE)));
    EXPECT_TRUE(is_near(mark(check.dark, true, check.flags).at(12, 7),
                        rgb(check.fill)));
  }
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    // the check mark's valley, the middle of the dot and of the bar
    const Rgba8 sign = rgb(0xFFFFFF);
    const Rgba8 accent = rgb(0xF0544C);
    constexpr int smooth = 24;
    EXPECT_TRUE(is_near(mark(dark, false, on).at(12, 14), sign, smooth));
    EXPECT_TRUE(is_near(mark(dark, true, on).at(13, 13), sign, smooth));
    EXPECT_TRUE(is_near(mark(dark, true, on).at(17, 13), accent));
    const test::Image mixed =
        mark(dark, false, ControlState::partially_activated);
    EXPECT_TRUE(is_near(mixed.at(9, 13), sign));
    EXPECT_TRUE(is_near(mixed.at(13, 16), accent));
  }
  EXPECT_TRUE(is_near(mark(false, false, ControlState::focused).at(3, 3),
                      rgb(0xE79995), 3));
}

TEST(NumixLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xDEDEDE)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(NumixLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 68 x 26, the pixel around it included, off, on
  //   and disabled, light and dark: its thumb, its track and its sign.
  // Success criteria: off, the thumb is at the left and a ring at the right of
  //   a gray track; on, the thumb is at the right of the accent and an upright
  //   line at the left; disabled, the track is gray and the thumb darker.
  // Why it matters: the thumb's side and the sign tell the state without
  //   color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 68, 26,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    constexpr int smooth = 24;
    const Rgba8 track = rgb(dark ? 0x404040 : 0xE8E8E8);
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(1, 13), rgb(dark ? 0x3B3B3B : 0xDADADA)));
    EXPECT_TRUE(is_near(off.at(19, 13), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(off.at(49, 13), track));
    EXPECT_TRUE(is_near(off.at(44, 13), rgb(0x8E969E), smooth));
    const test::Image on = toggle(ControlState::activated);
    EXPECT_TRUE(is_near(on.at(49, 13), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(on.at(10, 13), rgb(0xF0544C)));
    EXPECT_TRUE(is_near(on.at(19, 13), rgb(dark ? 0x333333 : 0xFFFFFF)));
    const test::Image disabled =
        toggle(ControlState::activated | ControlState::disabled);
    EXPECT_TRUE(is_near(disabled.at(10, 13), rgb(dark ? 0x3D3D3D : 0xD7D7D7)));
    EXPECT_TRUE(is_near(disabled.at(49, 13), rgb(dark ? 0x525252 : 0xE8EAEC)));
  }
}

TEST(NumixLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: the accent before the position,
  //   the gray groove after it; the vertical one fills from below; disabled
  //   both are pale.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0xF0544C), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 2), rgb(0xF0544C)));
  EXPECT_TRUE(is_near(progress.at(30, 7), rgb(0xF0544C)));
  EXPECT_TRUE(is_near(progress.at(30, 1), rgb(0xD3D3D3)));
  EXPECT_TRUE(is_near(progress.at(30, 0), rgb(0xDEDEDE)));
  EXPECT_TRUE(is_near(progress.at(50, 4), rgb(0xF4F4F4)));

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
  const Rgba8 filled = rgb(0xF0544C);
  const Rgba8 empty = rgb(0xB2B2B2);
  const test::Image across =
      slider(layout::Orientation::horizontal, 100, 9, {});
  EXPECT_TRUE(is_near(across.at(30, 3), filled));
  EXPECT_TRUE(is_near(across.at(30, 5), filled));
  EXPECT_TRUE(is_near(across.at(50, 4), empty));
  EXPECT_TRUE(is_near(across.at(50, 2), rgb(0xDEDEDE)));
  const test::Image upright = slider(layout::Orientation::vertical, 9, 100, {});
  EXPECT_TRUE(is_near(upright.at(4, 70), filled));
  EXPECT_TRUE(is_near(upright.at(4, 50), empty));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 9, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 4), rgb(0xE98B87)));
  EXPECT_TRUE(is_near(disabled.at(50, 4), rgb(0xC6C6C6)));
}

TEST(NumixLookTest, MarksTheThumbUnderTheMouse) {
  // What is tested: a slider's thumb of 17 x 17, at rest, under the mouse,
  //   pressed and disabled: its border and its middle.
  // Success criteria: the measured colors; pressed all of it is in the accent.
  // Why it matters: it tells that the thumb is taken.
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(false, 17, 17,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          layout::Orientation::horizontal);
                 });
  };
  struct Case {
    ControlStateFlags flags;
    std::uint32_t line = 0;
    std::uint32_t fill = 0;
  };
  for (const Case& check :
       {Case{.flags = {}, .line = 0x9B9B9B, .fill = 0xFFFFFF},
        Case{.flags = ControlState::hover, .line = 0x9B9B9B, .fill = 0xFFFFFF},
        Case{
            .flags = ControlState::clicked, .line = 0xF0544C, .fill = 0xF0544C},
        Case{.flags = ControlState::disabled,
             .line = 0x818181,
             .fill = 0xA0A0A0}}) {
    SCOPED_TRACE(testing::Message()
                 << "line " << check.line << ", fill " << check.fill);
    const test::Image image = thumb(check.flags);
    constexpr int smooth = 32;  // the round border's edge is a little paler
    EXPECT_TRUE(is_near(image.at(0, 8), rgb(check.line), smooth));
    EXPECT_TRUE(is_near(image.at(8, 8), rgb(check.fill)));
  }
}

TEST(NumixLookTest, UnderlinesTheSelectedTabAtItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: the selected one has its measured color and, towards the
  //   page, the accent; the other one shows only under the mouse; both leave
  //   the lines of the bar free.
  // Why it matters: tabs can be at any side of their page; an accent at the
  //   wrong side would point away from it.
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
    const Rgba8 window = rgb(0xDEDEDE);
    EXPECT_TRUE(is_near(at_depth(active, 0), window));
    EXPECT_TRUE(is_near(at_depth(active, 1), rgb(0xF6F6F6)));
    EXPECT_TRUE(is_near(at_depth(active, 37), rgb(0xF6F6F6)));
    EXPECT_TRUE(is_near(at_depth(active, 38), rgb(0xF0544C)));
    EXPECT_TRUE(is_near(at_depth(active, 39), rgb(0xF0544C)));
    EXPECT_TRUE(is_near(at_depth(other, 20), window));
    EXPECT_TRUE(is_near(at_depth(hover, 0), window));
    EXPECT_TRUE(is_near(at_depth(hover, 38), rgb(0xEDEDED)));
    EXPECT_TRUE(is_near(at_depth(hover, 39), window));
  }
}

TEST(NumixLookTest, ColorsTheScrollBarsThumb) {
  // What is tested: a vertical scroll bar of 10 x 100 with a thumb from 20 to
  //   60, at rest, under the mouse, pressed, and with nothing to scroll.
  // Success criteria: the measured trough with a line at its left, and the
  //   thumb of 7 pixels; darker under the mouse, in a tone of the accent while
  //   it is pressed; neither with nothing to scroll.
  // Why it matters: a trough alone would look like a thumb over the whole
  //   length.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(false, 10, 100,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const auto upright = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, flags,
                                               upright);
                   gfx::Rect thumb{0, 20, 10, 60};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              upright, look::KnobStyle::none);
                 });
  };
  const test::Image rest = bar({});
  EXPECT_TRUE(is_near(rest.at(0, 40), rgb(0xBDBDBD)));
  EXPECT_TRUE(is_near(rest.at(1, 80), rgb(0xD1D1D1)));
  EXPECT_TRUE(is_near(rest.at(9, 80), rgb(0xD1D1D1)));
  EXPECT_TRUE(is_near(rest.at(1, 40), rgb(0xD1D1D1)));
  EXPECT_TRUE(is_near(rest.at(2, 40), rgb(0x6F6F6F)));
  EXPECT_TRUE(is_near(rest.at(8, 40), rgb(0x6F6F6F)));
  EXPECT_TRUE(is_near(rest.at(9, 40), rgb(0xD1D1D1)));
  EXPECT_TRUE(is_near(bar(ControlState::hover).at(5, 40), rgb(0x434343)));
  EXPECT_TRUE(is_near(bar(ControlState::clicked).at(5, 40), rgb(0xEE3E34)));
  const test::Image idle = bar(ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(7, 40), rgb(0xDEDEDE)));
  EXPECT_TRUE(is_near(idle.at(7, 80), rgb(0xDEDEDE)));
}

TEST(NumixLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 27 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: The measured gray from edge to edge; white text.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = numixlook::numix_palette(dark);
    const test::Image image =
        drawn(dark, 60, 27,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0x686868)));
    EXPECT_TRUE(is_near(image.at(30, 26), rgb(0x686868)));
    EXPECT_EQ(numixlook::create_numix_look()->menu_bar_item_text_color(palette),
              color(0xFFFFFF));
  }
}

TEST(NumixLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 27, 7 below its
  //   top, light and dark, and the mark of an item.
  // Success criteria: the measured colors of the menu and the item, which fills
  //   the menu's width; the mark is a check mark in the accent.
  // Why it matters: the menu is dark in both variants; a mark in a color for
  //   a light one could not be seen.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto text = color(0xEEEEEE);
    const test::Image image =
        drawn(dark, 66, 60,
              [&text](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_menu_background(context, rect, {}, {});
                gfx::Rect item{0, 7, 66, 34};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
                look.draw_menu_item_mark(context, {1, 36, 30, 58}, text, {});
              });
    EXPECT_TRUE(is_near(image.at(0, 3), rgb(0x444444)));
    EXPECT_TRUE(is_near(image.at(0, 15), rgb(0xF0544C)));
    EXPECT_TRUE(is_near(image.at(65, 8), rgb(0xF0544C)));
    EXPECT_TRUE(is_near(image.at(50, 50), rgb(0x444444)));
    // the check mark, which grows with the font
    int accents = 0;
    for (std::int32_t x = 2; x < 30; x++) {
      for (std::int32_t y = 37; y < 57; y++) {
        accents += is_near(image.at(x, y), rgb(0xF0544C), 24) ? 1 : 0;
      }
    }
    EXPECT_GT(accents, 8);
    EXPECT_LT(accents, 60);
  }
}

TEST(NumixLookTest, KeepsTheTextOfADropDownLegible) {
  // What is tested: the background of a drop-down of 100 x 27 in every state,
  //   light and dark, against ColorRole::menu_item_text, in which NewGUI
  //   writes its text; the arrow of a menu's item and one of another control.
  // Success criteria: the background is the dark variant's button in both; the
  //   item's arrow has the color it names, the other one the text's.
  // Why it matters: Numix's menus are dark in both variants. On the light
  //   variant's button their light text could not be read.
  for (const bool dark : {false, true}) {
    for (const ControlStateFlags flags :
         {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
          ControlStateFlags(ControlState::clicked),
          ControlStateFlags(ControlState::disabled)}) {
      const test::Image field = drawn(
          dark, 100, 27,
          [flags](const look::ControlLook& look, look::DrawContext& context,
                  gfx::Rect& rect) {
            look.draw_menu_field_background(context, rect, {}, true, flags);
          });
      EXPECT_LT(field.at(30, 13).r, 0x70);
    }
    const test::Image arrow =
        drawn(dark, 20, 20,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_arrow_shape(context, rect, color(0xEEEEEE),
                                      look::ArrowDirection::right, {}, 0.75F);
              });
    EXPECT_TRUE(is_near(arrow.at(10, 10), rgb(0xEEEEEE)));
    const test::Image drop_down =
        drawn(dark, 20, 20,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_arrow_shape(context, rect, color(0xF0F0F0),
                                      look::ArrowDirection::down);
              });
    EXPECT_TRUE(is_near(drop_down.at(10, 10), rgb(dark ? 0xDDDDDD : 0x555555)));
  }
}

TEST(NumixLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 28 with the two buttons of a spinner in
  //   its end, 26 x 26 each, at rest, and pressed with the focus.
  // Success criteria: The buttons have the surface of a button, with a line
  //   before each; pressed they are darker; the field's border stays around
  //   them. The sign's area is a square in the middle.
  // Why it matters: The theme has one frame around text and buttons; the
  //   buttons are drawn over a part of the field.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(false, 110, 28,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   const look::BorderFlags level =
                       look::Border::top | look::Border::bottom;
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                   gfx::Rect first{57, 1, 83, 27};
                   look.draw_spinner_button(context, first, {}, flags, level);
                   gfx::Rect last{83, 1, 109, 27};
                   look.draw_spinner_button(context, last, {}, flags,
                                            level | look::Border::right);
                   *sign = last;
                 });
  };
  gfx::Rect sign{};
  const test::Image rest = field({}, &sign);
  EXPECT_TRUE(is_near(rest.at(40, 14), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(57, 14), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(rest.at(70, 14), rgb(0xF0F0F0)));
  EXPECT_TRUE(is_near(rest.at(83, 14), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(rest.at(96, 14), rgb(0xF0F0F0)));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(96, 14), rgb(0xA7A7A7)));
  EXPECT_TRUE(is_near(marked.at(40, 14), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(marked.at(90, 0), rgb(0x8E8E8E)));
  EXPECT_TRUE(is_near(marked.at(109, 14), rgb(0x8E8E8E)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 26);
}

TEST(NumixLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xA7A7A7)));
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(NumixLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 32 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: The measured colors of border and surface, the latter
  //   darker inside the border at rest, but not below; the background of the
  //   text is the surface's; an invalid field has a red
  //   border and a reddish surface.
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
       .line = 0xB2B2B2,
       .dark_line = 0x363636,
       .fill = 0xFFFFFF,
       .dark_fill = 0x333333},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xB2B2B2,
       .dark_line = 0x363636,
       .fill = 0xFFFFFF,
       .dark_fill = 0x333333},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x8E8E8E,
       .dark_line = 0x2D2D2D,
       .fill = 0xFFFFFF,
       .dark_fill = 0x333333},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xB2B2B2,
       .dark_line = 0x363636,
       .fill = 0xE6E6E6,
       .dark_fill = 0x2E2E2E},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .line = 0xE21B0C,
       .dark_line = 0xE21B0C,
       .fill = 0xF98E86,
       .dark_fill = 0xA73C35},
  };
  const auto look = numixlook::create_numix_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette = numixlook::numix_palette(dark);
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
      // darker inside the border, but not below
      EXPECT_FALSE(check.flags == ControlStateFlags{} &&
                   is_near(image.at(50, 1), fill));
      EXPECT_TRUE(is_near(image.at(50, 30), fill));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), fill));
    }
  }
}

TEST(NumixLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: Only column titles are bold, in a paler color;
  //   the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = numixlook::create_numix_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(numixlook::numix_palette(false)),
            color(0xAAAAAA));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(NumixLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 25 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: the accent from edge to edge with white text; the mouse
  //   changes nothing; no list has a color of its own.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 25,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = numixlook::create_numix_look();
  const look::Palette palette = numixlook::numix_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    EXPECT_TRUE(is_near(row(kind, selected).at(0, 0), rgb(0xF0544C)));
    EXPECT_TRUE(is_near(row(kind, selected).at(50, 12), rgb(0xF0544C)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 12), rgb(0xDEDEDE)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_background(palette, kind), std::nullopt);
  }
}

TEST(NumixLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 31, 34 and 16 pixels and 66 x 24 times the font's size
  //   over 10 pt, rounded, and a pixel around the switch; a text
  //   field has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = numixlook::create_numix_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(66 * factor) + 2, std::round(24 * factor) + 2}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(NumixLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = numixlook::create_numix_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = numixlook::numix_palette(dark);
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
