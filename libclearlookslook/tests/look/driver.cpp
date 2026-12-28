// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libclearlookslook/clearlooks_look.hpp>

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
test::Image drawn(float width, float height, const Drawing& draw) {
  const look::Palette palette = clearlookslook::clearlooks_palette(false);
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
  draw(*clearlookslook::create_clearlooks_look(), context, rect);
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

test::Image button(ControlStateFlags flags) {
  return drawn(80, 33,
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

TEST(ClearlooksLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_clearlooks_look() twice in one registry, and
  // find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "clearlooks", the name
  //   "Clearlooks" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(clearlookslook::register_clearlooks_look(registry).has_value());
  const auto again = clearlookslook::register_clearlooks_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(clearlookslook::clearlooks_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "clearlooks");
  EXPECT_EQ(info.display_name, "Clearlooks");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(ClearlooksLookTest, SuppliesTheThemesColors) {
  // What is tested: clearlooks_palette() without an accent and with
  // Clearlooks's own
  //   blue, also asked for as a dark one, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; it is a light palette in every case; that blue given as
  //   accent changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors; the
  //   theme has no dark variant, and a mixture could not be read.
  const look::Palette palette = clearlookslook::clearlooks_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xEDECEB},
        Expected{.role = ColorRole::panel_text, .color = 0x1A1A1A},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x86ABD9},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_item_text, .color = 0x000000},
        Expected{.role = ColorRole::link_text, .color = 0x1A1A1A},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xF5F5B5},
        Expected{.role = ColorRole::failure, .color = 0xCC0000}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }

  const look::Palette own =
      clearlookslook::clearlooks_palette(false, color(0x86ABD9));
  const auto supplied =
      clearlookslook::create_clearlooks_look()->colors(true, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  EXPECT_FALSE(supplied->is_dark());
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(own.get(role), palette.get(role)) << i;
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(ClearlooksLookTest, FollowsAnotherAccent) {
  // What is tested: clearlooks_palette() with a green accent, with a yellow one
  //   and with an invalid one.
  // Success criteria: progress bar, selections and title bar are the green, the
  // sign
  //   of the focus a green tone, the window and links stay; text on the yellow
  //   is dark; the invalid color (a NaN) gives the theme's own palette.
  // Why it matters: a blue left over beside a green selection would look
  //   broken, white text on yellow could not be read, a NaN would draw nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette palette =
      clearlookslook::clearlooks_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::window_tab}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  const gfx::Color focus = palette.get(ColorRole::keyboard_navigation);
  EXPECT_GT(focus.g, focus.r);
  EXPECT_GT(focus.g, focus.b);
  EXPECT_NE(focus, accent);
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xEDECEB));
  EXPECT_EQ(palette.get(ColorRole::link_text), color(0x1A1A1A));
  EXPECT_EQ(clearlookslook::clearlooks_palette(false, color(0xF9C440))
                .get(ColorRole::list_selected_item_text),
            color(0x1A1A1A));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(clearlookslook::clearlooks_palette(false, broken)
                .get(ColorRole::status_bar),
            color(0x86ABD9));
}

