// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libmetallook/metal_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/image_registry.hpp>
#include <libngui/gfx/point.hpp>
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

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <tuple>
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
  const look::Palette palette = metallook::metal_palette(false);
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
  draw(*metallook::create_metal_look(), context, rect);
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
  return drawn(80, 25,
               [flags](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                 const gfx::Color base{};
                 look.draw_button_frame(context, rect, base, base, flags);
                 look.draw_button_background(context, rect, base, flags);
               });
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

std::vector<test::LookCall> every_call(const look::ControlLook& look) {
  std::vector<test::LookCall> calls = test::every_look_call(look);
  for (test::LookCall& call : test::every_added_look_call(look)) {
    calls.push_back(std::move(call));
  }
  return calls;
}

TEST(MetalLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_metal_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "metal",
  //   the name "Metal" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(metallook::register_metal_look(registry).has_value());
  const auto again = metallook::register_metal_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(metallook::metal_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "metal");
  EXPECT_EQ(info.display_name, "Metal");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(MetalLookTest, SuppliesTheColorsOfOcean) {
  // What is tested: metal_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the colors Metal names for its theme Ocean; the look
  //   supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = metallook::metal_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xEEEEEE},
        Expected{.role = ColorRole::panel_text, .color = 0x333333},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0xB8CFE5},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0x333333},
        Expected{.role = ColorRole::menu_background, .color = 0xEEEEEE},
        Expected{.role = ColorRole::menu_item_text, .color = 0x333333},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0xA3B8CC},
        Expected{.role = ColorRole::menu_selected_item_text, .color = 0x333333},
        Expected{.role = ColorRole::status_bar, .color = 0xA3B8CC},
        Expected{.role = ColorRole::window_border, .color = 0x6382BF},
        Expected{.role = ColorRole::window_tab, .color = 0xB8CFE5},
        Expected{.role = ColorRole::window_text, .color = 0x333333},
        Expected{.role = ColorRole::window_inactive_border, .color = 0x7A8A99},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0xEEEEEE},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xB8CFE5}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      metallook::create_metal_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(MetalLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text; what it stands on is darker.
  // Why it matters: these colors are the look's own; no original vouches for
  //   them.
  const look::Palette palette = metallook::metal_palette(true);
  const auto luminance = [&palette](ColorRole role) {
    const auto linear = [](float value) {
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    const gfx::Color given = palette.get(role);
    return (0.2126F * linear(given.r)) + (0.7152F * linear(given.g)) +
           (0.0722F * linear(given.b));
  };
  for (const auto& [text, below] :
       {std::pair{ColorRole::panel_text, ColorRole::panel_background},
        std::pair{ColorRole::document_text, ColorRole::document_background},
        std::pair{ColorRole::list_item_text, ColorRole::list_background},
        std::pair{ColorRole::menu_item_text, ColorRole::menu_background},
        std::pair{ColorRole::link_text, ColorRole::document_background},
        std::pair{ColorRole::failure, ColorRole::document_background},
        std::pair{ColorRole::window_text, ColorRole::window_tab},
        std::pair{ColorRole::window_inactive_text,
                  ColorRole::window_inactive_tab},
        std::pair{ColorRole::menu_selected_item_text,
                  ColorRole::menu_selected_background},
        std::pair{ColorRole::list_selected_item_text,
                  ColorRole::list_selected_background}}) {
    SCOPED_TRACE(static_cast<int>(text));
    const float light = luminance(text);
    const float dark = luminance(below);
    EXPECT_GT(light, dark);
    EXPECT_GE((light + 0.05F) / (dark + 0.05F), 4.5F);
  }
}

TEST(MetalLookTest, FollowsAnotherAccent) {
  // What is tested: metal_palette() with a dark green accent, a light
  //   yellow one and an invalid one.
  // Success criteria: progress bars and what is chosen in a list are the
  //   accent, with white text on the green and dark text on the yellow; the
  //   bars of a list let their text through; windows and menus keep their
  //   colors; the invalid color (a NaN) gives Metal's own.
  // Why it matters: text in the color of what it stands on could not be read, a
  //   NaN would draw nothing.
  const gfx::Color accent = color(0x2A6A04);
  const look::Palette own = metallook::metal_palette(false);
  const look::Palette palette = metallook::metal_palette(false, accent);
  const look::Palette yellow = metallook::metal_palette(false, color(0xF9E440));
  for (const ColorRole role :
       {ColorRole::status_bar, ColorRole::list_selected_background}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::list_selected_item_text), color(0xFFFFFF));
  EXPECT_EQ(yellow.get(ColorRole::list_selected_item_text), color(0x333333));
  EXPECT_LT(palette.get(ColorRole::control_highlight).a, 0.6F);
  EXPECT_EQ(palette.get(ColorRole::control_highlight).g, accent.g);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::menu_selected_background, ColorRole::window_tab,
        ColorRole::window_inactive_tab}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(metallook::metal_palette(false, broken).get(ColorRole::status_bar),
            own.get(ColorRole::status_bar));
}

