// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmintlook/mint_look.hpp>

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
  const look::Palette palette = mintlook::mint_palette(dark);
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
  draw(*mintlook::create_mint_look(), context, rect);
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

TEST(MintLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_mint_look() twice in one registry, and find()
  // for
  //   a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "mint", the name
  //   "Mint" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(mintlook::register_mint_look(registry).has_value());
  const auto again = mintlook::register_mint_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(mintlook::mint_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "mint");
  EXPECT_EQ(info.display_name, "Mint-Y");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(MintLookTest, SuppliesTheThemesColors) {
  // What is tested: mint_palette() light and dark, without an accent and with
  //   Mint's own aqua, and ControlLook::colors().
  // Success criteria: the measured window, text, selection, menu
  //   and tool tip colors;
  //   dark is recognized as dark; the aqua given as accent changes nothing; the
  //   look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors, and
  //   Palette::is_dark() chooses the variant of everything the look draws.
  const look::Palette light = mintlook::mint_palette(false);
  const look::Palette dark = mintlook::mint_palette(true);
  EXPECT_FALSE(light.is_dark());
  EXPECT_TRUE(dark.is_dark());
  EXPECT_EQ(light.get(ColorRole::panel_background), color(0xF5F5F5));
  EXPECT_EQ(dark.get(ColorRole::panel_background), color(0x383838));
  EXPECT_EQ(light.get(ColorRole::panel_text), color(0x202020));
  EXPECT_EQ(dark.get(ColorRole::panel_text), color(0xE5E5E5));
  EXPECT_EQ(light.get(ColorRole::list_selected_background), color(0x1F9EDE));
  EXPECT_EQ(light.get(ColorRole::menu_selected_background), color(0xE6E6E6));
  EXPECT_EQ(dark.get(ColorRole::menu_selected_background), color(0x4C4C4C));
  EXPECT_TRUE(
      is_near(pixel(light.get(ColorRole::tool_tip_background)), rgb(0x279BD5)));
  EXPECT_TRUE(
      is_near(pixel(dark.get(ColorRole::tool_tip_background)), rgb(0x1E92CC)));

  for (const bool is_dark : {false, true}) {
    const look::Palette own = mintlook::mint_palette(is_dark, color(0x1F9EDE));
    const look::Palette none = mintlook::mint_palette(is_dark);
    const auto supplied =
        mintlook::create_mint_look()->colors(is_dark, std::nullopt);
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

TEST(MintLookTest, FollowsAnotherAccent) {
  // What is tested: mint_palette() with an orange accent and with an invalid
  //   one.
  // Success criteria: selection, focus and progress bar are the orange, the
  //   tool tip an orange tone, the window and its menus stay gray; the invalid
  //   color (a NaN) gives the theme's own palette.
  // Why it matters: Linux Mint offers a dozen accents; a blue left over beside
  // an
  //   orange selection would look broken, a NaN would draw nothing.
  const gfx::Color orange = color(0xED5B00);
  const look::Palette palette = mintlook::mint_palette(false, orange);
  for (const ColorRole role :
       {ColorRole::list_selected_background, ColorRole::keyboard_navigation,
        ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), orange) << static_cast<int>(role);
  }
  const gfx::Color tip = palette.get(ColorRole::tool_tip_background);
  EXPECT_GT(tip.r, tip.b);
  EXPECT_EQ(palette.get(ColorRole::menu_selected_background), color(0xE6E6E6));
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xF5F5F5));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      mintlook::mint_palette(false, broken).get(ColorRole::control_highlight),
      color(0x1F9EDE));
}