TEST(ClearlooksLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 33 in every state: its border, the line
  //   inside it, the surface above and below the edge in its middle and at the
  //   bottom, and the row below the border.
  // Success criteria: the colors measured in the theme; the corner is the
  //   window's.
  // Why it matters: these are the most frequent control; the edge in the
  //   middle, its gloss, is what one knows the theme by.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line = 0;
    std::uint32_t first = 0;
    std::uint32_t above = 0;
    std::uint32_t below = 0;
    std::uint32_t bottom = 0;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .line = 0x918E8C,
       .first = 0xFDFCFC,
       .above = 0xFBFAFA,
       .below = 0xF4F3F2,
       .bottom = 0xEAE9E8},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0x918E8C,
       .first = 0xFFFFFF,
       .above = 0xFFFFFF,
       .below = 0xF5F4F4,
       .bottom = 0xEEEDED},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .line = 0x918E8C,
       .first = 0xCDCBC8,
       .above = 0xCFCDCA,
       .below = 0xC8C5C3,
       .bottom = 0xC4C1BE},
      {.name = "on",
       .flags = ControlState::activated,
       .line = 0x918E8C,
       .first = 0xCDCBC8,
       .above = 0xCFCDCA,
       .below = 0xC8C5C3,
       .bottom = 0xC4C1BE},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xA9A5A2,
       .first = 0xF8F8F7,
       .above = 0xF0EFEE,
       .below = 0xEAE9E8,
       .bottom = 0xE5E4E2},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .line = 0xA9A5A2,
       .first = 0xEAE9E8,
       .above = 0xF0EFEE,
       .below = 0xEAE9E8,
       .bottom = 0xE5E4E2}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_TRUE(is_near(image.at(40, 0), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(0, 16), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(79, 16), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(40, 31), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(check.first)));
    EXPECT_TRUE(is_near(image.at(40, 14), rgb(check.above)));
    EXPECT_TRUE(is_near(image.at(40, 17), rgb(check.below)));
    EXPECT_TRUE(is_near(image.at(40, 28), rgb(check.bottom)));
    EXPECT_TRUE(is_near(image.at(40, 32), rgb(0xF8F7F7)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xEDECEB), 12));
  }
}

TEST(ClearlooksLookTest, MarksTheButtonWithTheFocus) {
  // What is tested: a button with the focus, the default button, and one with
  //   the focus that is disabled.
  // Success criteria: with the focus the measured blue surface and a dotted
  //   line inside the border, whose color stays; the default button has a blue
  //   border and the surface at rest; the disabled one shows nothing.
  // Why it matters: it is the only sign of where the next key press goes, and
  //   of the button the enter key presses.
  const test::Image rest = button({});
  const test::Image focused = button(ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(40, 0), rgb(0x918E8C)));
  EXPECT_TRUE(is_near(focused.at(40, 14), rgb(0xDDE5EE)));
  EXPECT_TRUE(is_near(focused.at(40, 28), rgb(0xD2DCE7)));
  const Rgba8 one = focused.at(40, 1);
  const Rgba8 other = focused.at(41, 1);
  const bool first_is_dot = one.r < other.r;
  EXPECT_TRUE(is_near(first_is_dot ? one : other, rgb(0x869CB9)));
  EXPECT_TRUE(is_near(first_is_dot ? other : one, rgb(0xE7EEF6)));

  const test::Image chosen = button(ControlState::default_button);
  EXPECT_TRUE(is_near(chosen.at(40, 0), rgb(0x4B6E99)));
  EXPECT_TRUE(is_near(chosen.at(79, 16), rgb(0x4B6E99)));
  EXPECT_TRUE(is_near(chosen.at(1, 16), rgb(0xD1DFF0)));
  EXPECT_TRUE(is_near(chosen.at(40, 17), rest.at(40, 17), 0));

  const ControlStateFlags disabled = ControlState::disabled;
  for (const std::int32_t row : {0, 1, 16}) {
    EXPECT_TRUE(is_near(button(disabled | ControlState::focused).at(40, row),
                        button(disabled).at(40, row), 0));
  }
}

TEST(ClearlooksLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed,
  //   on and with the focus.
  // Success criteria: only the window's color at rest and disabled; under the
  //   mouse, pressed and on the same as a usual button; with the focus a blue
  //   border.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xEDECEB);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags : {flat, flat | ControlState::disabled}) {
    const test::Image hidden = button(flags);
    EXPECT_TRUE(is_near(hidden.at(0, 16), window, 0));
    EXPECT_TRUE(is_near(hidden.at(40, 16), window, 0));
    EXPECT_TRUE(is_near(hidden.at(40, 32), window, 0));
  }
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::activated}) {
    const test::Image shown = button(flat | state);
    EXPECT_TRUE(is_near(shown.at(40, 16), button(state).at(40, 16), 0));
    EXPECT_TRUE(is_near(shown.at(0, 16), rgb(0x918E8C)));
  }
  EXPECT_TRUE(
      is_near(button(flat | ControlState::focused).at(0, 16), rgb(0x5C7CA3)));
}