TEST(MetalLookTest, DrawsButtonsAsMetal) {
  // What is tested: a button of 80 x 25 in every state: some rows of pixels
  //   from above, the last two, and its left side.
  // Success criteria: the measured ones: a line around a surface that grows
  //   light down to the seventh row and darker from there; a line of 2 around
  //   the default button; a line between two light blue ones under the mouse;
  //   one color when pressed, with a second line at the left and above, and
  //   when on; a gray line around the window's color when disabled.
  // Why it matters: these are what tells which button the return key presses,
  //   which one a click would, and which one it does not.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    // rows 0, 1, 2, 7, 23 and 24, and the second pixel from the left
    std::array<std::uint32_t, 6> rows;
    std::uint32_t side;
  };
  constexpr std::uint32_t line = 0x7A8A99;
  constexpr std::uint32_t shade = 0xB8CFE5;
  const std::vector<Case> cases{
      {.name = "rest",
       .flags = {},
       .rows = {line, 0xE4EDF6, 0xE9F0F7, 0xFDFDFE, 0xBDD3E7, line},
       .side = 0xDBE7F2},
      {.name = "hover",
       .flags = ControlState::hover,
       .rows = {shade, line, shade, 0xFDFDFE, line, shade},
       .side = line},
      {.name = "default",
       .flags = ControlState::default_button,
       .rows = {line, line, 0xE9F0F7, 0xFDFDFE, line, line},
       .side = line},
      {.name = "pressed",
       .flags = ControlState::clicked,
       .rows = {line, line, shade, shade, shade, line},
       .side = line},
      {.name = "on",
       .flags = ControlState::activated,
       .rows = {line, shade, shade, shade, shade, line},
       .side = shade},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::hover,
       .rows = {0x999999, 0xEEEEEE, 0xEEEEEE, 0xEEEEEE, 0xEEEEEE, 0x999999},
       .side = 0xEEEEEE}};
  constexpr std::array<std::int32_t, 6> places{0, 1, 2, 7, 23, 24};
  for (const Case& check : cases) {
    const test::Image image = button(check.flags);
    for (std::size_t i = 0; i < places.size(); i++) {
      SCOPED_TRACE(testing::Message() << check.name << ' ' << places.at(i));
      EXPECT_TRUE(is_near(image.at(40, places.at(i)), rgb(check.rows.at(i))));
    }
    SCOPED_TRACE(check.name);
    EXPECT_TRUE(is_near(image.at(1, 16), rgb(check.side)));
  }
}

TEST(MetalLookTest, FramesTheFocus) {
  // What is tested: a button with the focus and one that is disabled too; one
  //   of 24 x 25, as beside NewGUI's color control.
  // Success criteria: the measured line: 4 pixels from the edge above and
  //   below and 16 at the sides, around the room of the label; none on the
  //   disabled one; a narrow button keeps at least half of its width for the
  //   sign on it.
  // Why it matters: who works with the keyboard sees by it alone where a key
  //   goes; a button whose room is used up shows no sign.
  const test::Image focused = button(ControlState::focused);
  const Rgba8 line = rgb(0xA3B8CC);
  EXPECT_FALSE(is_near(focused.at(40, 3), line));
  EXPECT_TRUE(is_near(focused.at(40, 4), line));
  EXPECT_FALSE(is_near(focused.at(40, 5), line));
  EXPECT_TRUE(is_near(focused.at(40, 20), line));
  EXPECT_TRUE(is_near(focused.at(16, 12), line));
  EXPECT_TRUE(is_near(focused.at(63, 12), line));
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(40, 4),
              rgb(0xEEEEEE)));

  gfx::Rect room{};
  (void)drawn(24, 25,
              [&room](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
                look.draw_button_frame(context, rect, {}, {}, {});
                look.draw_button_background(context, rect, {}, {});
                room = rect;
              });
  EXPECT_GE(room.width(), 11);
}

TEST(MetalLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the lines of any button
  //   under the mouse, light blue when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xEEEEEE);
  EXPECT_TRUE(is_near(button(flat).at(40, 0), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 0),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 1), rgb(0x7A8A99)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 13), rgb(0xB8CFE5)));
}

TEST(MetalLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 13, off, on, between on and
  //   off, under the mouse, pressed, disabled and with the focus.
  // Success criteria: the measured pixels: a box with a gradient and a check
  //   mark, whose strokes cross (3, 6) and (8, 4); a disk of 12 with a dot; a
  //   ring of 2 in it under the mouse, a line with the focus; one color when
  //   pressed; signs in the color of the line when disabled.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(13, 13,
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
  const Rgba8 line = rgb(0x7A8A99);
  const Rgba8 sign = rgb(0x333333);
  const Rgba8 shade = rgb(0xB8CFE5);
  const Rgba8 window = rgb(0xEEEEEE);
  const test::Image off = mark(false, {});
  EXPECT_TRUE(is_near(off.at(6, 0), line));
  EXPECT_TRUE(is_near(off.at(6, 12), line));
  EXPECT_TRUE(is_near(off.at(6, 1), rgb(0xEEF4F9)));
  EXPECT_TRUE(is_near(off.at(6, 2), rgb(0xF9FBFD)));
  EXPECT_TRUE(is_near(off.at(3, 6), rgb(0xDAE6F2)));
  EXPECT_TRUE(is_near(off.at(6, 11), rgb(0xC0D5E8)));
  const test::Image ticked = mark(false, on);
  int dark = 0;
  for (std::int32_t y = 0; y < 13; y++) {
    for (std::int32_t x = 0; x < 13; x++) {
      dark += is_near(ticked.at(x, y), sign) ? 1 : 0;
    }
  }
  // the pixels of the measured mark
  EXPECT_EQ(dark, 20);
  EXPECT_TRUE(is_near(ticked.at(3, 6), sign));
  EXPECT_TRUE(is_near(ticked.at(8, 4), sign));
  EXPECT_TRUE(is_near(ticked.at(5, 5), rgb(0xE3ECF5)));
  const test::Image disabled = mark(false, on | ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(3, 6), line));
  EXPECT_TRUE(is_near(disabled.at(6, 2), window));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::partially_activated).at(6, 6), sign));
  const test::Image hover = mark(false, ControlState::hover);
  EXPECT_TRUE(is_near(hover.at(1, 6), shade));
  EXPECT_TRUE(is_near(hover.at(2, 6), shade));
  EXPECT_TRUE(is_near(hover.at(3, 6), rgb(0xDAE6F2)));
  const test::Image pressed = mark(false, ControlState::clicked);
  EXPECT_TRUE(is_near(pressed.at(1, 6), line));
  EXPECT_TRUE(is_near(pressed.at(2, 6), shade));
  EXPECT_TRUE(is_near(pressed.at(11, 6), shade));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::focused).at(1, 6), rgb(0x6382BF)));

  const test::Image round = mark(true, {});
  EXPECT_TRUE(is_near(round.at(0, 0), window));
  EXPECT_TRUE(is_near(round.at(12, 12), window));
  EXPECT_LT(round.at(6, 0).g, 0xB0);
  EXPECT_LT(round.at(6, 11).g, 0xB0);
  EXPECT_TRUE(is_near(round.at(6, 6), rgb(0xE3ECF5)));
  const test::Image chosen = mark(true, on);
  EXPECT_TRUE(is_near(chosen.at(6, 6), sign));
  EXPECT_TRUE(is_near(chosen.at(6, 2), rgb(0xEEF4F9)));
  EXPECT_TRUE(is_near(mark(true, on | ControlState::disabled).at(6, 6), line));
  EXPECT_TRUE(is_near(mark(true, ControlState::clicked).at(6, 6), shade));
  EXPECT_TRUE(is_near(mark(true, ControlState::hover).at(2, 6), shade, 4));
}

