// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libambiancelook/ambiance_look.hpp>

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
  const look::Palette palette = ambiancelook::ambiance_palette(false);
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
  draw(*ambiancelook::create_ambiance_look(), context, rect);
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
  return drawn(80, 31,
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

TEST(AmbianceLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_ambiance_look() twice in one registry, and
  // find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "ambiance", the name
  //   "Ambiance" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(ambiancelook::register_ambiance_look(registry).has_value());
  const auto again = ambiancelook::register_ambiance_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(ambiancelook::ambiance_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "ambiance");
  EXPECT_EQ(info.display_name, "Ambiance");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(AmbianceLookTest, SuppliesTheThemesColors) {
  // What is tested: ambiance_palette() without an accent and with Ambiance's
  // own
  //   green, also asked for as a dark one, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; it is a light palette in every case; that green given as
  //   accent changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors; the
  //   theme has no dark variant, and a mixture could not be read.
  const look::Palette palette = ambiancelook::ambiance_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xF2F1F0},
        Expected{.role = ColorRole::panel_text, .color = 0x4C4C4C},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0xF07746},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0x41403B},
        Expected{.role = ColorRole::menu_item_text, .color = 0xDFDBD2},
        Expected{.role = ColorRole::link_text, .color = 0x007AA6},
        Expected{.role = ColorRole::tool_tip_background, .color = 0x323232},
        Expected{.role = ColorRole::failure, .color = 0xDF382C}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }

  const look::Palette own =
      ambiancelook::ambiance_palette(false, color(0xF07746));
  const auto supplied =
      ambiancelook::create_ambiance_look()->colors(true, std::nullopt);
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

TEST(AmbianceLookTest, FollowsAnotherAccent) {
  // What is tested: ambiance_palette() with a green accent, with a yellow one
  //   and with an invalid one.
  // Success criteria: progress bar and selections are the green, scroll bar and
  //   the sign of the focus green tones, the window and links stay; text on the
  //   yellow is dark; the invalid color (a NaN) gives the theme's own palette.
  // Why it matters: an orange left over beside a green selection would look
  //   broken, white text on yellow could not be read, a NaN would draw nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette palette = ambiancelook::ambiance_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::list_selected_background,
        ColorRole::menu_selected_background}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  for (const ColorRole role :
       {ColorRole::scroll_bar_thumb, ColorRole::keyboard_navigation}) {
    const gfx::Color tone = palette.get(role);
    EXPECT_GT(tone.g, tone.r) << static_cast<int>(role);
    EXPECT_GT(tone.b, accent.b) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xF2F1F0));
  EXPECT_EQ(palette.get(ColorRole::link_text), color(0x007AA6));
  EXPECT_EQ(ambiancelook::ambiance_palette(false, color(0xF9C440))
                .get(ColorRole::list_selected_item_text),
            color(0x3C3C3C));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      ambiancelook::ambiance_palette(false, broken).get(ColorRole::status_bar),
      color(0xF07746));
}

TEST(AmbianceLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 34 in every state: the row above its
  //   border, the border at its top and side, the first row of its surface, the
  //   surface below it and at the bottom, and the row below the border.
  // Success criteria: the colors measured in the theme; the corner is the
  //   window's.
  // Why it matters: these are the most frequent control; the edge below it
  //   tells a raised button from a sunk one.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line = 0;
    std::uint32_t side = 0;
    std::uint32_t first = 0;
    std::uint32_t top = 0;
    std::uint32_t bottom = 0;
    std::uint32_t below = 0;
  };
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .line = 0xB9B9B9,
       .side = 0xB7B7B7,
       .first = 0xFFFFFF,
       .top = 0xFCFCFC,
       .bottom = 0xEFEDEC,
       .below = 0xEEEDEC},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xB9B9B9,
       .side = 0xA1A1A1,
       .first = 0xFFFFFF,
       .top = 0xFCFCFC,
       .bottom = 0xEFEDEC,
       .below = 0xEEEDEC},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .line = 0xB9B9B9,
       .side = 0xA1A1A1,
       .first = 0xE0E0E0,
       .top = 0xE2E2E2,
       .bottom = 0xF1F1F1,
       .below = 0xF7F6F6},
      {.name = "on",
       .flags = ControlState::activated,
       .line = 0x969696,
       .side = 0xA3A3A3,
       .first = 0xBFBFBF,
       .top = 0xD1D1D1,
       .bottom = 0xE0E0E0,
       .below = 0xF7F6F6},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xCACACA,
       .side = 0xCACACA,
       .first = 0xEFEEEE,
       .top = 0xEFEEEE,
       .bottom = 0xEFEEEE,
       .below = 0xEEEDEC},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .line = 0xC8C8C8,
       .side = 0xC8C8C8,
       .first = 0xE5E5E5,
       .top = 0xE6E6E6,
       .bottom = 0xF0F0F0,
       .below = 0xF7F6F6}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_TRUE(is_near(image.at(40, 0), rgb(0xF2F1F0)));
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(1, 15), rgb(check.side)));
    EXPECT_TRUE(is_near(image.at(40, 2), rgb(check.first)));
    EXPECT_TRUE(is_near(image.at(40, 4), rgb(check.top)));
    EXPECT_TRUE(is_near(image.at(40, 26), rgb(check.bottom)));
    EXPECT_TRUE(is_near(image.at(40, 30), rgb(check.below)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xF2F1F0)));
  }
}