TEST(ClearlooksLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 12 x 12 with 5 pixels
  //   around them, off, on, mixed, under the mouse and disabled: the border,
  //   the shade beside it, the surface and the sign; the sign of the focus.
  // Success criteria: the measured colors: a white box with a black sign, pale
  // blue
  //   under the mouse, gray when disabled; the focus is a dotted blue line.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(22, 22,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   rect = {5, 5, 17, 17};
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  const test::Image off = mark(false, {});
  EXPECT_TRUE(is_near(off.at(11, 5), rgb(0x787571)));
  EXPECT_TRUE(is_near(off.at(16, 11), rgb(0x787571)));
  EXPECT_TRUE(is_near(off.at(4, 11), rgb(0xE0DEDD)));
  EXPECT_TRUE(is_near(off.at(17, 11), rgb(0xFBFBFA)));
  EXPECT_TRUE(is_near(off.at(11, 11), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mark(true, {}).at(11, 11), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mark(false, disabled).at(5, 11), rgb(0xA7A3A0)));
  const test::Image hovered = mark(false, ControlState::hover);
  EXPECT_TRUE(is_near(hovered.at(5, 11), rgb(0x5C7CA3)));
  EXPECT_TRUE(is_near(hovered.at(11, 11), rgb(0xC9DAEF)));
  // beside the sign and on it; the middle of the dot and of the bar
  const Rgba8 sign = rgb(0x1A1A1A);
  EXPECT_TRUE(is_near(mark(false, on).at(7, 7), rgb(0xFFFFFF)));
  EXPECT_FALSE(is_near(mark(false, on).at(10, 14), rgb(0xFFFFFF), 100));
  EXPECT_TRUE(is_near(mark(true, on).at(11, 11), sign));
  EXPECT_TRUE(is_near(mark(true, on | disabled).at(11, 11), rgb(0x84827E)));
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(11, 11), sign));
  EXPECT_TRUE(is_near(mixed.at(11, 14), rgb(0xFFFFFF)));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::focused).at(4 + 6, 3), rgb(0x5C7CA3)));
}

TEST(ClearlooksLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xEDECEB)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(ClearlooksLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 78 x 27, off, on and disabled.
  // Success criteria: off, the blue thumb is the left half and a circle lies in
  //   the right one; on, the thumb is the right half and a dark line lies on
  //   the blue gradient at the left; disabled, there is no blue.
  // Why it matters: the thumb's side and the sign tell the state without color.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(78, 27,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(10, 0), rgb(0x918E8C)));
  EXPECT_TRUE(is_near(off.at(10, 1), rgb(0x6688B2)));
  EXPECT_TRUE(is_near(off.at(10, 14), rgb(0x97B9E2)));
  EXPECT_TRUE(is_near(off.at(45, 13), rgb(0xEDECEB)));
  EXPECT_TRUE(is_near(off.at(57, 13), rgb(0xEDECEB)));
  EXPECT_TRUE(is_near(off.at(53, 13), rgb(0x1A1A1A), 20));
  EXPECT_TRUE(is_near(off.at(40, 26), rgb(0xF8F7F7)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(60, 1), rgb(0x6688B2)));
  EXPECT_TRUE(is_near(on.at(70, 14), rgb(0x97B9E2)));
  EXPECT_TRUE(is_near(on.at(10, 1), rgb(0x5072A0), 4));
  EXPECT_TRUE(is_near(on.at(10, 24), rgb(0xC3D7F0), 4));
  EXPECT_TRUE(is_near(on.at(19, 13), rgb(0x1A1A1A)));
  const test::Image disabled =
      toggle(ControlState::activated | ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(10, 13), rgb(0xEDECEB)));
  EXPECT_TRUE(is_near(disabled.at(70, 5), rgb(0xF3F2F2), 3));
}