TEST(MintLookTest, DrawsButtonsInTheThemesColors) {
  // What is tested: a button of 80 x 34 in every state, light and dark: the
  //   border in the middle of its sides and the surface in its middle.
  // Success criteria: the colors measured in the theme; the default button
  //   green without a border of its own; the corner is the window's.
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
       .light = {.line = 0xC7C7C7, .fill = 0xFAFAFA},
       .dark = {.line = 0x292929, .fill = 0x454545}},
      {.name = "hover",
       .flags = ControlState::hover,
       .light = {.line = 0xC7C7C7, .fill = 0xFFFFFF},
       .dark = {.line = 0x292929, .fill = 0x525252}},
      {.name = "focus",
       .flags = ControlState::focused,
       .light = {.line = 0xC7C7C7, .fill = 0xFAFAFA},
       .dark = {.line = 0x292929, .fill = 0x454545}},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .light = {.line = 0xAEAEAE, .fill = 0xD0D0D0},
       .dark = {.line = 0x0F0F0F, .fill = 0x303030}},
      {.name = "on",
       .flags = ControlState::activated,
       .light = {.line = 0xAEAEAE, .fill = 0xD0D0D0},
       .dark = {.line = 0x0F0F0F, .fill = 0x303030}},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .light = {.line = 0xDBDBDB, .fill = 0xF8F8F8},
       .dark = {.line = 0x2F2F2F, .fill = 0x3F3F3F}},
      {.name = "on, disabled",
       .flags = ControlState::activated | ControlState::disabled,
       .light = {.line = 0xCECECE, .fill = 0xE7E7E7},
       .dark = {.line = 0x222222, .fill = 0x353535}},
      {.name = "default",
       .flags = standard,
       .light = {.line = 0x6DB442, .fill = 0x6DB442},
       .dark = {.line = 0x6DB442, .fill = 0x6DB442}},
      {.name = "default, hover",
       .flags = standard | ControlState::hover,
       .light = {.line = 0x88C663, .fill = 0x88C663},
       .dark = {.line = 0x88C663, .fill = 0x88C663}},
      {.name = "default, pressed",
       .flags = standard | ControlState::clicked,
       .light = {.line = 0x568F34, .fill = 0x568F34},
       .dark = {.line = 0x568F34, .fill = 0x568F34}},
      {.name = "default, disabled",
       .flags = standard | ControlState::disabled,
       .light = {.line = 0xDBDBDB, .fill = 0xF8F8F8},
       .dark = {.line = 0x2F2F2F, .fill = 0x3F3F3F}},
  };
  for (const Case& check : cases) {
    for (const bool dark : {false, true}) {
      SCOPED_TRACE(testing::Message() << check.name << ", dark " << dark);
      const Colors& expected = dark ? check.dark : check.light;
      const test::Image image = button(dark, check.flags);
      EXPECT_TRUE(is_near(image.at(0, 17), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(40, 0), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(40, 33), rgb(expected.line)));
      EXPECT_TRUE(is_near(image.at(40, 1), rgb(expected.fill)));
      EXPECT_TRUE(is_near(image.at(40, 17), rgb(expected.fill)));
      constexpr int smooth = 18;  // the corner is round
      EXPECT_TRUE(
          is_near(image.at(0, 0), rgb(dark ? 0x383838 : 0xF5F5F5), smooth));
    }
  }
}

TEST(MintLookTest, ShowsTheFocusOfAButtonAsDashes) {
  // What is tested: the pixels from the left of a button's third row, with the
  //   focus, with the focus while disabled, and without.
  // Success criteria: with the focus darker dashes of two pixels with a gap of
  //   one; otherwise only the surface.
  // Why it matters: it is the only sign of where the next key press goes; the
  //   border keeps its color.
  const auto dark_pixels = [](ControlStateFlags flags) {
    const test::Image image = button(false, flags);
    int count = 0;
    for (int x = 10; x < 70; x++) {
      count += image.at(x, 2).r < 0xDA ? 1 : 0;
    }
    return count;
  };
  EXPECT_EQ(dark_pixels(ControlState::focused), 40);
  EXPECT_EQ(dark_pixels(ControlState::focused | ControlState::disabled), 0);
  EXPECT_EQ(dark_pixels({}), 0);
}