TEST(AmbianceLookTest, OutlinesTheButtonWithTheFocus) {
  // What is tested: a button with the focus, the default button, and one with
  //   the focus that is disabled.
  // Success criteria: the measured pale orange border on all four sides; the
  //   surface stays; none on the disabled button.
  // Why it matters: it is the only sign of where the next key press goes.
  const test::Image rest = button({});
  for (const ControlState state :
       {ControlState::focused, ControlState::default_button}) {
    const test::Image image = button(state);
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(0xD59C85)));
    EXPECT_TRUE(is_near(image.at(1, 15), rgb(0xD59C85)));
    EXPECT_TRUE(is_near(image.at(78, 15), rgb(0xD59C85)));
    EXPECT_TRUE(is_near(image.at(40, 29), rgb(0xD59C85)));
    EXPECT_TRUE(is_near(image.at(40, 15), rest.at(40, 15), 0));
  }
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(is_near(button(disabled | ControlState::focused).at(40, 1),
                      button(disabled).at(40, 1), 0));
}

TEST(AmbianceLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: only the window's color at rest and disabled; under the
  //   mouse, pressed and on the same as a usual button.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xF2F1F0);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags : {flat, flat | ControlState::disabled}) {
    const test::Image hidden = button(flags);
    EXPECT_TRUE(is_near(hidden.at(1, 15), window));
    EXPECT_TRUE(is_near(hidden.at(40, 15), window));
    EXPECT_TRUE(is_near(hidden.at(40, 30), window));
  }
  EXPECT_TRUE(is_near(button(flat | ControlState::hover).at(40, 15),
                      button(ControlState::hover).at(40, 15), 0));
  for (const ControlState state :
       {ControlState::clicked, ControlState::activated}) {
    const test::Image shown = button(flat | state);
    EXPECT_TRUE(is_near(shown.at(40, 15), button(state).at(40, 15), 0));
    EXPECT_TRUE(
        is_near(shown.at(1, 15),
                rgb(state == ControlState::clicked ? 0xA1A1A1 : 0xA3A3A3)));
  }
}

TEST(AmbianceLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 12 x 12 with 5 pixels
  //   around them, off, on, mixed and disabled: the border above, at the side
  //   and below, the surface and the sign; the sign of the focus.
  // Success criteria: the measured colors: a pale box, an orange one with a
  //   white sign when the mark is on; disabled both are gray; the focus is a
  //   dotted orange line.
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
  EXPECT_TRUE(is_near(off.at(11, 5), rgb(0xB6B6B6)));
  EXPECT_TRUE(is_near(off.at(5, 11), rgb(0xC4C4C4)));
  EXPECT_TRUE(is_near(off.at(11, 16), rgb(0xC8C8C8)));
  EXPECT_TRUE(is_near(off.at(11, 11), rgb(0xF9F9F9), 3));
  EXPECT_TRUE(is_near(mark(true, {}).at(11, 11), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mark(false, disabled).at(5, 11), rgb(0xD7D7D7)));
  // beside the sign; the middle of the dot and of the bar
  const Rgba8 sign = rgb(0xFFFFFF);
  EXPECT_TRUE(is_near(mark(false, on).at(5, 11), rgb(0xB55632)));
  EXPECT_TRUE(is_near(mark(false, on).at(7, 7), rgb(0xC3572C), 4));
  EXPECT_TRUE(is_near(mark(false, on).at(14, 14), rgb(0xD5714A), 4));
  EXPECT_TRUE(is_near(mark(true, on).at(11, 11), sign));
  EXPECT_TRUE(is_near(mark(true, on | disabled).at(11, 11), rgb(0xAAAAAA)));
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(11, 11), sign));
  EXPECT_TRUE(is_near(mixed.at(11, 14), rgb(0xD5714A), 4));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::focused).at(3, 3), rgb(0xF07746)));
}