TEST(ClearlooksLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 19 and a slider's bar of 100 x 9 at
  //   40 %, horizontal, and a vertical slider's bar.
  // Success criteria: the measured blues before the position, with darker
  //   stripes in the progress bar, the gray trough after it; the vertical one
  //   fills from below; disabled the filled part is paler.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(100, 19,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x86ABD9), 40);
            });
  EXPECT_TRUE(is_near(progress.at(20, 0), rgb(0x6688B2)));
  EXPECT_TRUE(is_near(progress.at(39, 9), rgb(0x6688B2)));
  // at this height a stripe goes from 10 to 27
  EXPECT_TRUE(is_near(progress.at(5, 10), rgb(0x94B6E0), 3));
  EXPECT_TRUE(is_near(progress.at(18, 10), rgb(0x8CACD4), 3));
  EXPECT_TRUE(is_near(progress.at(32, 10), rgb(0x94B6E0), 3));
  EXPECT_TRUE(is_near(progress.at(60, 0), rgb(0x918E8C)));
  EXPECT_TRUE(is_near(progress.at(60, 9), rgb(0xD6D4D2)));
  EXPECT_TRUE(is_near(progress.at(60, 18), rgb(0xF8F7F7)));

  const auto slider = [](layout::Orientation orientation, float width,
                         float height, ControlStateFlags flags) {
    return drawn(width, height,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   look.draw_slider_bar(context, rect, {}, bar, bar, 0.4F,
                                        flags, orientation);
                 });
  };
  const Rgba8 filled = rgb(0x8EB2DF);
  const Rgba8 empty = rgb(0xD7D5D3);
  const test::Image across =
      slider(layout::Orientation::horizontal, 100, 9, {});
  EXPECT_TRUE(is_near(across.at(30, 2), rgb(0x597BA6)));
  EXPECT_TRUE(is_near(across.at(30, 4), filled));
  EXPECT_TRUE(is_near(across.at(50, 2), rgb(0x888481)));
  EXPECT_TRUE(is_near(across.at(50, 4), empty));
  EXPECT_TRUE(is_near(across.at(50, 6), rgb(0x888481)));
  const test::Image upright = slider(layout::Orientation::vertical, 9, 100, {});
  EXPECT_TRUE(is_near(upright.at(4, 70), filled));
  EXPECT_TRUE(is_near(upright.at(4, 50), empty));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 9, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 4), rgb(0xE2EDFB)));
  EXPECT_TRUE(is_near(disabled.at(50, 4), rgb(0xEDECEB)));
}

TEST(ClearlooksLookTest, TurnsTheThumbOfASlider) {
  // What is tested: a slider's thumb in its rectangle of 21 x 13, horizontal,
  //   and of 13 x 21, vertical; its border at rest and with the focus, and its
  //   three lines.
  // Success criteria: the measured colors; the lines lie across the direction
  //   the thumb moves in, in its middle.
  // Why it matters: the lines are the thumb's sign that it can be dragged, and
  //   in which direction.
  const auto thumb = [](layout::Orientation orientation,
                        ControlStateFlags flags) {
    const bool horizontal = orientation == layout::Orientation::horizontal;
    return drawn(horizontal ? 21 : 13, horizontal ? 13 : 21,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          orientation);
                 });
  };
  const Rgba8 line = rgb(0x868482);
  const Rgba8 grip = rgb(0x6D6A68);
  const test::Image across = thumb(layout::Orientation::horizontal, {});
  EXPECT_TRUE(is_near(across.at(0, 6), line));
  EXPECT_TRUE(is_near(across.at(10, 0), line));
  const test::Image upright = thumb(layout::Orientation::vertical, {});
  EXPECT_TRUE(is_near(upright.at(6, 0), line));
  for (const std::int32_t at : {7, 10, 13}) {
    EXPECT_TRUE(is_near(across.at(at, 6), grip));
    EXPECT_FALSE(is_near(across.at(at + 1, 6), grip, 60));
    EXPECT_TRUE(is_near(upright.at(6, at), grip));
    EXPECT_FALSE(is_near(upright.at(6, at + 1), grip, 60));
  }
  EXPECT_TRUE(is_near(
      thumb(layout::Orientation::horizontal, ControlState::focused).at(0, 6),
      rgb(0x5C7CA3)));
}

