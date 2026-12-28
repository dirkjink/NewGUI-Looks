// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmentalook/menta_look.hpp>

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
  const look::Palette palette = mentalook::menta_palette(false);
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
  draw(*mentalook::create_menta_look(), context, rect);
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
  return drawn(80, 34,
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

TEST(MentaLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_menta_look() twice in one registry, and
  // find() for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "menta", the name
  //   "Menta" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(mentalook::register_menta_look(registry).has_value());
  const auto again = mentalook::register_menta_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(mentalook::menta_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "menta");
  EXPECT_EQ(info.display_name, "Menta");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(MentaLookTest, SuppliesTheThemesColors) {
  // What is tested: menta_palette() without an accent and with Menta's own
  //   green, also asked for as a dark one, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu, link and tool
  //   tip colors; it is a light palette in every case; that green given as
  //   accent changes nothing; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors; the
  //   theme has no dark variant, and a mixture could not be read.
  const look::Palette palette = mentalook::menta_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xD4D4D4},
        Expected{.role = ColorRole::panel_text, .color = 0x2C2C2C},
        Expected{.role = ColorRole::list_background, .color = 0xF7F7F7},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0xACCD8A},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0x3E473E},
        Expected{.role = ColorRole::menu_background, .color = 0xEAEAEA},
        Expected{.role = ColorRole::link_text, .color = 0x61BF00},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xF5F5B5},
        Expected{.role = ColorRole::failure, .color = 0xCC0000}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }

  const look::Palette own = mentalook::menta_palette(false, color(0xACCD8A));
  const auto supplied =
      mentalook::create_menta_look()->colors(true, std::nullopt);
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

TEST(MentaLookTest, FollowsAnotherAccent) {
  // What is tested: menta_palette() with an orange accent, with a dark blue and
  //   with an invalid one.
  // Success criteria: progress bar and selections are the orange, the sign of
  //   the focus and links orange tones, the window stays gray; text on the blue
  //   is white; the invalid color (a NaN) gives the theme's own palette.
  // Why it matters: a green left over beside an orange selection would look
  //   broken, dark text on blue could not be read, a NaN would draw nothing.
  const gfx::Color orange = color(0xF37329);
  const look::Palette palette = mentalook::menta_palette(false, orange);
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::list_selected_background,
        ColorRole::menu_selected_background}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
  }
  for (const ColorRole role :
       {ColorRole::link_text, ColorRole::keyboard_navigation,
        ColorRole::control_mark}) {
    const gfx::Color tone = palette.get(role);
    EXPECT_GT(tone.r, tone.b) << static_cast<int>(role);
    EXPECT_LT(tone.r, orange.r) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xD4D4D4));
  EXPECT_EQ(mentalook::menta_palette(false, color(0x1C4A8C))
                .get(ColorRole::list_selected_item_text),
            color(0xFFFFFF));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(mentalook::menta_palette(false, broken).get(ColorRole::status_bar),
            color(0xACCD8A));
}

TEST(MentaLookTest, DrawsButtonsInTheThemesColors) {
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
       .line = 0xA8A8A8,
       .side = 0x989898,
       .first = 0xF6F6F6,
       .top = 0xF0F0F0,
       .bottom = 0xDFDFDF,
       .below = 0xC2C2C2},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xA8A8A8,
       .side = 0x989898,
       .first = 0xFFFFFF,
       .top = 0xFDFDFD,
       .bottom = 0xECECEC,
       .below = 0xC2C2C2},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .line = 0x878787,
       .side = 0x858585,
       .first = 0x959595,
       .top = 0xACACAC,
       .bottom = 0xBDBDBD,
       .below = 0xE7E7E7},
      {.name = "on",
       .flags = ControlState::activated,
       .line = 0x878787,
       .side = 0x858585,
       .first = 0x959595,
       .top = 0xACACAC,
       .bottom = 0xBDBDBD,
       .below = 0xE7E7E7},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xBDBDBD,
       .side = 0xB1B1B1,
       .first = 0xDEDEDE,
       .top = 0xCACACA,
       .bottom = 0xCACACA,
       .below = 0xC2C2C2},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .line = 0xA1A1A1,
       .side = 0xACACAC,
       .first = 0xBABABA,
       .top = 0xC1C1C1,
       .bottom = 0xC8C8C8,
       .below = 0xE7E7E7}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_TRUE(is_near(image.at(40, 0), rgb(0xD4D4D4)));
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(1, 17), rgb(check.side)));
    EXPECT_TRUE(is_near(image.at(40, 2), rgb(check.first)));
    EXPECT_TRUE(is_near(image.at(40, 4), rgb(check.top)));
    EXPECT_TRUE(is_near(image.at(40, 29), rgb(check.bottom)));
    EXPECT_TRUE(is_near(image.at(40, 33), rgb(check.below)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xD4D4D4)));
  }
}