TEST(AmbianceLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xF2F1F0)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(AmbianceLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 82 x 26, a row of pixels around it included,
  //   off, on and disabled.
  // Success criteria: off, the thumb is at the left of a gray track with a
  //   circle; on, at the right of the measured orange with a white line;
  //   disabled, the track is pale also when it is on.
  // Why it matters: the thumb's side and the sign tell the state without color.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(82, 26,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(20, 13), rgb(0xF5F4F3), 3));
  EXPECT_TRUE(is_near(off.at(48, 13), rgb(0xDADADA), 3));
  EXPECT_TRUE(is_near(off.at(60, 13), rgb(0xDADADA), 3));
  EXPECT_TRUE(is_near(off.at(56, 13), rgb(0x4C4C4C)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(60, 13), rgb(0xF5F4F3), 3));
  EXPECT_TRUE(is_near(on.at(10, 13), rgb(0xEB703E)));
  EXPECT_TRUE(is_near(on.at(21, 13), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(on.at(20, 1), rgb(0x873A20)));
  EXPECT_TRUE(is_near(on.at(60, 1), rgb(0x7E3A22)));
  const test::Image disabled =
      toggle(ControlState::activated | ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(10, 13), rgb(0xE8E7E6)));
}

TEST(AmbianceLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 8 and a slider's bar of 100 x 8 at
  //   40 %, horizontal, and a vertical slider's bar.
  // Success criteria: the measured oranges before the position, the gray trough
  //   after it; the vertical one fills from below; disabled the filled part is
  //   gray.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(100, 8,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0xF07746), 40);
            });
  EXPECT_TRUE(is_near(progress.at(20, 0), rgb(0xC25529)));
  EXPECT_TRUE(is_near(progress.at(20, 1), rgb(0xF37E4E)));
  EXPECT_TRUE(is_near(progress.at(20, 6), rgb(0xE96D3B)));
  EXPECT_TRUE(is_near(progress.at(60, 0), rgb(0xBDBDBD)));
  EXPECT_TRUE(is_near(progress.at(60, 4), rgb(0xDBDBDB)));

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
  const Rgba8 filled = rgb(0xDF784E);
  const Rgba8 empty = rgb(0xDDDDDD);
  const test::Image across =
      slider(layout::Orientation::horizontal, 100, 8, {});
  EXPECT_TRUE(is_near(across.at(30, 2), rgb(0xA6A6A6)));
  EXPECT_TRUE(is_near(across.at(30, 3), filled));
  EXPECT_TRUE(is_near(across.at(30, 5), filled));
  EXPECT_TRUE(is_near(across.at(50, 2), rgb(0x9E9E9E)));
  EXPECT_TRUE(is_near(across.at(50, 4), empty));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0xC8C8C8)));
  const test::Image upright = slider(layout::Orientation::vertical, 8, 100, {});
  EXPECT_TRUE(is_near(upright.at(4, 70), filled));
  EXPECT_TRUE(is_near(upright.at(4, 50), empty));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 8, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 4), rgb(0xB0B0B0)));
  EXPECT_TRUE(is_near(disabled.at(50, 4), empty));
}