TEST(ClearlooksLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: the selected one has a blue cap inside the bar's border
  // and
  //   turns into the page's color up to the page; the other one is darker,
  //   begins 3 pixels lower and leaves the row beside the page free.
  // Why it matters: tabs can be at any side of their page; a border at the
  //   wrong side would close the selected tab.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected, ControlStateFlags flags) {
      return drawn(40, 40,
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
    // the pixel \a depth from the bar's outer edge and \a along it
    const auto at_depth = [side](const test::Image& image, std::int32_t depth,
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
    const Rgba8 window = rgb(0xEDECEB);
    const test::Image active = tab(true, {});
    EXPECT_TRUE(is_near(at_depth(active, 0, 20), window));
    EXPECT_TRUE(is_near(at_depth(active, 1, 20), rgb(0x4B6E9B)));
    EXPECT_TRUE(is_near(at_depth(active, 3, 20), rgb(0xA3C1E7), 3));
    EXPECT_TRUE(is_near(at_depth(active, 5, 20), rgb(0x85A3C9)));
    EXPECT_TRUE(is_near(at_depth(active, 6, 20), rgb(0xFCFCFC)));
    EXPECT_TRUE(is_near(at_depth(active, 39, 20), rgb(0xF2F1F0)));
    EXPECT_TRUE(is_near(at_depth(active, 39, 0), rgb(0xADAAA7)));
    const test::Image other = tab(false, ControlState::hover);
    EXPECT_TRUE(is_near(at_depth(other, 3, 20), window));
    EXPECT_TRUE(is_near(at_depth(other, 4, 20), rgb(0xADAAA7)));
    EXPECT_TRUE(is_near(at_depth(other, 5, 20), rgb(0xF6F5F5)));
    EXPECT_TRUE(is_near(at_depth(other, 20, 20), rgb(0xDBDAD8), 3));
    EXPECT_TRUE(is_near(at_depth(other, 38, 20), rgb(0xCFCDCA)));
    EXPECT_TRUE(is_near(at_depth(other, 39, 20), window));
  }
}

TEST(ClearlooksLookTest, DrawsTheScrollBarWithItsButtons) {
  // What is tested: a scroll bar of 16 x 100 and one of 100 x 16 with a thumb
  //   from 20 to 60, at rest, under the mouse and with nothing to scroll, and a
  //   button at its end at rest, pressed and disabled.
  // Success criteria: the measured colors: a blue thumb as wide as the bar with
  //   its gloss along it and three lines in its middle; the mouse changes
  //   nothing; no thumb with nothing to scroll. The button gets darker when
  //   pressed, its arrow gray when disabled.
  // Why it matters: the gloss runs along the bar in both directions; a thumb
  //   over a bar that does nothing would mislead.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{0, 20, 16, 60} : gfx::Rect{20, 0, 60, 16};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const test::Image upright = bar(layout::Orientation::vertical, {});
  const test::Image across = bar(layout::Orientation::horizontal, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             std::uint32_t expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), rgb(expected), 3));
    EXPECT_TRUE(is_near(across.at(along, depth), rgb(expected), 3));
  };
  expect_at(8, 10, 0xD5D3D1);
  expect_at(0, 10, 0xA29E9B);
  expect_at(8, 20, 0x5982B6);
  expect_at(0, 30, 0x5982B6);
  expect_at(1, 30, 0xA0C0E6);
  expect_at(7, 30, 0x9DBDE5);
  expect_at(8, 30, 0x97B8E2);
  expect_at(14, 30, 0x93B5E0);
  expect_at(8, 39, 0x728295);
  const auto vertical = layout::Orientation::vertical;
  EXPECT_TRUE(is_near(bar(vertical, ControlState::hover).at(8, 30),
                      upright.at(8, 30), 0));
  EXPECT_TRUE(
      is_near(bar(vertical, ControlState::disabled).at(8, 30), rgb(0xD5D3D1)));

  const auto end = [](ControlStateFlags flags, bool down) {
    return drawn(16, 16,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect, {}, {}, flags, look::ArrowDirection::down,
                       layout::Orientation::vertical, down);
                 });
  };
  EXPECT_TRUE(is_near(end({}, false).at(8, 0), rgb(0x888481)));
  EXPECT_TRUE(is_near(end({}, false).at(2, 3), rgb(0xFAFAF9), 3));
  EXPECT_TRUE(is_near(end({}, false).at(8, 8), rgb(0x1A1A1A)));
  EXPECT_TRUE(is_near(end({}, true).at(2, 3), rgb(0xD6D4D1), 3));
  EXPECT_TRUE(
      is_near(end(ControlState::disabled, false).at(8, 8), rgb(0xA9A5A2)));
  EXPECT_TRUE(
      clearlookslook::create_clearlooks_look()->has_scroll_bar_arrows());
}

