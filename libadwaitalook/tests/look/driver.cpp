// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libadwaitalook/adwaita_look.hpp>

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
  const look::Palette palette = adwaitalook::adwaita_palette(dark);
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
  draw(*adwaitalook::create_adwaita_look(), context, rect);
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
  return drawn(dark, 80, 34,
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

TEST(AdwaitaLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_adwaita_look() twice in one registry, and find()
  // for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "adwaita", the name
  //   "Adwaita" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(adwaitalook::register_adwaita_look(registry).has_value());
  const auto again = adwaitalook::register_adwaita_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(adwaitalook::adwaita_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "adwaita");
  EXPECT_EQ(info.display_name, "Adwaita");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(AdwaitaLookTest, SuppliesTheThemesColors) {
  // What is tested: adwaita_palette() light and dark, without an accent and
  // with
  //   Adwaita's own blue, and ControlLook::colors().
  // Success criteria: the measured window, text and selection colors; dark is
  //   recognized as dark; the blue given as accent changes nothing; the look
  //   supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = adwaitalook::adwaita_palette(false);
  const look::Palette dark = adwaitalook::adwaita_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  EXPECT_EQ(light.get(ColorRole::panel_background), color(0xFAFAFB));
  EXPECT_EQ(dark.get(ColorRole::panel_background), color(0x222226));
  EXPECT_EQ(light.get(ColorRole::panel_text), color(0x323236));
  EXPECT_EQ(dark.get(ColorRole::panel_text), color(0xFFFFFF));
  EXPECT_EQ(light.get(ColorRole::control_highlight), color(0x3584E4));
  EXPECT_TRUE(is_near(pixel(light.get(ColorRole::list_selected_background)),
                      rgb(0xCCE0F8)));
  EXPECT_TRUE(is_near(pixel(dark.get(ColorRole::list_selected_background)),
                      rgb(0x233751)));
  EXPECT_TRUE(
      is_near(pixel(light.get(ColorRole::link_visited)), rgb(0x03519F), 4));

  for (const bool is_dark : {false, true}) {
    const look::Palette own =
        adwaitalook::adwaita_palette(is_dark, color(0x3584E4));
    const look::Palette none = adwaitalook::adwaita_palette(is_dark);
    const auto supplied =
        adwaitalook::create_adwaita_look()->colors(is_dark, std::nullopt);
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

TEST(AdwaitaLookTest, FollowsAnotherAccent) {
  // What is tested: adwaita_palette() with an orange accent and with an invalid
  //   one.
  // Success criteria: the marks and the progress bar are the orange, selection,
  //   focus and links are orange tones, the window stays gray; the invalid
  //   color (a NaN) gives the theme's own palette.
  // Why it matters: GNOME offers nine accents; a blue left over beside an
  //   orange selection would look broken, a NaN would draw nothing.
  const gfx::Color orange = color(0xED5B00);
  const look::Palette palette = adwaitalook::adwaita_palette(false, orange);
  EXPECT_EQ(palette.get(ColorRole::control_mark), orange);
  EXPECT_EQ(palette.get(ColorRole::status_bar), orange);
  for (const ColorRole role :
       {ColorRole::list_selected_background, ColorRole::keyboard_navigation,
        ColorRole::link_text, ColorRole::link_hover, ColorRole::link_visited}) {
    const gfx::Color tone = palette.get(role);
    EXPECT_GT(tone.r, tone.b) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xFAFAFB));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(adwaitalook::adwaita_palette(false, broken)
                .get(ColorRole::control_highlight),
            color(0x3584E4));
}

TEST(AdwaitaLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 34 at rest, under the mouse, pressed,
  //   disabled and as default button, light and dark, at the middle of its left
  //   side and in its middle; a button and a default button with the focus.
  // Success criteria: the colors measured in the theme, the same up to the
  //   edge; the corner pixel is the window's; the focus ring is two pixels
  //   wide, inside a button's edge. Around the default button it lies in the
  //   room the look asks for, with a gap of one to the accent.
  // Why it matters: these are the most frequent control and the states users
  //   tell apart by color alone.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t light;
    std::uint32_t dark;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .light = 0xE6E6E7, .dark = 0x38383B},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = 0xDDDDDD,
       .dark = 0x434346},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = 0xBEBEC0,
       .dark = 0x646467},
      {.name = "on, under the mouse",
       .flags = ControlState::activated | ControlState::hover,
       .light = 0xB4B4B6,
       .dark = 0x6F6F72},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = 0xF0F0F1,
       .dark = 0x2D2D31},
      {.name = "default",
       .flags = ControlState::default_button,
       .light = 0x3584E4,
       .dark = 0x3584E4},
      {.name = "default, under the mouse",
       .flags = ControlState::default_button | ControlState::hover,
       .light = 0x4990E7,
       .dark = 0x4990E7},
      {.name = "default, pressed",
       .flags = ControlState::default_button | ControlState::clicked,
       .light = 0x2A6AB7,
       .dark = 0x2A6AB7},
      {.name = "default, disabled",
       .flags = ControlState::default_button | ControlState::disabled,
       .light = 0x98BFEF,
       .dark = 0x2C5385},
  };
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image light = button(false, check.flags);
    EXPECT_TRUE(is_near(light.at(0, 17), rgb(check.light)));
    EXPECT_TRUE(is_near(light.at(40, 17), rgb(check.light)));
    EXPECT_TRUE(is_near(light.at(0, 0), rgb(0xFAFAFB)));
    const test::Image dark = button(true, check.flags);
    EXPECT_TRUE(is_near(dark.at(0, 17), rgb(check.dark)));
    EXPECT_TRUE(is_near(dark.at(40, 17), rgb(check.dark)));
  }

  const test::Image focused = button(false, ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(0, 17), rgb(0x75A3D2)));
  EXPECT_TRUE(is_near(focused.at(1, 17), rgb(0x75A3D2)));
  EXPECT_TRUE(is_near(focused.at(2, 17), rgb(0xE6E6E7)));

  const auto look = adwaitalook::create_adwaita_look();
  const text::TextSystem& text = text::TextSystem::get_default();
  EXPECT_EQ(look->button_focus_insets(text, {}), look::Insets{});
  const look::Insets room =
      look->button_focus_insets(text, ControlState::default_button);
  EXPECT_EQ(room, (look::Insets{.left = 3, .top = 3, .right = 3, .bottom = 3}));
  const test::Image standard =
      drawn(false, 86, 40,
            [&room](const look::ControlLook& given, look::DrawContext& context,
                    gfx::Rect& rect) {
              const gfx::Rect all = rect;
              const gfx::Color base{};
              gfx::Rect inside{room.left, room.top, rect.x1 - room.right,
                               rect.y1 - room.bottom};
              given.draw_button_frame(context, inside, base, base,
                                      ControlState::default_button);
              given.draw_button_background(context, inside, base,
                                           ControlState::default_button);
              given.draw_button_focus_ring(
                  context, all, base,
                  ControlState::focused | ControlState::default_button);
            });
  EXPECT_TRUE(is_near(standard.at(0, 20), rgb(0x7FADDC)));
  EXPECT_TRUE(is_near(standard.at(1, 20), rgb(0x7FADDC)));
  EXPECT_TRUE(is_near(standard.at(2, 20), rgb(0xFAFAFB)));
  EXPECT_TRUE(is_near(standard.at(3, 20), rgb(0x3584E4)));
}