TEST(AmbianceLookTest, PointsTheThumbOfASlider) {
  // What is tested: a slider's thumb in its rectangle of 12 x 16, horizontal,
  //   and of 16 x 12, vertical; its border at rest and with the focus.
  // Success criteria: it is as wide as its rectangle at the shoulders and has a
  //   tip in the middle, below or at the right; the measured colors.
  // Why it matters: the tip shows the value at the marks of the scale.
  const auto thumb = [](layout::Orientation orientation,
                        ControlStateFlags flags) {
    const bool horizontal = orientation == layout::Orientation::horizontal;
    return drawn(horizontal ? 12 : 16, horizontal ? 16 : 12,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          orientation);
                 });
  };
  const Rgba8 window = rgb(0xF2F1F0);
  const Rgba8 line = rgb(0x9D9D9D);
  const test::Image down = thumb(layout::Orientation::horizontal, {});
  EXPECT_TRUE(is_near(down.at(0, 5), line));
  EXPECT_TRUE(is_near(down.at(11, 5), line));
  EXPECT_TRUE(is_near(down.at(6, 2), rgb(0xF9F9F9)));
  EXPECT_TRUE(is_near(down.at(0, 15), window));
  EXPECT_TRUE(is_near(down.at(11, 15), window));
  EXPECT_FALSE(is_near(down.at(6, 15), window, 12));
  const test::Image right = thumb(layout::Orientation::vertical, {});
  EXPECT_TRUE(is_near(right.at(5, 0), line));
  EXPECT_TRUE(is_near(right.at(15, 0), window));
  EXPECT_FALSE(is_near(right.at(15, 6), window, 12));
  EXPECT_TRUE(is_near(
      thumb(layout::Orientation::horizontal, ControlState::focused).at(0, 5),
      rgb(0xCA704B)));
}

TEST(AmbianceLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: the selected one has a border at the bar's outer edge and
  //   turns into the page's color towards the page; the other one is only a
  //   line at its end, which gets darker; both leave the row beside the page
  //   free.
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
    const Rgba8 window = rgb(0xF2F1F0);
    const test::Image active = tab(true, {});
    EXPECT_TRUE(is_near(at_depth(active, 0, 20), rgb(0xCAC8C5)));
    EXPECT_TRUE(is_near(at_depth(active, 1, 20), rgb(0xFEFEFE)));
    EXPECT_TRUE(is_near(at_depth(active, 37, 20), window));
    EXPECT_TRUE(is_near(at_depth(active, 38, 0), rgb(0xCAC8C5)));
    EXPECT_TRUE(is_near(at_depth(active, 39, 0), window));
    const test::Image other = tab(false, ControlState::hover);
    EXPECT_TRUE(is_near(at_depth(other, 20, 20), window));
    EXPECT_TRUE(is_near(at_depth(other, 0, 39), window));
    EXPECT_TRUE(is_near(at_depth(other, 38, 39), rgb(0xDDDAD8)));
    EXPECT_TRUE(is_near(at_depth(other, 39, 39), window));
  }
}

TEST(AmbianceLookTest, WidensTheScrollBarUnderTheMouse) {
  // What is tested: a vertical scroll bar of 12 x 100 with a thumb from 20 to
  //   60 at rest, under the mouse, pressed, and with nothing to scroll.
  // Success criteria: the thumb is 5 wide at the right, 10 wide under the
  //   mouse and pressed, then in the accent; none with nothing to scroll. The
  //   bar has no buttons.
  // Why it matters: a thumb that stays narrow is hard to hit; one over a bar
  //   that does nothing would mislead.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(12, 100,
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
  const Rgba8 window = rgb(0xF2F1F0);
  const Rgba8 thumb = rgb(0xF08F68);
  const test::Image rest = bar({});
  EXPECT_TRUE(is_near(rest.at(6, 40), window));
  EXPECT_TRUE(is_near(rest.at(7, 40), thumb));
  EXPECT_TRUE(is_near(rest.at(11, 40), thumb));
  EXPECT_TRUE(is_near(rest.at(11, 70), window));
  const test::Image hovered = bar(ControlState::hover);
  EXPECT_TRUE(is_near(hovered.at(1, 40), window));
  EXPECT_TRUE(is_near(hovered.at(2, 40), thumb));
  EXPECT_TRUE(is_near(bar(ControlState::clicked).at(2, 40), rgb(0xF07746)));
  EXPECT_TRUE(is_near(bar(ControlState::disabled).at(11, 40), window));
  EXPECT_FALSE(ambiancelook::create_ambiance_look()->has_scroll_bar_arrows());
}