TEST(ClearlooksLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of a menu bar of 60 x 27 and of an open
  //   title in it, and the color of its text.
  // Success criteria: The measured gradient of the bar; the title has the
  // selection's
  //   colors with a line around it and white text.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 27,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_menu_bar_background(context, rect, {}, {});
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, rect, {}, ControlState::activated);
                   }
                 });
  };
  EXPECT_TRUE(is_near(bar(false).at(30, 0), rgb(0xEBEAE9)));
  EXPECT_TRUE(is_near(bar(false).at(30, 26), rgb(0xE4E3E1)));
  EXPECT_TRUE(is_near(bar(true).at(30, 0), rgb(0x4B6E9B)));
  EXPECT_TRUE(is_near(bar(true).at(0, 13), rgb(0x4B6E9B)));
  EXPECT_TRUE(is_near(bar(true).at(30, 1), rgb(0xA3C1E8)));
  EXPECT_TRUE(is_near(bar(true).at(30, 25), rgb(0x85AAD9)));
  EXPECT_EQ(clearlookslook::create_clearlooks_look()->menu_bar_item_text_color(
                clearlookslook::clearlooks_palette(false)),
            color(0xFFFFFF));
}

TEST(ClearlooksLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 70 with a selected item of 29, 7 below its
  //   top, the mark of an item, and the arrow of one with a submenu; the band
  //   around a menu.
  // Success criteria: the measured colors of the menu, its line and the item,
  //   which fills the menu's width; the mark is a check mark without a box;
  //   mark and arrow have the color of the text; the band is 2 wide.
  // Why it matters: the selected item is what a click chooses; menus lie over
  //   windows of the same white and need an edge.
  const gfx::Color text = color(0x000000);
  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image image =
      drawn(66, 70,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{1, 7, 65, 36};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {1, 40, 22, 69}, text, {});
              gfx::Rect arrow{48, 40, 60, 69};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, menu_tint);
            });
  const Rgba8 menu = rgb(0xFFFFFF);
  EXPECT_TRUE(is_near(image.at(0, 38), rgb(0xADAAA7)));
  EXPECT_TRUE(is_near(image.at(1, 20), rgb(0x4B6E9B)));
  EXPECT_TRUE(is_near(image.at(33, 7), rgb(0x4B6E9B)));
  EXPECT_TRUE(is_near(image.at(33, 8), rgb(0xA4C2E8)));
  EXPECT_TRUE(is_near(image.at(33, 34), rgb(0x84A9D9)));
  EXPECT_TRUE(is_near(image.at(40, 60), menu));
  EXPECT_TRUE(is_near(image.at(54, 54), pixel(text), 6));
  int dark_pixels = 0;
  for (std::int32_t y = 40; y < 68; y++) {
    for (std::int32_t x = 2; x < 22; x++) {
      dark_pixels += is_near(image.at(x, y), menu, 100) ? 0 : 1;
    }
  }
  EXPECT_GT(dark_pixels, 10);
  EXPECT_LT(dark_pixels, 60);

  const test::Image band =
      drawn(20, 20,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              const look::Insets insets = look.menu_shadow_insets();
              look.draw_menu_shadow(
                  context, {rect.x0 + insets.left, rect.y0 + insets.top,
                            rect.x1 - insets.right, rect.y1 - insets.bottom});
            });
  EXPECT_TRUE(is_near(band.at(1, 10), rgb(0xBEBBB8)));
  EXPECT_TRUE(is_near(band.at(2, 10), rgb(0xEDECEB)));
  EXPECT_TRUE(is_near(band.at(10, 19), rgb(0xBEBBB8)));
}