TEST(MintLookTest, FlatButtonsShowOnlyUnderTheMouse) {
  // What is tested: a flat button at rest, under the mouse, and disabled under
  //   the mouse.
  // Success criteria: at rest and disabled only the window's color; under the
  //   mouse and pressed those of a button.
  // Why it matters: tool bars are made of them; one drawn at rest would make a
  //   tool bar a row of boxes.
  const Rgba8 window = rgb(0xF5F5F5);
  const ControlStateFlags hover = ControlState::flat | ControlState::hover;
  for (const ControlStateFlags flags : {ControlStateFlags(ControlState::flat),
                                        hover | ControlState::disabled}) {
    const test::Image hidden = button(false, flags);
    EXPECT_TRUE(is_near(hidden.at(0, 17), window));
    EXPECT_TRUE(is_near(hidden.at(40, 17), window));
    EXPECT_TRUE(is_near(hidden.at(40, 33), window));
  }
  const test::Image shown = button(false, hover);
  EXPECT_TRUE(is_near(shown.at(0, 17), rgb(0xC7C7C7)));
  EXPECT_TRUE(is_near(shown.at(40, 17), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(button(false, hover | ControlState::clicked).at(40, 17),
                      rgb(0xD0D0D0)));
}

TEST(MintLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: a check box and a radio button of 16 x 16, off, under the
  //   mouse, on, mixed and disabled: a pixel of the border, one of the surface
  //   and one of the mark.
  // Success criteria: the measured colors: off white with a gray border, on
  //   the accent with a white mark; the mouse changes nothing, and disabled the
  //   window shines through.
  // Why it matters: whether an option is on must be plain at a glance, also
  //   while it cannot be changed.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(false, 16, 16,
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
    std::uint32_t line = 0;
    std::uint32_t fill = 0;
  };
  const ControlStateFlags on = ControlState::activated;
  for (const Case& check :
       {Case{.flags = {}, .line = 0xCFCFCF, .fill = 0xFFFFFF},
        Case{.flags = ControlState::hover, .line = 0xCFCFCF, .fill = 0xFFFFFF},
        Case{.flags = ControlState::disabled,
             .line = 0xE0E0E0,
             .fill = 0xFAFAFA},
        Case{.flags = on, .line = 0x1F9EDE, .fill = 0x1F9EDE},
        Case{.flags = on | ControlState::disabled,
             .line = 0x7FC5E8,
             .fill = 0x7FC5E8}}) {
    SCOPED_TRACE(testing::Message()
                 << "line " << check.line << ", fill " << check.fill);
    const test::Image box = mark(false, check.flags);
    constexpr int blended = 3;  // the opacity is rounded
    EXPECT_TRUE(is_near(box.at(8, 1), rgb(check.line), blended));
    EXPECT_TRUE(is_near(box.at(8, 3), rgb(check.fill), blended));
    EXPECT_TRUE(is_near(box.at(8, 0), rgb(0xF5F5F5)));
    EXPECT_TRUE(
        is_near(mark(true, check.flags).at(8, 3), rgb(check.fill), blended));
  }
  const Rgba8 white = rgb(0xFFFFFF);
  EXPECT_TRUE(is_near(mark(true, on).at(8, 8), white));
  // the check mark's valley
  EXPECT_TRUE(is_near(mark(false, on).at(6, 9), white, 40));
  const test::Image mixed = mark(false, ControlState::partially_activated);
  EXPECT_TRUE(is_near(mixed.at(5, 8), white));
  EXPECT_TRUE(is_near(mixed.at(10, 8), white));
  EXPECT_TRUE(is_near(mixed.at(8, 10), rgb(0x1F9EDE)));
}

TEST(MintLookTest, FramesTheLabelOfAFocusedCheckBox) {
  // What is tested: a label at the left of 100 x 26, as check boxes and radio
  //   buttons draw it, and one in the middle, as buttons do, with and without
  //   the focus: the column of pixels just before the label.
  // Success criteria: with the focus a dashed frame around the label at the
  //   left only; without it none.
  // Why it matters: the frame is the only sign of the focus of a check box; on
  //   a button, which draws its own, it would be a second one.
  const auto has_frame = [](layout::HorizontalAlignment side,
                            ControlStateFlags flags) {
    const test::Image image = drawn(
        false, 100, 26,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          // room for the frame at the left
          rect.x0 = 10;
          look.draw_label(
              context, "HHHH", 0, rect, {}, flags,
              layout::Alignment{.horizontal = side,
                                .vertical = layout::VerticalAlignment::middle},
              nullptr);
        });
    int dashes = 0;
    for (int y = 0; y < 26; y++) {
      dashes += image.at(8, y).r < 0xDA ? 1 : 0;
    }
    return dashes > 5;
  };
  using layout::HorizontalAlignment;
  const ControlStateFlags focus = ControlState::focused;
  EXPECT_TRUE(has_frame(HorizontalAlignment::left, focus));
  EXPECT_FALSE(has_frame(HorizontalAlignment::left, {}));
  EXPECT_FALSE(
      has_frame(HorizontalAlignment::left, focus | ControlState::disabled));
  EXPECT_FALSE(has_frame(HorizontalAlignment::center, focus));
}