TEST(AmbianceLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of a menu bar of 60 x 27 and of an open
  //   title in it, and the color of its text.
  // Success criteria: The measured dark colors, the title's lighter with a line
  //   around it; the light text.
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
  EXPECT_TRUE(is_near(bar(false).at(30, 0), rgb(0x3E3D39)));
  EXPECT_TRUE(is_near(bar(false).at(30, 26), rgb(0x3E3D39)));
  EXPECT_TRUE(is_near(bar(true).at(30, 0), rgb(0x2E2E2C)));
  EXPECT_TRUE(is_near(bar(true).at(30, 1), rgb(0x706C5F)));
  EXPECT_TRUE(is_near(bar(true).at(30, 13), rgb(0x4B4A43)));
  EXPECT_TRUE(is_near(bar(true).at(0, 13), rgb(0x2E2E2C)));
  EXPECT_EQ(ambiancelook::create_ambiance_look()->menu_bar_item_text_color(
                ambiancelook::ambiance_palette(false)),
            color(0xDFDBD2));
}

TEST(AmbianceLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 70 with a selected item of 25, 7 below its
  //   top, the mark of an item, and the arrow of one with a submenu.
  // Success criteria: the measured colors of the menu, its two lines and the
  //   item, which fills the menu's width; the mark is a check mark without a
  //   box; mark and arrow have the light color of the text.
  // Why it matters: the menu is dark in a light theme: a sign in the color of
  //   the other controls could not be seen.
  const gfx::Color text = color(0xDFDBD2);
  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image image =
      drawn(66, 70,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{1, 7, 65, 32};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {1, 40, 21, 65}, text, {});
              gfx::Rect arrow{48, 40, 60, 65};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, menu_tint);
            });
  const Rgba8 menu = rgb(0x41403B);
  EXPECT_TRUE(is_near(image.at(0, 35), rgb(0x2F2F2C)));
  EXPECT_TRUE(is_near(image.at(1, 35), rgb(0x474640)));
  EXPECT_TRUE(is_near(image.at(1, 20), rgb(0xAD512C)));
  EXPECT_TRUE(is_near(image.at(33, 7), rgb(0xAD512C)));
  EXPECT_TRUE(is_near(image.at(33, 8), rgb(0xF9875A)));
  EXPECT_TRUE(is_near(image.at(33, 30), rgb(0xE66A37)));
  EXPECT_TRUE(is_near(image.at(40, 60), menu));
  EXPECT_TRUE(is_near(image.at(54, 52), pixel(text), 6));
  int light_pixels = 0;
  for (std::int32_t y = 40; y < 65; y++) {
    for (std::int32_t x = 2; x < 21; x++) {
      light_pixels += is_near(image.at(x, y), menu, 60) ? 0 : 1;
    }
  }
  EXPECT_GT(light_pixels, 10);
  EXPECT_LT(light_pixels, 60);
}

TEST(AmbianceLookTest, DropDownsAreDarkLikeTheirMenus) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 31, at rest,
  //   under the mouse, pressed and disabled: the brightness of its surface, and
  //   the color its arrow has.
  // Success criteria: the dark colors of an open title in a menu bar, lighter
  //   under the mouse, darker pressed; the arrow has the light text's color.
  // Why it matters: NewGUI writes the chosen entry in the color of a menu's
  //   items, which is light here; on the theme's pale button it could not be
  //   read.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 31,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   rect = rect.inset_by_copy(1, 1);
                   look.draw_menu_field_background(context, rect, base, true,
                                                   flags);
                 });
  };
  const test::Image rest = field({});
  EXPECT_TRUE(is_near(rest.at(1, 15), rgb(0x2E2E2C)));
  EXPECT_TRUE(is_near(rest.at(30, 15), rgb(0x4B4A43), 3));
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto arrow = static_cast<std::int32_t>(78 - std::round(13 * factor));
  EXPECT_TRUE(is_near(rest.at(arrow, 15), rgb(0xDFDBD2), 6));
  EXPECT_GT(field(ControlState::hover).at(30, 15).r, rest.at(30, 15).r);
  EXPECT_LT(field(ControlState::clicked).at(30, 15).r, rest.at(30, 15).r);
  EXPECT_FALSE(
      is_near(field(ControlState::disabled).at(arrow, 15), rgb(0xDFDBD2), 40));
}