TEST(MentaLookTest, RingsTheButtonWithTheFocus) {
  // What is tested: a button with the focus, the default button, and one with
  //   the focus that is disabled.
  // Success criteria: the light, the line and the darker line inside it that
  //   were measured, on all four sides; the surface stays; none on the
  //   disabled button.
  // Why it matters: it is the only sign of where the next key press goes.
  const test::Image rest = button({});
  for (const ControlState state :
       {ControlState::focused, ControlState::default_button}) {
    const test::Image image = button(state);
    EXPECT_TRUE(is_near(image.at(40, 0), rgb(0xC0D2CD), 3));
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(0x3AC5A0)));
    EXPECT_TRUE(is_near(image.at(40, 2), rgb(0x0A8752)));
    EXPECT_TRUE(is_near(image.at(1, 17), rgb(0x3AC5A0)));
    EXPECT_TRUE(is_near(image.at(2, 17), rgb(0x0A8752)));
    EXPECT_TRUE(is_near(image.at(77, 17), rgb(0x0A8752)));
    EXPECT_TRUE(is_near(image.at(40, 31), rgb(0x0A8752)));
    EXPECT_TRUE(is_near(image.at(40, 17), rest.at(40, 17), 0));
  }
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(is_near(button(disabled | ControlState::focused).at(40, 1),
                      button(disabled).at(40, 1), 0));
}

TEST(MentaLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: only the window's color at rest and disabled; under the
  //   mouse what a usual button shows at rest, else the same as that.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xD4D4D4);
  const ControlStateFlags flat = ControlState::flat;
  for (const ControlStateFlags flags : {flat, flat | ControlState::disabled}) {
    const test::Image hidden = button(flags);
    EXPECT_TRUE(is_near(hidden.at(1, 17), window));
    EXPECT_TRUE(is_near(hidden.at(40, 17), window));
    EXPECT_TRUE(is_near(hidden.at(40, 33), window));
  }
  EXPECT_TRUE(is_near(button(flat | ControlState::hover).at(40, 17),
                      button({}).at(40, 17), 0));
  for (const ControlState state :
       {ControlState::clicked, ControlState::activated}) {
    const test::Image shown = button(flat | state);
    EXPECT_TRUE(is_near(shown.at(40, 17), button(state).at(40, 17), 0));
    EXPECT_TRUE(is_near(shown.at(1, 17), rgb(0x858585)));
  }
}

TEST(MentaLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 12 x 12 with 5 pixels
  //   around them, off, on, mixed and disabled: the border above, at the side
  //   and below, the surface and the sign; the sign of the focus.
  // Success criteria: the measured colors; the surface does not change when the
  //   mark is on, the sign is green; disabled both are paler gray.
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
  EXPECT_TRUE(is_near(off.at(11, 5), rgb(0xCACACA)));
  EXPECT_TRUE(is_near(off.at(5, 11), rgb(0xA0A0A0)));
  EXPECT_TRUE(is_near(off.at(11, 16), rgb(0x979797)));
  EXPECT_TRUE(is_near(off.at(11, 11), rgb(0xC9C9C9), 3));
  EXPECT_TRUE(is_near(mark(true, {}).at(11, 11), rgb(0xC9C9C9), 3));
  EXPECT_TRUE(is_near(mark(false, disabled).at(5, 11), rgb(0xB0B0B0)));
  // the check mark's valley, the middle of the dot and of the bar
  const Rgba8 sign = rgb(0x6B8A4C);
  EXPECT_TRUE(is_near(mark(false, on).at(10, 12), sign, 12));
  EXPECT_TRUE(is_near(mark(false, on).at(14, 14), off.at(14, 14), 0));
  EXPECT_TRUE(is_near(mark(false, on | disabled).at(10, 12), rgb(0xA8A8A8), 6));
  EXPECT_TRUE(is_near(mark(true, on).at(11, 11), sign));
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(11, 11), sign));
  EXPECT_TRUE(is_near(mixed.at(11, 14), off.at(11, 14), 0));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::focused).at(3, 3), rgb(0xA2A2A2), 3));
}