TEST(MintLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xF5F5F5)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(MintLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 52 x 24, off and on, light and dark.
  // Success criteria: off, the thumb is at the left of a gray track with a
  //   cross at its right; on, at the right of the accent with a check mark at
  //   its left.
  // Why it matters: the thumb's side and the sign tell the state without
  //   color.
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const auto toggle = [dark](ControlStateFlags flags) {
      return drawn(dark, 52, 24,
                   [flags](const look::ControlLook& look,
                           look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_switch(context, rect, {}, flags);
                   });
    };
    const Rgba8 thumb = rgb(dark ? 0x353535 : 0xFFFFFF);
    const Rgba8 track = rgb(dark ? 0x5B5B5B : 0xCFCFCF);
    constexpr int smooth = 40;  // of the edges of the sign
    const test::Image off = toggle({});
    EXPECT_TRUE(is_near(off.at(11, 12), thumb));
    EXPECT_TRUE(is_near(off.at(28, 12), track));
    EXPECT_TRUE(
        is_near(off.at(41, 12), rgb(dark ? 0x353A47 : 0x8A8A8A), smooth));
    const test::Image on = toggle(ControlState::activated);
    EXPECT_TRUE(is_near(on.at(41, 12), thumb));
    EXPECT_TRUE(is_near(on.at(24, 12), rgb(0x1F9EDE)));
    EXPECT_TRUE(is_near(on.at(9, 13), rgb(dark ? 0x353A47 : 0xFFFFFF), 60));
  }
}

TEST(MintLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar and a slider's bar of 100 x 10 at 40 %,
  //   horizontal, and a vertical slider's bar.
  // Success criteria: the accent before the position; after it white inside a
  //   gray border, 8 pixels high, for the progress bar, and gray for the
  //   slider, 5 pixels high; the vertical one fills from below; disabled both
  //   sides are pale.
  // Why it matters: the bar's only message is where the color ends.
  const test::Image progress =
      drawn(false, 100, 10,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x1F9EDE), 40);
            });
  EXPECT_TRUE(is_near(progress.at(30, 5), rgb(0x1F9EDE)));
  EXPECT_TRUE(is_near(progress.at(50, 5), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(progress.at(30, 1), rgb(0xC7C7C7)));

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
  EXPECT_TRUE(is_near(across.at(30, 5), rgb(0x1F9EDE)));
  EXPECT_TRUE(is_near(across.at(50, 5), rgb(0xC7C7C7)));
  const test::Image upright =
      slider(layout::Orientation::vertical, 10, 100, {});
  EXPECT_TRUE(is_near(upright.at(5, 70), rgb(0x1F9EDE)));
  EXPECT_TRUE(is_near(upright.at(5, 50), rgb(0xC7C7C7)));
  const test::Image disabled =
      slider(layout::Orientation::horizontal, 100, 10, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 5), rgb(0x74BADD), 4));
  EXPECT_TRUE(is_near(disabled.at(50, 5), rgb(0xDBDBDB)));
}