TEST(AdwaitaLookTest, FlatButtonsShowOnlyUnderTheMouse) {
  // What is tested: a flat button at rest, under the mouse, and disabled under
  //   the mouse.
  // Success criteria: at rest and disabled only the window's color, under the
  //   mouse #ECECED up to its edge.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const ControlStateFlags hover = ControlState::flat | ControlState::hover;
  EXPECT_TRUE(
      is_near(button(false, ControlState::flat).at(40, 17), rgb(0xFAFAFB)));
  EXPECT_TRUE(is_near(button(false, hover | ControlState::disabled).at(40, 17),
                      rgb(0xFAFAFB)));
  const test::Image shown = button(false, hover);
  EXPECT_TRUE(is_near(shown.at(0, 17), rgb(0xECECED)));
  EXPECT_TRUE(is_near(shown.at(40, 17), rgb(0xECECED)));
}

TEST(AdwaitaLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 20 x 20, off, pressed,
  // on,
  //   mixed and disabled: a pixel of the ring or surface and one of the mark.
  // Success criteria: off a gray ring two pixels wide around the window's
  // color,
  //   pressed all gray, on the accent with a white mark, disabled the accent at
  //   half its strength.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(false, 20, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   if (radio) {
                     look.draw_radio_button(context, rect, {}, flags);
                   } else {
                     look.draw_check_box(context, rect, {}, flags);
                   }
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    const test::Image off = mark(radio, {});
    EXPECT_TRUE(is_near(off.at(10, 1), rgb(0xDDDDDD), 3));
    EXPECT_TRUE(is_near(off.at(10, 3), rgb(0xFAFAFB)));
    EXPECT_TRUE(is_near(off.at(10, 10), rgb(0xFAFAFB)));
    EXPECT_TRUE(
        is_near(mark(radio, ControlState::clicked).at(10, 10), rgb(0xC8C8CA)));
    EXPECT_TRUE(is_near(mark(radio, on).at(10, 2), rgb(0x3584E4)));
    EXPECT_TRUE(is_near(mark(radio, on | ControlState::disabled).at(10, 2),
                        rgb(0x98BFEF)));
  }
  EXPECT_TRUE(is_near(mark(true, on).at(10, 10), rgb(0xFFFFFF)));
  // the check mark's valley
  EXPECT_GT(mark(false, on).at(8, 13).r, 200);
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(10, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mixed.at(10, 5), rgb(0x3584E4)));
}