TEST(MentaLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xD4D4D4)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(MentaLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 50 x 28, a row of pixels around it included,
  //   off, on and disabled.
  // Success criteria: off, the thumb is at the left of a gray track; on, at the
  //   right of the measured green; disabled, the track is pale also when it is
  //   on; a row of light lies below.
  // Why it matters: the thumb's side tells the state without color.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(50, 28,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(14, 14), rgb(0xE4E4E4), 3));
  EXPECT_TRUE(is_near(off.at(36, 14), rgb(0xC7C7C7), 3));
  EXPECT_TRUE(is_near(off.at(25, 27), rgb(0xE4E4E4)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(36, 14), rgb(0xDEE0DB)));
  EXPECT_TRUE(is_near(on.at(14, 14), rgb(0x5A7D60)));
  EXPECT_TRUE(is_near(on.at(25, 1), rgb(0x2E3F1C)));
  EXPECT_TRUE(is_near(on.at(25, 2), rgb(0x546C3C)));
  const test::Image disabled =
      toggle(ControlState::activated | ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(14, 14), rgb(0xCBCBCB)));
}

TEST(MentaLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 18 and a slider's bar of 100 x 9 at
  //   40 %, horizontal, and a vertical slider's bar.
  // Success criteria: the measured greens before the position, the gray trough
  //   after it; the vertical one fills from below; disabled the groove is
  //   pale.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(100, 18,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0xACCD8A), 40);
            });
  EXPECT_TRUE(is_near(progress.at(20, 0), rgb(0x8AAF63)));
  EXPECT_TRUE(is_near(progress.at(20, 1), rgb(0xB8D39C)));
  EXPECT_TRUE(is_near(progress.at(20, 2), rgb(0xAACB87), 3));
  EXPECT_TRUE(is_near(progress.at(20, 15), rgb(0xBDD8A1), 3));
  EXPECT_TRUE(is_near(progress.at(60, 0), rgb(0xAEAEAE)));
  EXPECT_TRUE(is_near(progress.at(60, 9), rgb(0xC4C4C4)));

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
  const Rgba8 filled = rgb(0xACCD8A);
  const Rgba8 empty = rgb(0xB0B0B0);
  const test::Image across =
      slider(layout::Orientation::horizontal, 100, 9, {});
  EXPECT_TRUE(is_near(across.at(30, 4), filled));
  EXPECT_TRUE(is_near(across.at(30, 2), rgb(0x909090)));
  EXPECT_TRUE(is_near(across.at(50, 3), rgb(0xBABABA)));
  EXPECT_TRUE(is_near(across.at(50, 4), empty));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0xA6A6A6)));
  const test::Image upright = slider(layout::Orientation::vertical, 9, 100, {});
  EXPECT_TRUE(is_near(upright.at(4, 70), filled));
  EXPECT_TRUE(is_near(upright.at(4, 50), empty));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 9, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 4), rgb(0xC8E1AD)));
  EXPECT_TRUE(is_near(disabled.at(50, 4), rgb(0xC2C2C2)));
}

TEST(MentaLookTest, DrawsTheThumbOfASlider) {
  // What is tested: a slider's thumb in its rectangle of 18 x 18, at rest and
  //   with the focus: its border and its surface above and below.
  // Success criteria: the measured dark grays, paler above; the border in the
  //   color of the focus.
  // Why it matters: the theme's sliders have a dark thumb, whose border is the
  //   only place to show the focus.
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(18, 18,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_thumb(context, rect, {}, flags,
                                          layout::Orientation::horizontal);
                 });
  };
  const test::Image rest = thumb({});
  EXPECT_TRUE(is_near(rest.at(9, 3), rgb(0xA0A0A0), 3));
  EXPECT_TRUE(is_near(rest.at(9, 14), rgb(0x818181), 3));
  // the round border's middle at the left; its edge pixel is a little paler
  constexpr int smooth = 24;
  EXPECT_TRUE(is_near(rest.at(0, 9), rgb(0x6E6E6E), smooth));
  EXPECT_TRUE(
      is_near(thumb(ControlState::focused).at(0, 9), rgb(0x18A569), smooth));
}