TEST(MintLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view.
  // Success criteria: the selected tab has a gray border at the side away from
  //   the page and the page's color up to the page; the other one shows only
  //   under the mouse and leaves the last row to the page's border.
  // Why it matters: a line between tab and page would cut them apart, and tabs
  //   can be at any side of their page.
  struct Case {
    look::Border side;
    std::int32_t x;
    std::int32_t y;
  };
  for (const Case& check :
       {Case{.side = look::Border::top, .x = 20, .y = 0},
        Case{.side = look::Border::bottom, .x = 20, .y = 39},
        Case{.side = look::Border::left, .x = 0, .y = 20},
        Case{.side = look::Border::right, .x = 39, .y = 20}}) {
    SCOPED_TRACE(static_cast<int>(check.side));
    const auto tab = [&check](bool selected, ControlStateFlags flags) {
      return drawn(false, 40, 40,
                   [&check, selected, flags](const look::ControlLook& look,
                                             look::DrawContext& context,
                                             gfx::Rect& rect) {
                     if (selected) {
                       look.draw_active_tab(context, rect, {}, flags,
                                            look::all_borders, check.side);
                     } else {
                       look.draw_inactive_tab(context, rect, {}, flags,
                                              look::all_borders, check.side);
                     }
                   });
    };
    // the pixel \a edge rows from the page's side
    const bool page_last =
        check.side == look::Border::top || check.side == look::Border::left;
    const auto at_page = [&check, page_last](const test::Image& image,
                                             std::int32_t edge) {
      const std::int32_t across = page_last ? 39 - edge : edge;
      return check.x == 20 ? image.at(20, across) : image.at(across, 20);
    };
    const test::Image active = tab(true, {});
    EXPECT_TRUE(is_near(active.at(check.x, check.y), rgb(0xC7C7C7)));
    EXPECT_TRUE(is_near(active.at(20, 20), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(at_page(active, 0), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(tab(false, {}).at(20, 20), rgb(0xF5F5F5)));
    const test::Image other = tab(false, ControlState::hover);
    EXPECT_TRUE(is_near(other.at(20, 20), rgb(0xFAFAFA)));
    EXPECT_TRUE(is_near(at_page(other, 0), rgb(0xF5F5F5)));
    EXPECT_TRUE(is_near(at_page(other, 1), rgb(0xFAFAFA)));
  }
}

TEST(MintLookTest, ScrollBarsHaveALineToTheContent) {
  // What is tested: a vertical scroll bar of 13 x 100 with a thumb from 20 to
  //   60, at rest, under the mouse and pressed.
  // Success criteria: a gray line at the left also beside the thumb; the thumb
  //   6 wide in the middle of the rest, gray, the accent while pressed.
  // Why it matters: NewGUI clears the whole width for the thumb; a line with a
  //   gap would jump along while one scrolls.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(false, 13, 100,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const auto upright = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, {}, upright);
                   gfx::Rect thumb{0, 20, 13, 60};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              upright, look::KnobStyle::none);
                 });
  };
  const test::Image rest = bar({});
  for (const int y : {10, 40, 90}) {
    EXPECT_TRUE(is_near(rest.at(0, y), rgb(0xC7C7C7))) << y;
    EXPECT_TRUE(is_near(rest.at(3, y), rgb(0xFCFCFC))) << y;
  }
  EXPECT_TRUE(is_near(rest.at(7, 40), rgb(0xA7A7A7)));
  EXPECT_TRUE(is_near(rest.at(7, 22), rgb(0xFCFCFC)));
  EXPECT_TRUE(is_near(bar(ControlState::hover).at(7, 40), rgb(0xBABABA)));
  EXPECT_TRUE(is_near(bar(ControlState::clicked).at(7, 40), rgb(0x1F9EDE)));
}

TEST(MintLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: The background of an open title of 60 x 26 in a menu bar,
  //   light and dark, and the color of its text.
  // Success criteria: A gray area up to its corners; the text keeps the usual
  //   color.
  // Why it matters: It is the only sign of which title the open menu belongs
  //   to.
  for (const bool dark : {false, true}) {
    const look::Palette palette = mintlook::mint_palette(dark);
    const test::Image image =
        drawn(dark, 60, 26,
              [](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
                look.draw_menu_bar_item_background(context, rect, {},
                                                   ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(30, 25), rgb(dark ? 0x404040 : 0xD1D1D1)));
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(dark ? 0x404040 : 0xD1D1D1)));
    EXPECT_EQ(mintlook::create_mint_look()->menu_bar_item_text_color(palette),
              color(dark ? 0xE8E8E8 : 0x1E1E1E));
  }
}

TEST(MintLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 29 below its
  //   border, light and dark.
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
                gfx::Rect item{1, 1, 65, 30};
                look.draw_menu_item_background(context, item, {},
                                               ControlState::activated);
              });
    EXPECT_TRUE(is_near(image.at(0, 15), rgb(dark ? 0x292929 : 0xC7C7C7)));
    EXPECT_TRUE(is_near(image.at(1, 1), rgb(dark ? 0x4C4C4C : 0xE6E6E6), 12));
    EXPECT_TRUE(is_near(image.at(1, 15), rgb(dark ? 0x4C4C4C : 0xE6E6E6)));
    EXPECT_TRUE(is_near(image.at(33, 15), rgb(dark ? 0x4C4C4C : 0xE6E6E6)));
    EXPECT_TRUE(is_near(image.at(33, 50), rgb(dark ? 0x383838 : 0xFFFFFF)));
  }
}