TEST(AdwaitaLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xFAFAFB)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(AdwaitaLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 52 x 32, off, on and with the focus.
  // Success criteria: off, the knob is at the left on gray, on, at the right on
  //   the accent; the track leaves three pixels around it, which are the
  //   window's until the focus ring takes the outer two.
  // Why it matters: the knob's side is what tells the state without color; a
  //   ring drawn outside the control would be cut off.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(false, 52, 32,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(16, 16), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(off.at(40, 16), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(off.at(1, 16), rgb(0xFAFAFB)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(12, 16), rgb(0x3584E4)));
  EXPECT_TRUE(is_near(on.at(36, 16), rgb(0xFFFFFF)));
  const test::Image focused =
      toggle(ControlState::activated | ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(1, 16), rgb(0x7FADDC), 4));
  EXPECT_TRUE(is_near(focused.at(2, 16), rgb(0xFAFAFB), 6));
}

TEST(AdwaitaLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: the accent before the position and the trough after it,
  //   in the middle 8 and 4 pixels only; the vertical one fills from below; a
  //   disabled slider shows the accent at half its strength.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x3584E4), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 5), rgb(0x3584E4)));
  EXPECT_TRUE(is_near(progress.at(50, 5), rgb(0xDDDDDD)));
  EXPECT_TRUE(is_near(progress.at(30, 0), rgb(0xFAFAFB)));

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
  EXPECT_TRUE(is_near(across.at(30, 5), rgb(0x3584E4)));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0xDDDDDD)));
  const test::Image upright =
      slider(layout::Orientation::vertical, 10, 100, {});
  EXPECT_TRUE(is_near(upright.at(5, 70), rgb(0x3584E4)));
  EXPECT_TRUE(is_near(upright.at(5, 50), rgb(0xDDDDDD)));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 10, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 5), rgb(0x98BFEF)));
}