TEST(AmbianceLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 32 with the button for counting up in its
  //   end, 30 x 28, at rest, and pressed with the focus.
  // Success criteria: The window's color with a line at its left; the field's
  //   border in the color of the focus stays around it. The sign's area is a
  //   square in the middle.
  // Why it matters: The theme has one frame around text and buttons; the
  //   button is drawn over a part of the field.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(110, 32,
                 [flags, sign](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                   gfx::Rect button{78, 2, 108, 30};
                   look.draw_spinner_button(context, button, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   *sign = button;
                 });
  };
  gfx::Rect sign{};
  const test::Image rest = field({}, &sign);
  EXPECT_TRUE(is_near(rest.at(90, 16), rgb(0xF2F1F0)));
  EXPECT_TRUE(is_near(rest.at(78, 15), rgb(0xD8D6D4)));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(90, 16), rgb(0xE9E9E9)));
  EXPECT_TRUE(is_near(marked.at(40, 15), rgb(0xFAFAFA)));
  EXPECT_TRUE(is_near(marked.at(90, 1), rgb(0xE49F84)));
  EXPECT_TRUE(is_near(marked.at(108, 16), rgb(0xE49F84)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 28);
}

TEST(AmbianceLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xE9E9E9)));
  EXPECT_TRUE(is_near(pressed, middle(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, middle({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(middle(disabled | ControlState::activated), middle(disabled), 0));
}

TEST(AmbianceLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 32 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid.
  // Success criteria: The measured colors of border, inner shade, surface and
  //   the row below; the background of the text is the surface's; an invalid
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
                                 .line = 0xAFAFAF,
                                 .shade = 0xF2F2F2,
                                 .fill = 0xFAFAFA},
                                {.name = "hover",
                                 .flags = ControlState::hover,
                                 .line = 0xAFAFAF,
                                 .shade = 0xF2F2F2,
                                 .fill = 0xFAFAFA},
                                {.name = "focus",
                                 .flags = ControlState::focused,
                                 .line = 0xE49F84,
                                 .shade = 0xF2F2F2,
                                 .fill = 0xFAFAFA},
                                {.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .line = 0xCFCFCF,
                                 .shade = 0xF0F0F0,
                                 .fill = 0xF4F4F4},
                                {.name = "invalid",
                                 .flags = ControlState::invalid,
                                 .line = 0xDF382C,
                                 .shade = 0xF2F2F2,
                                 .fill = 0xFAFAFA}};
  const auto look = ambiancelook::create_ambiance_look();
  const look::Palette palette = ambiancelook::ambiance_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 31,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(1, 16), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(2, 16), rgb(check.shade)));
    EXPECT_TRUE(is_near(image.at(50, 16), rgb(check.fill)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.fill)));
  }
}

TEST(AmbianceLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: No label is bold, all have the usual color; the look
  //   wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = ambiancelook::create_ambiance_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(
      look->column_title_text_color(ambiancelook::ambiance_palette(false)),
      color(0x4C4C4C));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(AmbianceLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 26 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: the accent from edge to edge with white text; nothing
  //   under the mouse, as in the theme; a sidebar has the window's color.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 26,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = ambiancelook::create_ambiance_look();
  const look::Palette palette = ambiancelook::ambiance_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xF07746)));
    EXPECT_TRUE(is_near(image.at(99, 25), rgb(0xF07746)));
    EXPECT_TRUE(is_near(row(kind, ControlState::hover).at(50, 12),
                        row(kind, {}).at(50, 12), 0));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    const bool sidebar = kind == look::ListKind::sidebar_list ||
                         kind == look::ListKind::sidebar_outline;
    const auto background = look->list_background(palette, kind);
    EXPECT_EQ(background.has_value(), sidebar);
    if (background.has_value()) {
      EXPECT_EQ(*background, color(0xF2F1F0));
    }
  }
}

TEST(AmbianceLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 31, 30 and 12 pixels and 80 x 24 times the font's size
  //   over 10 pt, rounded, and a pixel for the light around the switch; a text
  //   field has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = ambiancelook::create_ambiance_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(30 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(12 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(80 * factor) + 2, std::round(24 * factor) + 2}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 3);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(AmbianceLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = ambiancelook::create_ambiance_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = ambiancelook::ambiance_palette(false);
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