TEST(MintLookTest, SpinnerButtonsLieInTheirField) {
  // What is tested: A field of 110 x 32 with the button for counting up in its
  //   end, 30 x 30, at rest, and under the mouse with the focus.
  // Success criteria: The button has a button's surface and a line at its left;
  //   under the mouse it is white; the field's border in the accent stays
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
  EXPECT_TRUE(is_near(rest.at(90, 5), rgb(0xFAFAFA)));
  EXPECT_TRUE(is_near(rest.at(79, 5), rgb(0xC7C7C7)));
  const test::Image marked =
      field(ControlState::focused | ControlState::hover, &sign);
  EXPECT_TRUE(is_near(marked.at(90, 5), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(marked.at(40, 5), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(marked.at(90, 0), rgb(0x1F9EDE)));
  EXPECT_TRUE(is_near(marked.at(109, 16), rgb(0x1F9EDE)));
  EXPECT_EQ(sign.width(), sign.height());
  EXPECT_LT(sign.width(), 30);
}

TEST(MintLookTest, ShowsThePressedSpinnerButton) {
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
  EXPECT_TRUE(is_near(pressed, rgb(0xD0D0D0)));
  EXPECT_TRUE(is_near(pressed, button(ControlState::clicked), 0));
  EXPECT_FALSE(is_near(pressed, button({})));
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_TRUE(
      is_near(button(disabled | ControlState::activated), button(disabled), 0));
}

TEST(MintLookTest, FramesTextFields) {
  // What is tested: The frame of a text field of 100 x 32 and the background
  //   the look names for its text: at rest, under the mouse, with the focus,
  //   disabled and invalid, light and dark.
  // Success criteria: The measured colors of border and surface; the
  //   background of the text is the surface's; an invalid field is red.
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
       .line = 0xBABABA,
       .dark_line = 0x292929,
       .fill = 0xFFFFFF,
       .dark_fill = 0x404040},
      {.name = "hover",
       .flags = ControlState::hover,
       .line = 0xBABABA,
       .dark_line = 0x292929,
       .fill = 0xFFFFFF,
       .dark_fill = 0x404040},
      {.name = "focus",
       .flags = ControlState::focused,
       .line = 0x1F9EDE,
       .dark_line = 0x1F9EDE,
       .fill = 0xFFFFFF,
       .dark_fill = 0x404040},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .line = 0xD4D4D4,
       .dark_line = 0x2F2F2F,
       .fill = 0xFAFAFA,
       .dark_fill = 0x3C3C3C},
      {.name = "invalid",
       .flags = ControlState::invalid,
       .line = 0xFC4138,
       .dark_line = 0xFC4138,
       .fill = 0xFD8D88,
       .dark_fill = 0xB1413B},
  };
  const auto look = mintlook::create_mint_look();
  for (const bool dark : {false, true}) {
    const look::Palette palette = mintlook::mint_palette(dark);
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
      EXPECT_TRUE(is_near(image.at(1, 16), fill));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), fill));
    }
  }
}

TEST(MintLookTest, LabelsHaveTheThemesWeightAndFont) {
  // What is tested: The font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: Only column titles are bold, in a paler color;
  //   the look wants the desktop's font.
  // Why it matters: Without the font of its settings a program stands out in
  //   Cinnamon.
  const auto look = mintlook::create_mint_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(mintlook::mint_palette(false)),
            color(0x515151));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(MintLookTest, SelectsRowsInTheAccent) {
  // What is tested: a row of 100 x 24 in a list and in a sidebar, selected,
  //   under the mouse and both, and the color of its text.
  // Success criteria: the measured colors from edge to edge; the mouse does not
  //   change a selected row; white text on the selection, dark text elsewhere.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(false, 100, 24,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = mintlook::create_mint_look();
  const look::Palette palette = mintlook::mint_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::sidebar_list}) {
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(0, 0), rgb(0x1F9EDE)));
    EXPECT_TRUE(is_near(image.at(50, 12), rgb(0x1F9EDE)));
    EXPECT_TRUE(is_near(row(kind, selected | ControlState::hover).at(50, 12),
                        rgb(0x1F9EDE)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x303030));
  }
  EXPECT_TRUE(is_near(row(look::ListKind::list, ControlState::hover).at(50, 12),
                      rgb(0xF8F8F8)));
}

TEST(MintLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 34, 31, 25 and 16 pixels and 52 x 24 times the
  //   font's size over the theme's 10 pt (13.33 pixels), rounded; a text field
  //   has room for its line inside the border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = mintlook::create_mint_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(34 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(31 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(25 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(52 * factor), std::round(24 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(MintLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, light and dark, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = mintlook::create_mint_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  for (const bool dark : {false, true}) {
    const look::Palette palette = mintlook::mint_palette(dark);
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