TEST(AdwaitaLookTest, UnderlinesTheSelectedTab) {
  // What is tested: the selected tab at each side of a tab view.
  // Success criteria: four pixels of the accent at the side of the page, none
  //   at the opposite side.
  // Why it matters: the line is the only sign of the selected tab, and tabs
  //   can be at any side of their page.
  struct Case {
    look::Border side;
    std::int32_t x;
    std::int32_t y;
  };
  for (const Case& check :
       {Case{.side = look::Border::top, .x = 20, .y = 37},
        Case{.side = look::Border::bottom, .x = 20, .y = 2},
        Case{.side = look::Border::left, .x = 37, .y = 20},
        Case{.side = look::Border::right, .x = 2, .y = 20}}) {
    SCOPED_TRACE(static_cast<int>(check.side));
    const test::Image tab =
        drawn(false, 40, 40,
              [&check](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                look.draw_active_tab(context, rect, {}, {}, look::all_borders,
                                     check.side);
              });
    EXPECT_TRUE(is_near(tab.at(check.x, check.y), rgb(0x3584E4)));
    EXPECT_TRUE(is_near(tab.at(39 - check.x, 39 - check.y), rgb(0xFAFAFB)));
    EXPECT_TRUE(is_near(tab.at(20, 20), rgb(0xFAFAFB)));
  }
}

TEST(AdwaitaLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 26 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: A gray surface with round corners; the text has the
  //   window's color.
  // Why it matters: The theme shows the open title as a flat button; it is the
  //   only sign of which title the open menu belongs to.
  for (const bool dark : {false, true}) {
    // Given
    const look::Palette palette = adwaitalook::adwaita_palette(dark);
    const Rgba8 window = rgb(dark ? 0x222226 : 0xFAFAFB);

    // When
    const test::Image image =
        drawn(dark, 60, 26,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });

    // Then
    EXPECT_TRUE(is_near(image.at(30, 25), rgb(dark ? 0x38383B : 0xE6E6E7)));
    EXPECT_TRUE(is_near(image.at(0, 0), window));
    EXPECT_EQ(
        adwaitalook::create_adwaita_look()->menu_bar_item_text_color(palette),
        palette.get(ColorRole::panel_text));
  }
}

TEST(AdwaitaLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 34 with the button for counting up in its
  //   end, 32 x 32, at rest, under the mouse and with the focus.
  // Success criteria: At rest the button shows the field, #E6E6E7, behind a
  //   line of #D4D4D5; under the mouse it is #D9D9DA; with the focus as well,
  //   the ring is 2 wide on the button as beside it. The sign's area is 16 x
  //   16 in the middle.
  // Why it matters: The theme has one frame and one focus ring around text
  //   and buttons; the button is drawn over a part of the ring.
  const auto field = [](ControlStateFlags flags, gfx::Rect* sign) {
    return drawn(
        false, 110, 34,
        [flags, sign](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
          look.draw_text_control_border(
              context, rect, context.palette.get(ColorRole::panel_background),
              flags & ~ControlStateFlags(ControlState::hover));
          gfx::Rect button{77, 1, 109, 33};
          look.draw_spinner_button(
              context, button, {}, flags,
              look::Border::top | look::Border::bottom | look::Border::right);
          *sign = button;
        });
  };
  gfx::Rect sign{};

  // When
  const test::Image rest = field({}, &sign);
  const test::Image hover = field(ControlState::hover, &sign);
  const test::Image focus =
      field(ControlState::focused | ControlState::hover, &sign);

  // Then
  EXPECT_TRUE(is_near(rest.at(90, 5), rgb(0xE6E6E7)));
  EXPECT_TRUE(is_near(rest.at(77, 17), rgb(0xD4D4D5)));
  EXPECT_TRUE(is_near(hover.at(90, 5), rgb(0xD9D9DA)));
  EXPECT_TRUE(is_near(hover.at(40, 5), rgb(0xE6E6E7)));
  EXPECT_TRUE(is_near(focus.at(40, 1), rgb(0x75A3D2)));
  EXPECT_TRUE(is_near(focus.at(90, 1), focus.at(40, 1)));
  EXPECT_TRUE(is_near(focus.at(90, 2), rgb(0xD9D9DA)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 32);
}

TEST(AdwaitaLookTest, TextFieldsAreATintWithoutABorder) {
  // What is tested: The frame of a text field of 100 x 34 and the background
  //   the look names for its text: at rest, with the focus, disabled and
  //   invalid, light and dark.
  // Success criteria: The colors measured in the theme, the same at the edge
  //   as in the background of the text; the focus ring is two pixels wide.
  // Why it matters: The text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t light;
    std::uint32_t dark;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}, .light = 0xE6E6E7, .dark = 0x38383B},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = 0xF0F0F1,
       .dark = 0x2D2D31},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .light = 0xF4E1E2,
       .dark = 0x382D30},
  };
  const auto look = adwaitalook::create_adwaita_look();
  const auto field = [](bool dark, ControlStateFlags flags) {
    return drawn(dark, 100, 34,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_text_control_border(
                       context, rect,
                       context.palette.get(ColorRole::panel_background), flags);
                 });
  };
  for (const bool dark : {false, true}) {
    const look::Palette palette = adwaitalook::adwaita_palette(dark);
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Rgba8 expected = rgb(dark ? check.dark : check.light);
      EXPECT_TRUE(is_near(field(dark, check.flags).at(0, 17), expected));
      const auto background = look->text_control_background(
          palette, palette.get(ColorRole::panel_background), check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), expected));
    }
  }
  const test::Image focused = field(false, ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(1, 17), rgb(0x75A3D2)));
  EXPECT_TRUE(is_near(focused.at(2, 17), rgb(0xE6E6E7)));
}