TEST(MetalLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color; the same of a pressed button, and of a disabled button and a
  //   disabled check box that are on.
  // Success criteria: drawn once each; both colors as given, the measured gray
  //   when disabled, the text's color for the control; the window's color on
  //   the disabled button that is on, but not beside the check box.
  // Why it matters: the gray is how one sees that a control cannot be used;
  //   the label of a check box in the window's color could not be read.
  const OneGlyphText text;
  const look::Palette palette = metallook::metal_palette(false);
  const gfx::Color black = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = metallook::create_metal_look();
  const auto written = [&](int way, ControlStateFlags flags,
                           const gfx::Color* ink) {
    const gfx::Rect area{0, 0, 80, 30};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    switch (way) {
      case 0:
        look->draw_label(context, "Look", area, base, flags, ink);
        break;
      case 1:
        look->draw_label(context, "Look", area, base, flags, middle, ink);
        break;
      case 2:
        look->draw_label(context, "Look", base, flags, gfx::Point{5, 20}, ink);
        break;
      default:
        look->draw_label(context, "Look", gfx::ImageHandle{}, area, base, flags,
                         middle, ink);
        break;
    }
    std::vector<Rgba8> runs;
    const gfx::DisplayListRef list = canvas.finish();
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        runs.push_back(pixel(operation.as<gfx::GlyphRunRecord>().color));
      }
    }
    return runs;
  };
  struct Case {
    const char* name;
    ControlStateFlags flags;
    const gfx::Color* ink;
    std::uint32_t expected;
  };
  const std::vector<Case> cases{
      {.name = "panel", .flags = {}, .ink = &black, .expected = 0x333333},
      {.name = "own color", .flags = {}, .ink = &white, .expected = 0xFFFFFF},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .ink = &black,
       .expected = 0x999999},
      {.name = "pressed",
       .flags = ControlState::is_control | ControlState::clicked,
       .ink = &black,
       .expected = 0x333333},
      {.name = "disabled and on",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = &black,
       .expected = 0xEEEEEE},
      {.name = "check box",
       .flags = ControlState::is_control | ControlState::activated |
                ControlState::disabled,
       .ink = nullptr,
       .expected = 0x999999},
      {.name = "control",
       .flags = ControlState::is_control,
       .ink = nullptr,
       .expected = 0x333333}};
  for (int way = 0; way < 4; way++) {
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << way << ' ' << check.name);
      const std::vector<Rgba8> runs = written(way, check.flags, check.ink);
      ASSERT_EQ(runs.size(), 1U);
      EXPECT_TRUE(is_near(runs[0], rgb(check.expected)));
    }
  }
}