TEST(ClearlooksLookTest, DropDownsAreButtonsWithAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 33, whose bar
  //   lies 2 pixels inside it, against a button, in every state, and the color
  //   of its arrow.
  // Success criteria: the button's pixels, but for the arrow, which has the
  //   text's color or, disabled, a paler one.
  // Why it matters: the widget draws frame and bar apart; a gradient that began
  //   anew in the bar would show as a box within the button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 33,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   gfx::Rect bar = rect.inset_by_copy(2, 2);
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   look.draw_menu_field_background(context, bar, base, true,
                                                   flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::focused),
        ControlStateFlags(ControlState::disabled)}) {
    const test::Image drop_down = field(flags);
    const test::Image plain = button(flags);
    for (std::int32_t y = 0; y < 33; y++) {
      for (const std::int32_t x : {0, 1, 2, 3, 30, 77, 78, 79}) {
        // the smoothed corners differ: a button's surface is drawn twice
        if ((x < 4 || x > 75) && (y < 4 || y > 28)) {
          continue;
        }
        SCOPED_TRACE(testing::Message() << x << ", " << y);
        EXPECT_TRUE(is_near(drop_down.at(x, y), plain.at(x, y)));
      }
    }
  }
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto arrow = static_cast<std::int32_t>(79 - std::round(13 * factor));
  EXPECT_TRUE(is_near(field({}).at(arrow, 16), rgb(0x1A1A1A), 6));
  EXPECT_TRUE(
      is_near(field(ControlState::disabled).at(arrow, 16), rgb(0xA9A5A2), 6));
}