TEST(AdwaitaLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: Buttons and columns are bold, groups are not; the titles
  //   are gray, #AEAEAF and #777779 as in the theme; the look wants the
  //   desktop's font.
  // Why it matters: Weight and gray are how the theme tells labels from
  //   content; without the font of its settings a program stands out in GNOME.
  const auto look = adwaitalook::create_adwaita_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_TRUE(is_near(
      pixel(look->column_title_text_color(adwaitalook::adwaita_palette(false))),
      rgb(0xAEAEAF)));
  EXPECT_TRUE(is_near(
      pixel(look->column_title_text_color(adwaitalook::adwaita_palette(true))),
      rgb(0x777779)));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(AdwaitaLookTest, SelectsRowsByTheKindOfList) {
  // What is tested: a selected row without the focus in a list and in a
  //   sidebar, and the color of its text.
  // Success criteria: in a list a tint of the accent from edge to edge, in a
  //   sidebar a gray rounded row, in from the sides; dark text in both.
  // Why it matters: the tint is light; the white text other themes have on
  //   their selection could not be read on it.
  const auto row = [](look::ListKind kind) {
    return drawn(false, 100, 24,
                 [kind](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {},
                                      ControlState::activated, kind);
                 });
  };
  EXPECT_TRUE(is_near(row(look::ListKind::list).at(0, 0), rgb(0xCCE0F8)));
  const test::Image sidebar = row(look::ListKind::sidebar_list);
  EXPECT_TRUE(is_near(sidebar.at(2, 12), rgb(0xFAFAFB)));
  EXPECT_TRUE(is_near(sidebar.at(50, 12), rgb(0xE6E6E7)));

  const auto look = adwaitalook::create_adwaita_look();
  const look::Palette palette = adwaitalook::adwaita_palette(false);
  EXPECT_EQ(look->list_item_text_color(palette, ControlState::activated,
                                       look::ListKind::list),
            color(0x333337));
  EXPECT_EQ(look->list_item_text_color(palette, ControlState::activated,
                                       look::ListKind::sidebar_list),
            color(0x323236));
}

TEST(AdwaitaLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the sizes of switch and
  //   slider thumb against the plain font in use.
  // Success criteria: 34, 34, 37 and 20 pixels, 46 x 26 and 20 times the
  //   font's size over the theme's 11 pt (14.67 pixels), rounded, the switch
  //   with 3 more on each side; a text field has room for its line and the
  //   focus ring.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = adwaitalook::create_adwaita_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (11.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(37 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(20 * factor));
  EXPECT_EQ(
      look->switch_size(system),
      (gfx::Size{std::round(46 * factor) + 6, std::round(26 * factor) + 6}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(AdwaitaLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = adwaitalook::create_adwaita_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = adwaitalook::adwaita_palette(dark);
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