TEST(MentaLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: both begin after the bar's border; the selected one gets
  //   darker towards the page and ends in its color, the other one leaves the
  //   row beside the page free.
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
    EXPECT_TRUE(is_near(at_depth(active, 0), rgb(0xD4D4D4)));
    EXPECT_TRUE(is_near(at_depth(active, 1), rgb(0xFAFAFA)));
    EXPECT_TRUE(is_near(at_depth(active, 39), rgb(0xEAEAEA)));
    EXPECT_TRUE(is_near(at_depth(other, 1), rgb(0xBABABA)));
    EXPECT_TRUE(is_near(at_depth(other, 2), rgb(0xCCCCCC)));
    EXPECT_TRUE(is_near(at_depth(other, 20), rgb(0xD0D0D0)));
    EXPECT_TRUE(is_near(at_depth(other, 39), rgb(0xD4D4D4)));
  }
}

TEST(MentaLookTest, DrawsTheScrollBarWithItsButtons) {
  // What is tested: a vertical scroll bar of 14 x 100 with a thumb from 20 to
  //   60 and the button at its end, at rest, with that button pressed, and with
  //   nothing to scroll.
  // Success criteria: the measured trough and thumb, whose grays go from left
  //   to right, and the button with its arrow; a pressed button is darker; with
  //   nothing to scroll there is no thumb and the arrow is gray.
  // Why it matters: a trough alone would look like a thumb over the whole
  //   length.
  const auto bar = [](ControlStateFlags flags, bool down) {
    return drawn(
        14, 100,
        [flags, down](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
          const auto upright = layout::Orientation::vertical;
          look.draw_scroll_bar_border(context, rect, {}, flags, upright);
          gfx::Rect thumb{0, 20, 14, 60};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, upright,
                                     look::KnobStyle::none);
          look.draw_scroll_bar_button(context, {0, 82, 14, 100}, {}, {}, flags,
                                      look::ArrowDirection::down, upright,
                                      down);
        });
  };
  const test::Image rest = bar({}, false);
  EXPECT_TRUE(is_near(rest.at(1, 70), rgb(0xD1D1D1)));
  EXPECT_TRUE(is_near(rest.at(12, 70), rgb(0xDEDEDE)));
  EXPECT_TRUE(is_near(rest.at(0, 40), rgb(0x8A8A8A)));
  EXPECT_TRUE(is_near(rest.at(1, 40), rgb(0xC9C9C9)));
  EXPECT_TRUE(is_near(rest.at(12, 40), rgb(0xABABAB)));
  EXPECT_TRUE(is_near(rest.at(1, 82), rgb(0xC8C8C8)));
  EXPECT_TRUE(is_near(rest.at(1, 84), rgb(0xBFBFBF)));
  EXPECT_TRUE(is_near(rest.at(1, 98), rgb(0xD4D4D4)));
  EXPECT_TRUE(is_near(rest.at(7, 91), rgb(0x2C2C2C), 12));
  EXPECT_TRUE(is_near(bar({}, true).at(1, 84), rgb(0xACACAC)));
  const test::Image idle = bar(ControlState::disabled, false);
  EXPECT_TRUE(is_near(idle.at(7, 40), rgb(0xD4D4D4)));
  EXPECT_TRUE(is_near(idle.at(7, 91), rgb(0x7F7F7F), 12));
}

TEST(MentaLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of a menu bar of 60 x 27 and of an open
  //   title in it, and the color of its text.
  // Success criteria: The measured gradients, the title's darker; the usual
  //   dark text.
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
  EXPECT_TRUE(is_near(bar(false).at(30, 0), rgb(0xD4D4D4)));
  EXPECT_TRUE(is_near(bar(false).at(30, 26), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(bar(true).at(30, 13), rgb(0xC1C1C1)));
  EXPECT_TRUE(is_near(bar(true).at(30, 26), rgb(0xAEAEAE)));
  EXPECT_EQ(mentalook::create_menta_look()->menu_bar_item_text_color(
                mentalook::menta_palette(false)),
            color(0x2C2C2C));
}

TEST(MentaLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 70 with a selected item of 31, 7 below its
  //   top, and the mark of an item.
  // Success criteria: the measured colors of the menu, its border and the item,
  //   which fills the menu's width; the mark is a check mark without a box.
  // Why it matters: an item drawn over the border would open the menu's frame.
  const test::Image image = drawn(
      66, 70,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{1, 7, 65, 38};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {1, 40, 25, 66}, color(0x2C2C2C), {});
      });
  const Rgba8 menu = rgb(0xEAEAEA);
  EXPECT_TRUE(is_near(image.at(0, 15), rgb(0xAEAEAE)));
  EXPECT_TRUE(is_near(image.at(1, 7), rgb(0xACCD8A)));
  EXPECT_TRUE(is_near(image.at(33, 22), rgb(0x9FC27B)));
  EXPECT_TRUE(is_near(image.at(64, 37), rgb(0x92B76D)));
  EXPECT_TRUE(is_near(image.at(50, 60), menu));
  int dark_pixels = 0;
  for (std::int32_t y = 40; y < 66; y++) {
    for (std::int32_t x = 1; x < 25; x++) {
      dark_pixels += is_near(image.at(x, y), menu, 60) ? 0 : 1;
    }
  }
  EXPECT_GT(dark_pixels, 12);
  EXPECT_LT(dark_pixels, 70);
}