TEST(ClearlooksLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 30 with the button for counting up in its
  //   end, 30 x 27, at rest, and pressed with the focus.
  // Success criteria: A button's surface with a line at its left; the field's
  //   border in the color of the focus stays around it. The sign's area is a
  //   square in the middle.
  // Why it matters: The theme has one frame around text and buttons; the
  //   button is drawn over a part of the field.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(110, 30,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                   gfx::Rect button{79, 1, 109, 28};
                   look.draw_spinner_button(context, button, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   *sign = button;
                 });
  };
  gfx::Rect sign{};
  const test::Image rest = field({}, &sign);
  EXPECT_TRUE(is_near(rest.at(79, 15), rgb(0xA29E9B)));
  EXPECT_TRUE(is_near(rest.at(90, 12), rgb(0xFBFAFA)));
  EXPECT_TRUE(is_near(rest.at(90, 25), rgb(0xEAE9E8)));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(90, 12), rgb(0xCFCDCA), 3));
  EXPECT_TRUE(is_near(marked.at(40, 15), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(marked.at(90, 0), rgb(0x5C7CA3)));
  EXPECT_TRUE(is_near(marked.at(109, 15), rgb(0x5C7CA3)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 27);
}

TEST(ClearlooksLookTest, ShowsThePressedSpinnerButton) {
  // What is tested: The middle of a spinner's button of 30 x 28, at rest,
  //   pressed as NewGUI's spinner says it (activated) and as other controls do
  //   (clicked), and disabled.
  // Success criteria: Both ways of pressing give the same color, another one
  //   than at rest; a disabled button does not show them.
  // Why it matters: The button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  const auto middle = [](ControlStateFlags flags) {
    return drawn(30, 28,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                 })
        .at(15, 14);
  };
  const Rgba8 pressed = middle(ControlState::activated);
  EXPECT_TRUE(is_near(pressed, rgb(0xC8C6C3)));
  EXPECT_TRUE(is_near(pressed, middle(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, middle({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(middle(disabled | ControlState::activated), middle(disabled), 0));
}

TEST(ClearlooksLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 30 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid.
  // Success criteria: The measured colors of border, inner shade and surface;
  // the background of the text is the surface's; an invalid
  //   field has a red border.
  // Why it matters: The text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line = 0;
    std::uint32_t shade = 0;
    std::uint32_t fill = 0;
  };
  const std::vector<Case> cases{{.name = "rest",
                                 .flags = {},
                                 .line = 0x918E8C,
                                 .shade = 0xE4E3E1,
                                 .fill = 0xFFFFFF},
                                {.name = "hover",
                                 .flags = ControlState::hover,
                                 .line = 0x918E8C,
                                 .shade = 0xE4E3E1,
                                 .fill = 0xFFFFFF},
                                {.name = "focus",
                                 .flags = ControlState::focused,
                                 .line = 0x5C7CA3,
                                 .shade = 0xCDDBED,
                                 .fill = 0xFFFFFF},
                                {.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .line = 0xA9A5A2,
                                 .shade = 0xE6E5E4,
                                 .fill = 0xEDECEB},
                                {.name = "invalid",
                                 .flags = ControlState::invalid,
                                 .line = 0xCC0000,
                                 .shade = 0xE4E3E1,
                                 .fill = 0xFFFFFF}};
  const auto look = clearlookslook::create_clearlooks_look();
  const look::Palette palette = clearlookslook::clearlooks_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 30,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(0, 16), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(check.shade)));
    EXPECT_TRUE(is_near(image.at(50, 16), rgb(check.fill)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.fill)));
  }
}

TEST(ClearlooksLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: No label is bold, all have the usual color; the look
  //   wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = clearlookslook::create_clearlooks_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(
      look->column_title_text_color(clearlookslook::clearlooks_palette(false)),
      color(0x1A1A1A));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(ClearlooksLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 26 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: the measured gradient from edge to edge with white text;
  // under
  //   the mouse a pale one in plain lists and nothing in trees, as in the
  //   theme; a sidebar has the window's color.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 26,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = clearlookslook::create_clearlooks_look();
  const look::Palette palette = clearlookslook::clearlooks_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xA4C2E8)));
    EXPECT_TRUE(is_near(image.at(99, 25), rgb(0x84A9D9)));
    const bool plain =
        kind == look::ListKind::list || kind == look::ListKind::sidebar_list;
    EXPECT_TRUE(is_near(row(kind, ControlState::hover).at(50, 0),
                        rgb(plain ? 0xE1ECFA : 0xEDECEB)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    const bool sidebar = kind == look::ListKind::sidebar_list ||
                         kind == look::ListKind::sidebar_outline;
    const auto background = look->list_background(palette, kind);
    EXPECT_EQ(background.has_value(), sidebar);
    if (background.has_value()) {
      EXPECT_EQ(*background, color(0xEDECEB));
    }
  }
}

TEST(ClearlooksLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 33, 32 and 12 pixels and 78 x 26 times the font's size
  //   over 10 pt, rounded, and a pixel for the light below the switch; a text
  //   field has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = clearlookslook::create_clearlooks_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(33 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(33 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(32 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(12 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(78 * factor), std::round(26 * factor) + 1}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(ClearlooksLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = clearlookslook::create_clearlooks_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = clearlookslook::clearlooks_palette(false);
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