TEST(MetalLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xEEEEEE)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(MetalLookTest, SwitchesMoveTheirKnob) {
  // What is tested: a switch of 40 x 20, off and on.
  // Success criteria: off, a knob with the surface of a button is at the left
  //   and the window's color beside it; on, the knob is at the right and the
  //   rest has the color of a progress bar.
  // Why it matters: NewGUI has this control and Metal has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(40, 20,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_GT(off.at(10, 5).r, 0xF8);
  EXPECT_TRUE(is_near(off.at(19, 9), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(off.at(30, 1), rgb(0xA3B8CC)));
  EXPECT_TRUE(is_near(off.at(30, 9), rgb(0xEEEEEE)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(10, 9), rgb(0xA3B8CC)));
  EXPECT_GT(on.at(30, 5).r, 0xF8);
}

TEST(MetalLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 100 x 24 filled to 40, and one whose
  //   position lies beyond its end.
  // Success criteria: the measured box, 14 high in the middle, which has the
  //   color up to the position, with a darker line at the left and above; the
  //   color never leaves the box.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position) {
    return drawn(100, 24,
                 [position](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(0x0000AA),
                                        position);
                 });
  };
  const test::Image part = progress(40);
  EXPECT_TRUE(is_near(part.at(20, 4), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(part.at(20, 5), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(part.at(20, 6), rgb(0x6382BF)));
  EXPECT_TRUE(is_near(part.at(20, 7), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(20, 17), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(20, 18), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(part.at(20, 19), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(part.at(0, 12), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(part.at(1, 12), rgb(0x6382BF)));
  EXPECT_TRUE(is_near(part.at(39, 12), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(40, 12), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(part.at(60, 6), rgb(0xB8CFE5)));
  const test::Image full = progress(1e6F);
  EXPECT_TRUE(is_near(full.at(98, 12), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(full.at(99, 12), rgb(0x7A8A99)));
}

TEST(MetalLookTest, SlidersMoveAPointerOnATrack) {
  // What is tested: a slider's bar of 100 x 7 in a view of 120 x 27, with the
  //   look's color and with another one before the value at 40 percent,
  //   horizontal and vertical, with the focus and disabled, and its thumb of
  //   15 x 16.
  // Success criteria: the measured track of 6 with a darker line inside; up to
  //   the value, from below when vertical, a blue line around the color asked
  //   for; a light thumb that ends in a point, with a dark line, which is blue
  //   with the focus; lighter lines when disabled.
  // Why it matters: the thumb is the slider's value; its line says which slider
  //   the keys move.
  const auto slider = [](bool horizontal, bool filled,
                         ControlStateFlags flags) {
    return drawn(
        horizontal ? 120 : 27, horizontal ? 27 : 120,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = horizontal ? layout::Orientation::horizontal
                                              : layout::Orientation::vertical;
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(context, rect.inset_by_copy(10, 10), {},
                               filled ? color(0x00FF00) : bar, bar, 0.4F, flags,
                               orientation);
          gfx::Rect thumb =
              horizontal ? gfx::Rect{42, 6, 57, 22} : gfx::Rect{6, 62, 22, 77};
          look.draw_slider_thumb(context, thumb, {}, flags, orientation);
        });
  };
  const test::Image plain = slider(true, false, {});
  // the track lies from (10, 10) to (110, 16)
  EXPECT_TRUE(is_near(plain.at(80, 9), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(plain.at(80, 10), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(plain.at(80, 11), rgb(0xA3B8CC)));
  EXPECT_TRUE(is_near(plain.at(80, 12), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(plain.at(80, 15), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(plain.at(80, 16), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(plain.at(9, 12), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(plain.at(10, 12), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(plain.at(109, 12), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(plain.at(110, 12), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(plain.at(49, 6), rgb(0x333333)));
  EXPECT_TRUE(is_near(plain.at(42, 12), rgb(0x333333)));
  EXPECT_TRUE(is_near(plain.at(56, 12), rgb(0x333333)));
  EXPECT_TRUE(is_near(plain.at(43, 20), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(plain.at(55, 20), rgb(0xEEEEEE)));
  EXPECT_GT(plain.at(49, 12).r, 0xF8);
  EXPECT_LT(plain.at(49, 21).r, 0x80);
  const test::Image across = slider(true, true, {});
  EXPECT_TRUE(is_near(across.at(30, 10), rgb(0x6382BF)));
  EXPECT_TRUE(is_near(across.at(30, 11), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(across.at(30, 12), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(across.at(30, 15), rgb(0x6382BF)));
  EXPECT_TRUE(is_near(across.at(70, 12), rgb(0xEEEEEE)));
  const test::Image upright = slider(false, true, {});
  EXPECT_TRUE(is_near(upright.at(12, 100), rgb(0x00FF00)));
  EXPECT_TRUE(is_near(upright.at(12, 40), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(upright.at(6, 69), rgb(0x333333)));
  EXPECT_LT(upright.at(21, 69).r, 0x80);
  EXPECT_TRUE(is_near(slider(true, false, ControlState::focused).at(49, 6),
                      rgb(0x6382BF)));
  const test::Image disabled = slider(true, false, ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(80, 10), rgb(0xB8CFE5)));
  EXPECT_TRUE(is_near(disabled.at(80, 11), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(disabled.at(49, 6), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(disabled.at(49, 12), rgb(0xEEEEEE)));

  const auto look = metallook::create_metal_look();
  const auto size = look->slider_thumb_size(text::TextSystem::get_default(),
                                            layout::Orientation::horizontal);
  if (!size.has_value()) {
    FAIL() << "the look names no size";
  }
  EXPECT_EQ(*size, (gfx::Size{15, 16}));
}

TEST(MetalLookTest, PutsTheMarksOfASliderBesideItsThumb) {
  // What is tested: the marks of a slider's bar of 101 x 7, eleven above and
  //   below, and a million of them.
  // Success criteria: 4 long, right outside the room of the thumb,
  //   the first at the left end and the last at the right one; the drawing ends
  //   however many an application asks for.
  // Why it matters: the marks are the scale; one for each of a million would
  //   hang the application.
  const auto marks = [](std::int32_t count) {
    return drawn(101, 30,
                 [count](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   // the bar with the 6 pixels NewGUI adds
                   gfx::Rect around{0, 5, 101, 24};
                   look.draw_slider_hash_marks(context, around, {}, count,
                                               HashMarkLocation::both, {},
                                               layout::Orientation::horizontal);
                   rect = around;
                 });
  };
  const test::Image few = marks(11);
  // the thumb lies from 7 to 23
  for (const std::int32_t y : {3, 6, 23, 26}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(0xA3B8CC)));
    EXPECT_TRUE(is_near(few.at(1, y), rgb(0xEEEEEE)));
    EXPECT_TRUE(is_near(few.at(99, y), rgb(0xEEEEEE)));
    EXPECT_TRUE(is_near(few.at(100, y), rgb(0xA3B8CC)));
  }
  EXPECT_TRUE(is_near(few.at(0, 7), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(few.at(0, 22), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(few.at(5, 24), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(marks(1000000).at(0, 24), rgb(0xA3B8CC)));
}

TEST(MetalLookTest, KeepsTheFocusInsideATab) {
  // What is tested: the selected tab of 60 x 25 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ by a blue line inside the tab, and not in
  //   the 4 pixels next to its page.
  // Why it matters: a line there would look like a part of the page's edge.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const std::int32_t width = level ? 60 : 25;
    const std::int32_t height = level ? 25 : 60;
    const auto tab = [=](ControlStateFlags flags) {
      return drawn(static_cast<float>(width), static_cast<float>(height),
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_active_tab(context, rect, {}, flags,
                                          look::all_borders, side, 0, 0, 0, 1);
                   });
    };
    // the distance from the page's side
    const auto from_page = [=](std::int32_t x, std::int32_t y) {
      switch (side) {
        case look::Border::top:
          return height - 1 - y;
        case look::Border::bottom:
          return y;
        case look::Border::left:
          return width - 1 - x;
        case look::Border::right:
          return x;
      }
      return 0;
    };
    const test::Image rest = tab({});
    const test::Image focused = tab(ControlState::focused);
    int line = 0;
    for (std::int32_t y = 0; y < height; ++y) {
      for (std::int32_t x = 0; x < width; ++x) {
        if (is_near(focused.at(x, y), rest.at(x, y))) {
          continue;
        }
        EXPECT_GE(from_page(x, y), 4) << x << ' ' << y;
        EXPECT_TRUE(is_near(focused.at(x, y), rgb(0x6382BF)));
        ++line;
      }
    }
    // around the label, in the tab without the page's edge
    EXPECT_EQ(line, (2 * (52 + 14)) - 4);
  }
}

TEST(MetalLookTest, FillsTheSelectedTab) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the measured ones, whatever the side: 2 free pixels, a
  //   line, a light one, and the tab's surface; the selected one is blue up to
  //   the page, whose edge has the same color; the other one is as light as the
  //   window and ends at the two lines of the page; both lack a corner.
  // Why it matters: tabs can be at any side of their page; nothing but the
  //   color says which is selected.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(
          40, 40,
          [=](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
            gfx::Rect bar = rect;
            look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                                BorderStyle::fancy, side);
            if (selected) {
              look.draw_active_tab(context, rect, {}, {}, look::all_borders,
                                   side, 1, 1, 0, 2);
            } else {
              look.draw_inactive_tab(context, rect, {}, {}, look::all_borders,
                                     side, 0, 1, 0, 2);
            }
          });
    };
    // the pixel \a depth from the bar's outer edge, in its middle
    const auto at_depth = [side](const test::Image& image, std::int32_t depth) {
      constexpr std::int32_t middle = 20;
      switch (side) {
        case look::Border::top:
          return image.at(middle, depth);
        case look::Border::bottom:
          return image.at(middle, 39 - depth);
        case look::Border::left:
          return image.at(depth, middle);
        case look::Border::right:
          return image.at(39 - depth, middle);
      }
      return Rgba8{};
    };
    for (const bool selected : {true, false}) {
      SCOPED_TRACE(selected);
      const test::Image image = tab(selected);
      const Rgba8 window = rgb(0xEEEEEE);
      const Rgba8 page = rgb(0xC8DDF2);
      const Rgba8 blue = rgb(0x6382BF);
      const Rgba8 light = rgb(0xFFFFFF);
      EXPECT_TRUE(is_near(at_depth(image, 0), window));
      EXPECT_TRUE(is_near(at_depth(image, 1), window));
      EXPECT_TRUE(is_near(at_depth(image, 2), selected ? blue : rgb(0x7A8A99)));
      EXPECT_TRUE(is_near(at_depth(image, 3), light));
      EXPECT_TRUE(is_near(at_depth(image, 4), selected ? page : window));
      EXPECT_TRUE(is_near(at_depth(image, 35), selected ? page : window));
      EXPECT_TRUE(is_near(at_depth(image, 36), selected ? page : blue));
      EXPECT_TRUE(is_near(at_depth(image, 37), selected ? page : light));
      EXPECT_TRUE(is_near(at_depth(image, 38), page));
      EXPECT_TRUE(is_near(at_depth(image, 39), page));
      // where the tab begins, at its outer edge
      const std::int32_t near = 2;
      const std::int32_t far = 37;
      EXPECT_TRUE(is_near(image.at(side == look::Border::right ? far : near,
                                   side == look::Border::bottom ? far : near),
                          window));
    }
  }
}

TEST(MetalLookTest, LaysTheThumbIntoATrough) {
  // What is tested: a scroll bar of 17 x 120 and one of 120 x 17 with a thumb
  //   from 30 to 70, at rest and with nothing to scroll.
  // Success criteria: the measured ones: a line around the window's color, a
  //   light blue one inside it at the left or above, a white one outside at the
  //   other side; the thumb has a blue line, a gradient across the bar and
  //   three lines with a light one beside each; no thumb with nothing to
  //   scroll.
  // Why it matters: the length of the thumb says how much there is to see.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 17 : 120, upright ? 120 : 17,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 16, 70} : gfx::Rect{30, 1, 70, 16};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const test::Image upright = bar(true, {});
  const test::Image across = bar(false, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             std::uint32_t expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), rgb(expected)));
    EXPECT_TRUE(is_near(across.at(along, depth), rgb(expected)));
  };
  expect_at(0, 21, 0x7A8A99);
  expect_at(1, 21, 0xB8CFE5);
  expect_at(8, 21, 0xEEEEEE);
  expect_at(15, 21, 0x7A8A99);
  expect_at(16, 21, 0xFFFFFF);
  expect_at(8, 30, 0x6382BF);
  expect_at(8, 31, 0xB8CFE5);
  expect_at(0, 35, 0x6382BF);
  expect_at(1, 35, 0xB8CFE5);
  expect_at(2, 35, 0xE3ECF5);
  expect_at(4, 35, 0xF9FBFD);
  expect_at(14, 35, 0xBBD1E6);
  expect_at(15, 35, 0x6382BF);
  expect_at(16, 35, 0xFFFFFF);
  expect_at(8, 69, 0x6382BF);
  expect_at(8, 71, 0xEEEEEE);
  // the lines on the thumb
  expect_at(3, 47, 0xEEF4F9);
  expect_at(4, 47, 0x6382BF);
  expect_at(12, 47, 0x6382BF);
  expect_at(5, 48, 0xFFFFFF);
  expect_at(13, 48, 0xFFFFFF);
  expect_at(8, 49, 0x6382BF);
  expect_at(8, 52, 0xFFFFFF);
  const test::Image full = bar(true, ControlState::disabled);
  for (const std::int32_t y : {21, 30, 60, 71, 99}) {
    EXPECT_TRUE(is_near(full.at(8, y), rgb(0xEEEEEE))) << y;
  }
  EXPECT_TRUE(is_near(full.at(0, 60), rgb(0xB8CFE5)));
  EXPECT_TRUE(is_near(full.at(16, 60), rgb(0xEEEEEE)));
  EXPECT_TRUE(metallook::create_metal_look()->has_scroll_bar_arrows());
}

TEST(MetalLookTest, PointsTheButtonsOfAScrollBar) {
  // What is tested: the button at the end of a scroll bar, 15 x 15 inside the
  //   bar's line, in every direction, at rest, pressed and disabled.
  // Success criteria: a box over that line but not towards the bar's middle,
  //   with a dark triangle whose tip lies where it was measured; light blue
  //   when pressed; a light blue triangle and never pressed when disabled.
  // Why it matters: it says where a click scrolls, and that it does.
  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    return drawn(17, 17,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect.inset_by_copy(1, 1), {}, {}, flags,
                       direction, layout::Orientation::vertical, down);
                 });
  };
  struct Place {
    std::int32_t x;
    std::int32_t y;
  };
  struct Tip {
    Direction direction;
    // the triangle's tip, the pixel beyond it, and the bar's outer end
    Place tip;
    Place beyond;
    Place edge;
  };
  const std::vector<Tip> tips{{.direction = Direction::up,
                               .tip = {.x = 8, .y = 6},
                               .beyond = {.x = 8, .y = 5},
                               .edge = {.x = 8, .y = 0}},
                              {.direction = Direction::down,
                               .tip = {.x = 8, .y = 10},
                               .beyond = {.x = 8, .y = 11},
                               .edge = {.x = 8, .y = 16}},
                              {.direction = Direction::left,
                               .tip = {.x = 6, .y = 8},
                               .beyond = {.x = 5, .y = 8},
                               .edge = {.x = 0, .y = 8}},
                              {.direction = Direction::right,
                               .tip = {.x = 10, .y = 8},
                               .beyond = {.x = 11, .y = 8},
                               .edge = {.x = 16, .y = 8}}};
  for (const Tip& tip : tips) {
    SCOPED_TRACE(static_cast<int>(tip.direction));
    const auto expect_colors = [&tip](const test::Image& image,
                                      std::uint32_t sign, std::uint32_t box,
                                      std::uint32_t line) {
      EXPECT_TRUE(is_near(image.at(tip.tip.x, tip.tip.y), rgb(sign)));
      EXPECT_TRUE(is_near(image.at(tip.beyond.x, tip.beyond.y), rgb(box)));
      EXPECT_TRUE(is_near(image.at(tip.edge.x, tip.edge.y), rgb(line)));
    };
    expect_colors(end(tip.direction, {}, false), 0x333333, 0xEEEEEE, 0x7A8A99);
    expect_colors(end(tip.direction, {}, true), 0x333333, 0xB8CFE5, 0x7A8A99);
    expect_colors(end(tip.direction, ControlState::disabled, true), 0xB8CFE5,
                  0xEEEEEE, 0xB8CFE5);
  }
}

// Where the pixels of an image are that differ from the window.
struct Balance {
  int count = 0;
  int right = 0;  // how many more right of the middle than left of it
  int below = 0;  // how many more below the middle than above it
};

Balance balance_of(const test::Image& image, std::int32_t width,
                   std::int32_t height) {
  const auto side = [](std::int32_t at, std::int32_t size) {
    const std::int32_t middle = size / 2;
    return static_cast<int>(at > middle) - static_cast<int>(at < middle);
  };
  Balance balance;
  for (std::int32_t y = 0; y < height; y++) {
    for (std::int32_t x = 0; x < width; x++) {
      if (!is_near(image.at(x, y), rgb(0xEEEEEE))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

TEST(MetalLookTest, PointsTrianglesWhereAsked) {
  // What is tested: draw_arrow_shape() in all eight directions in an area of
  //   21 x 21, and downwards in one 3 wide; downwards on the color of the
  //   window, as beside a color.
  // Success criteria: a dark triangle whose base, which has more pixels, lies
  //   on the side the arrow does not point to; an arrow into a corner has more
  //   of them there; in the narrow area it is as large.
  // Why it matters: a menu whose triangle points elsewhere misleads, and the
  //   button beside a color is that narrow, where only a dot would be left.
  using Direction = look::ArrowDirection;
  const auto image_of = [](std::int32_t width, Direction direction) {
    return drawn(static_cast<float>(width), 21,
                 [direction](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_arrow_shape(context, rect, {}, direction, {}, 1);
                 });
  };
  const auto arrow = [&](std::int32_t width, Direction direction) {
    return balance_of(image_of(width, direction), width, 21);
  };
  EXPECT_TRUE(is_near(image_of(21, Direction::down).at(10, 10), rgb(0x333333)));
  EXPECT_LT(arrow(21, Direction::down).below, 0);
  EXPECT_GT(arrow(21, Direction::up).below, 0);
  EXPECT_LT(arrow(21, Direction::right).right, 0);
  EXPECT_GT(arrow(21, Direction::left).right, 0);
  EXPECT_LT(arrow(21, Direction::left_up).below, 0);
  EXPECT_LT(arrow(21, Direction::left_up).right, 0);
  EXPECT_LT(arrow(21, Direction::right_up).below, 0);
  EXPECT_GT(arrow(21, Direction::right_up).right, 0);
  EXPECT_GT(arrow(21, Direction::right_down).below, 0);
  EXPECT_GT(arrow(21, Direction::right_down).right, 0);
  EXPECT_GT(arrow(21, Direction::left_down).below, 0);
  EXPECT_LT(arrow(21, Direction::left_down).right, 0);
  // NewGUI gives the color the button stands on
  const test::Image beside_color =
      drawn(21, 21,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_arrow_shape(context, rect, color(0xEEEEEE),
                                    Direction::down, {}, 1);
            });
  EXPECT_TRUE(is_near(beside_color.at(10, 10), rgb(0x333333)));
  // the three pixels it leaves of rows of 8, 6, 4 and 2
  EXPECT_EQ(arrow(3, Direction::down).count, 11);
}

TEST(MetalLookTest, KeepsTheSignsOfADarkWindowVisible) {
  // What is tested: the triangle in the dark palette.
  // Success criteria: it is much lighter than the window.
  // Why it matters: a dark triangle on a dark window cannot be seen;
  //   then nothing would say that a button has a menu.
  const look::Palette palette = metallook::metal_palette(true);
  const gfx::Rect area{0, 0, 21, 21};
  gfx::Canvas canvas(area);
  canvas.fill_rect(area, {.color = palette.get(ColorRole::panel_background)});
  const gfx::extension::Caps caps;
  look::DrawContext context{.canvas = canvas,
                            .caps = caps,
                            .palette = palette,
                            .text = text::TextSystem::get_default(),
                            .scale = 1};
  gfx::Rect rect = area;
  metallook::create_metal_look()->draw_arrow_shape(
      context, rect, {}, look::ArrowDirection::down, {}, 1);
  gfx::SkiaBackend backend;
  const auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    FAIL() << image.error().message;
  }
  EXPECT_GT(image->at(10, 10).g, image->at(1, 1).g + 80);
}

TEST(MetalLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 20 with a
  //   line below, and an open title in it.
  // Success criteria: the measured ones: a surface from white to light gray
  //   with a line below it; the open title is blue with a line at the left and
  //   above and a light one at the right, the look names the usual color for
  //   its text.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 20,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_border(context, rect, {}, BorderStyle::plain, {},
                                    look::Border::bottom);
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{4, 1, 40, 17};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  const test::Image closed = bar(false);
  EXPECT_TRUE(is_near(closed.at(22, 0), rgb(0xFEFEFE)));
  EXPECT_TRUE(is_near(closed.at(22, 18), rgb(0xDBDBDB)));
  EXPECT_TRUE(is_near(closed.at(22, 19), rgb(0xCCCCCC)));
  EXPECT_LT(closed.at(22, 14).g, closed.at(22, 4).g);
  const test::Image open = bar(true);
  // the title lies from (4, 1) to (40, 17)
  EXPECT_TRUE(is_near(open.at(22, 1), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(open.at(4, 8), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(open.at(22, 2), rgb(0xA3B8CC)));
  EXPECT_TRUE(is_near(open.at(22, 16), rgb(0xA3B8CC)));
  EXPECT_TRUE(is_near(open.at(39, 8), rgb(0xFFFFFF)));
  EXPECT_EQ(metallook::create_metal_look()->menu_bar_item_text_color(
                metallook::metal_palette(false)),
            color(0x333333));
}

TEST(MetalLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 18, the mark of
  //   an item, and the triangle of a selected one with a submenu; the room for
  //   a shadow.
  // Success criteria: the measured ones: a blue line around the menu and a
  //   light one inside it at the left and above; the item is a bar from line to
  //   line with a blue line above and a light one below; a small check box and
  //   a dark triangle on it; there is no shadow.
  // Why it matters: the selected item is what a click chooses.
  const gfx::Color text = color(0x333333);
  const test::Image image =
      drawn(66, 60,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{0, 20, 66, 38};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {0, 20, 21, 38}, text, {});
              gfx::Rect arrow{53, 23, 65, 35};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, 1);
            });
  for (const auto& [x, y, expected] :
       std::vector<std::tuple<std::int32_t, std::int32_t, std::uint32_t>>{
           {33, 0, 0x6382BF},
           {33, 1, 0xFFFFFF},
           {33, 2, 0xEEEEEE},
           {33, 59, 0x6382BF},
           {0, 10, 0x6382BF},
           {1, 10, 0xFFFFFF},
           {64, 10, 0xEEEEEE},
           {65, 10, 0x6382BF},
           {33, 19, 0xEEEEEE},
           {33, 20, 0x6382BF},
           {33, 21, 0xA3B8CC},
           {33, 36, 0xA3B8CC},
           {33, 37, 0xFFFFFF},
           {33, 38, 0xEEEEEE},
           {0, 25, 0x6382BF},
           {1, 25, 0xA3B8CC},
           {64, 25, 0xA3B8CC},
           // the small check box and its mark
           {5, 28, 0x7A8A99},
           {14, 28, 0x7A8A99},
           {10, 24, 0x7A8A99},
           {10, 33, 0x7A8A99},
           {6, 28, 0x333333},
           {11, 26, 0x333333}}) {
    EXPECT_TRUE(is_near(image.at(x, y), rgb(expected))) << x << ' ' << y;
  }
  int arrow = 0;
  for (std::int32_t y = 20; y < 38; y++) {
    for (std::int32_t x = 50; x < 64; x++) {
      arrow += is_near(image.at(x, y), rgb(0x333333)) ? 1 : 0;
    }
  }
  // the pixels of the measured one
  EXPECT_EQ(arrow, 20);
  EXPECT_EQ(metallook::create_metal_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(MetalLookTest, DropDownsEndInAButton) {
  // What is tested: a drop-down of widgets::MenuField of 100 x 26 at rest, with
  //   the focus and disabled.
  // Success criteria: the measured ones: a line, a light blue one inside it,
  //   and at the right end a button with a triangle; blue behind the text with
  //   the focus; a gray line and a light blue triangle when disabled.
  // Why it matters: the button and its triangle are what tells it from a text
  //   field.
  const auto field = [](ControlStateFlags flags) {
    return drawn(100, 26,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   gfx::Rect bar = rect.inset_by_copy(2, 2);
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   look.draw_menu_field_background(context, bar, base, true,
                                                   flags);
                 });
  };
  const test::Image rest = field({});
  EXPECT_TRUE(is_near(rest.at(30, 0), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(rest.at(30, 1), rgb(0xB8CFE5)));
  EXPECT_TRUE(is_near(rest.at(30, 2), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(rest.at(30, 24), rgb(0xB8CFE5)));
  EXPECT_TRUE(is_near(rest.at(30, 25), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(rest.at(0, 13), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(rest.at(99, 13), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(rest.at(79, 13), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(rest.at(80, 13), rgb(0x7A8A99)));
  EXPECT_GT(rest.at(90, 8).r, 0xF8);
  int arrow = 0;
  for (std::int32_t y = 2; y < 24; y++) {
    for (std::int32_t x = 81; x < 98; x++) {
      arrow += is_near(rest.at(x, y), rgb(0x333333)) ? 1 : 0;
    }
  }
  // the pixels of the measured triangle
  EXPECT_EQ(arrow, 30);
  EXPECT_TRUE(is_near(field(ControlState::focused).at(30, 13), rgb(0xA3B8CC)));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(30, 0), rgb(0x999999)));
  EXPECT_TRUE(is_near(disabled.at(80, 13), rgb(0x999999)));
  EXPECT_TRUE(is_near(disabled.at(84, 5), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(disabled.at(89, 13), rgb(0xB8CFE5)));
}

TEST(MetalLookTest, SpinnerButtonsAnswerTheMouse) {
  // What is tested: a spinner's button of 20 x 22 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled; the area it leaves for its sign.
  // Success criteria: a box with a line, which is twice as thick at the left
  //   and above in both ways of pressing but not when disabled; the sign's area
  //   is what is inside.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect sign{};
  const auto spinner = [&sign](ControlStateFlags flags) {
    return drawn(20, 22,
                 [flags, &sign](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::all_borders);
                   sign = rect;
                 });
  };
  const Rgba8 line = rgb(0x7A8A99);
  EXPECT_TRUE(is_near(spinner({}).at(10, 0), line));
  EXPECT_TRUE(is_near(spinner({}).at(10, 1), rgb(0xEEEEEE)));
  EXPECT_EQ(sign, (gfx::Rect{1, 1, 19, 21}));
  for (const ControlState held :
       {ControlState::activated, ControlState::clicked}) {
    const test::Image image = spinner(held);
    EXPECT_TRUE(is_near(image.at(10, 1), line));
    EXPECT_TRUE(is_near(image.at(1, 10), line));
    EXPECT_TRUE(is_near(image.at(18, 10), rgb(0xEEEEEE)));
  }
  EXPECT_TRUE(is_near(
      spinner(ControlState::activated | ControlState::disabled).at(10, 1),
      rgb(0xEEEEEE)));
}

TEST(MetalLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 21 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the measured ones: white inside a line, and a light line
  //   outside it at the right and below, which a disabled one lacks; the line
  //   is blue with the focus and red when invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t line = 0x7A8A99;
    std::uint32_t outside = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus", .flags = ControlState::focused, .line = 0x6382BF},
      {.name = "disabled",
       .flags = ControlState::disabled | ControlState::invalid,
       .line = 0xB8CFE5,
       .outside = 0xEEEEEE},
      {.name = "invalid", .flags = ControlState::invalid, .line = 0xB00020}};
  const auto look = metallook::create_metal_look();
  const look::Palette palette = metallook::metal_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 21,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(image.at(50, 18), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(image.at(50, 19), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(98, 10), rgb(check.line)));
    EXPECT_TRUE(is_near(image.at(50, 20), rgb(check.outside)));
    EXPECT_TRUE(is_near(image.at(99, 10), rgb(check.outside)));
    EXPECT_TRUE(is_near(image.at(0, 20), rgb(0xEEEEEE)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(0xFFFFFF)));
  }
}

TEST(MetalLookTest, FramesGroupsWithALine) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: the measured light blue line; the content begins inside
  // it. Why it matters: the frame is what holds the controls of a group
  // together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), rgb(0xB8CFE5)));
  EXPECT_TRUE(is_near(group.at(30, 1), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(group.at(58, 20), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(group.at(59, 20), rgb(0xB8CFE5)));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);
}

TEST(MetalLookTest, LabelsOfButtonsAndGroupsAreBold) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: buttons and groups are bold, as Metal's labels are, and
  //   titles of columns plain, whether a list is sorted by them or not; the
  //   look wants the desktop's font.
  // Why it matters: a title that only becomes bold when chosen would move the
  //   others; without the font of its settings a program stands out on the
  //   desktop.
  const auto look = metallook::create_metal_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(metallook::metal_palette(false)),
            color(0x333333));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(MetalLookTest, FillsSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is light blue from edge to edge, its text
  //   stays dark; the mouse marks nothing; every list is white, the sidebars
  //   too.
  // Why it matters: the selection is what the next command acts on.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = metallook::create_metal_look();
  const look::Palette palette = metallook::metal_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    const test::Image image = row(kind, selected);
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(0xB8CFE5)));
    EXPECT_TRUE(is_near(image.at(0, 10), rgb(0xB8CFE5)));
    EXPECT_TRUE(is_near(image.at(99, 21), rgb(0xB8CFE5)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 0), rgb(0xEEEEEE)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0x333333));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x333333));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(MetalLookTest, TurnsTheHandleOfATree) {
  // What is tested: the sign of an open and of a closed row in 16 x 16.
  // Success criteria: a blue ring with an empty middle, whose tail goes down
  //   when open and to the right when closed.
  // Why it matters: where the tail points is what says whether a row has more
  //   to show.
  const auto latch = [](bool expanded) {
    return drawn(16, 16,
                 [expanded](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_latch(context, rect, {}, expanded, {},
                                        look::ListKind::outline);
                 });
  };
  const Rgba8 blue = rgb(0x6382BF);
  const Rgba8 below = rgb(0xEEEEEE);
  for (const bool expanded : {true, false}) {
    SCOPED_TRACE(expanded);
    const test::Image image = latch(expanded);
    EXPECT_TRUE(is_near(image.at(8, 13), expanded ? blue : below));
    EXPECT_TRUE(is_near(image.at(13, 8), expanded ? below : blue));
    // the ring is round: its outermost pixel is not full
    EXPECT_TRUE(is_near(image.at(5, 7), blue, 12));
    // the hole is round and only two pixels wide
    EXPECT_GT(image.at(7, 7).r, 0xB0);
  }
}

TEST(MetalLookTest, ColumnTitlesAreBoxes) {
  // What is tested: the title of a column of 80 x 17 at rest and pressed, and
  //   the lines between two titles and below them.
  // Success criteria: the measured box: light lines at the left and above,
  // darker
  //   ones at the right and below; light blue when pressed; the darker lines
  //   between two and below.
  // Why it matters: a click on it sorts the list, and nothing but the line and
  //   the answer to the click says so.
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 17,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  EXPECT_TRUE(is_near(title({}).at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(title({}).at(40, 8), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(title({}).at(40, 16), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 8), rgb(0xB8CFE5)));
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 3,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 1), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(0x7A8A99)));
  EXPECT_TRUE(is_near(beside.at(2, 0), rgb(0x7A8A99)));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 1), rgb(0xEEEEEE)));
  EXPECT_TRUE(is_near(below.at(1, 2), rgb(0x7A8A99)));
}

TEST(MetalLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: the measured 25, 24, 25 and 13 pixels and 32 x 16 times
  //   the font's size over 12, rounded; text fields have room for their line
  //   inside the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = metallook::create_metal_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(25 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(24 * factor));
  EXPECT_GE(height(look::ControlKind::text_control), std::round(20 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(25 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(32 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(MetalLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = metallook::create_metal_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = metallook::metal_palette(false);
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