TEST(MentaLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 32 with the button for counting up in its
  //   end, 30 x 28, at rest, and pressed with the focus.
  // Success criteria: A button's surface with a line at its left; the field's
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
  EXPECT_TRUE(is_near(rest.at(90, 16), rgb(0xE7E7E7)));
  EXPECT_TRUE(is_near(rest.at(78, 15), rgb(0xCDCDCD)));
  const test::Image marked =
      field(ControlState::focused | ControlState::clicked, &sign);
  EXPECT_TRUE(is_near(marked.at(90, 16), rgb(0xB5B5B5)));
  EXPECT_TRUE(is_near(marked.at(40, 15), rgb(0xEFEFEF)));
  EXPECT_TRUE(is_near(marked.at(90, 1), rgb(0x18A569)));
  EXPECT_TRUE(is_near(marked.at(108, 16), rgb(0x18A569)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 28);
}

TEST(MentaLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xB5B5B5)));
  EXPECT_TRUE(is_near(pressed, middle(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, middle({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(middle(disabled | ControlState::activated), middle(disabled), 0));
}

TEST(MentaLookTest, FramesTextFields) {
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
                                 .line = 0x8C8C8C,
                                 .shade = 0xD1D1D1,
                                 .fill = 0xEFEFEF},
                                {.name = "hover",
                                 .flags = ControlState::hover,
                                 .line = 0x8C8C8C,
                                 .shade = 0xD1D1D1,
                                 .fill = 0xEFEFEF},
                                {.name = "focus",
                                 .flags = ControlState::focused,
                                 .line = 0x18A569,
                                 .shade = 0xD1D1D1,
                                 .fill = 0xEFEFEF},
                                {.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .line = 0xB3B3B3,
                                 .shade = 0xC8C8C8,
                                 .fill = 0xCACACA},
                                {.name = "invalid",
                                 .flags = ControlState::invalid,
                                 .line = 0xCC0000,
                                 .shade = 0xD1D1D1,
                                 .fill = 0xEFEFEF}};
  const auto look = mentalook::create_menta_look();
  const look::Palette palette = mentalook::menta_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 32,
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

TEST(MentaLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: No label is bold, all have the usual color; the look
  //   wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out on
  //   the desktop.
  const auto look = mentalook::create_menta_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(mentalook::menta_palette(false)),
            color(0x2C2C2C));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(MentaLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 26 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: the accent from edge to edge, which gets darker downwards
  //   in a plain list only, with the theme's dark green text; the pale green
  //   under the mouse; a sidebar has a gray of its own.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 26,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = mentalook::create_menta_look();
  const look::Palette palette = mentalook::menta_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0xACCD8A)));
    EXPECT_TRUE(
        is_near(image.at(99, 25),
                rgb(kind == look::ListKind::list ? 0x92B76D : 0xACCD8A)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 12), rgb(0xE0F0CF)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x3E473E));
    const bool sidebar = kind == look::ListKind::sidebar_list ||
                         kind == look::ListKind::sidebar_outline;
    const auto background = look->list_background(palette, kind);
    EXPECT_EQ(background.has_value(), sidebar);
    if (background.has_value()) {
      EXPECT_EQ(*background, color(0xDADADA));
    }
  }
}

TEST(MentaLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 34, 30 and 12 pixels and 48 x 26 times the font's size
  //   over 10 pt, rounded, and a pixel for the light around the switch; a text
  //   field has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = mentalook::create_menta_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(30 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(12 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(48 * factor) + 2, std::round(26 * factor) + 2}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 3);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(MentaLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = mentalook::create_menta_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = mentalook::menta_palette(false);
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
