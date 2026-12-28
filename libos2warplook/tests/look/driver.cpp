// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libos2warplook/os2_warp_look.hpp>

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
test::Image drawn(float width, float height, const Drawing& draw) {
  const look::Palette palette = os2warplook::os2_warp_palette(false);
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
  draw(*os2warplook::create_os2_warp_look(), context, rect);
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
  return drawn(80, 26,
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

TEST(Os2WarpLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_os2_warp_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "os2-warp",
  //   the name "OS/2 Warp" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(os2warplook::register_os2_warp_look(registry).has_value());
  const auto again = os2warplook::register_os2_warp_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(os2warplook::os2_warp_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "os2-warp");
  EXPECT_EQ(info.display_name, "OS/2 Warp");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(Os2WarpLookTest, SuppliesTheColorsOfOs2) {
  // What is tested: os2_warp_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the measured colors of windows, fields, menus, lists,
  //   selections, title bars and tool tips; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = os2warplook::os2_warp_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xCCCCCC},
        Expected{.role = ColorRole::panel_text, .color = 0x0000AA},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x808080},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xCCCCCC},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x2B00AA},
        Expected{.role = ColorRole::status_bar, .color = 0x0000AA},
        Expected{.role = ColorRole::window_tab, .color = 0x2B00AA},
        Expected{.role = ColorRole::window_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0x808080},
        Expected{.role = ColorRole::window_inactive_text, .color = 0xCCCCCC},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xFFFFCC}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      os2warplook::create_os2_warp_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(Os2WarpLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text; windows are darker than their text.
  // Why it matters: these colors are the look's own; no original vouches for
  //   them.
  const look::Palette palette = os2warplook::os2_warp_palette(true);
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
        std::pair{ColorRole::window_inactive_text,
                  ColorRole::window_inactive_tab},
        std::pair{ColorRole::list_selected_item_text,
                  ColorRole::list_selected_background}}) {
    SCOPED_TRACE(static_cast<int>(text));
    EXPECT_GT(luminance(text), luminance(below));
    EXPECT_GE((luminance(text) + 0.05F) / (luminance(below) + 0.05F), 4.5F);
  }
}

TEST(Os2WarpLookTest, FollowsAnotherAccent) {
  // What is tested: os2_warp_palette() with a green accent, with a
  //   yellow one and with an invalid one.
  // Success criteria: the title bar, selected menu items and progress bars are
  //   the green; windows, menus and selected rows stay; text on the yellow is
  //   black; the invalid color (a NaN) gives the blue of OS/2.
  // Why it matters: white text on yellow could not be read, a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette own = os2warplook::os2_warp_palette(false);
  const look::Palette palette = os2warplook::os2_warp_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::window_tab, ColorRole::menu_selected_background,
        ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::list_selected_background}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }
  EXPECT_EQ(os2warplook::os2_warp_palette(false, color(0xF9E440))
                .get(ColorRole::menu_selected_item_text),
            color(0x000000));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      os2warplook::os2_warp_palette(false, broken).get(ColorRole::window_tab),
      color(0x2B00AA));
}

TEST(Os2WarpLookTest, DrawsButtonsAsOs2) {
  // What is tested: a button of 80 x 26 in every state: the two lines around
  //   it, the two of its edge, and the surface.
  // Success criteria: the measured colors: white and gray around it, white
  //   below; a raised edge of two lines, white above and gray below, the other
  //   way round when pressed or on; two black lines around the default button
  //   and the one with the focus; everything paler when disabled; the mouse
  //   changes nothing.
  // Why it matters: the edges are all that tells a button from the window, and
  //   whether it is down.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    bool sunken = false;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "hover", .flags = ControlState::hover},
      {.name = "pressed", .flags = ControlState::clicked, .sunken = true},
      {.name = "on", .flags = ControlState::activated, .sunken = true}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    const Rgba8 upper = rgb(check.sunken ? 0x808080 : 0xFFFFFF);
    const Rgba8 lower = rgb(check.sunken ? 0xFFFFFF : 0x808080);
    EXPECT_TRUE(is_near(image.at(40, 0), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(image.at(40, 1), rgb(0x808080)));
    EXPECT_TRUE(is_near(image.at(40, 24), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(image.at(40, 25), rgb(0xFFFFFF)));
    for (const std::int32_t line : {2, 3}) {
      EXPECT_TRUE(is_near(image.at(40, line), upper));
      EXPECT_TRUE(is_near(image.at(line, 13), upper));
      EXPECT_TRUE(is_near(image.at(79 - line, 13), lower));
      EXPECT_TRUE(is_near(image.at(40, 25 - line), lower));
    }
    EXPECT_TRUE(is_near(image.at(40, 13), rgb(0xCCCCCC)));
  }

  for (const ControlState state :
       {ControlState::default_button, ControlState::focused}) {
    const test::Image standard = button(state);
    EXPECT_TRUE(is_near(standard.at(40, 0), rgb(0x000000)));
    EXPECT_TRUE(is_near(standard.at(40, 1), rgb(0x000000)));
    EXPECT_TRUE(is_near(standard.at(40, 2), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(standard.at(40, 23), rgb(0x808080)));
    EXPECT_TRUE(is_near(standard.at(40, 24), rgb(0x000000)));
  }
  const test::Image disabled = button(ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(40, 0), rgb(0xE6E6E6)));
  EXPECT_TRUE(is_near(disabled.at(40, 1), rgb(0xA6A6A6)));
}

TEST(Os2WarpLookTest, DotsTheFocus) {
  // What is tested: a button with the focus, and one that is disabled too.
  // Success criteria: every other pixel inside the edge is black; nothing on
  //   the disabled one.
  // Why it matters: who works with the keyboard sees by it alone where a key
  //   goes.
  const test::Image focused = button(ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(5, 5), rgb(0x000000)));
  EXPECT_TRUE(is_near(focused.at(6, 5), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(focused.at(7, 5), rgb(0x000000)));
  EXPECT_TRUE(is_near(focused.at(5, 7), rgb(0x000000)));
  EXPECT_TRUE(is_near(focused.at(7, 20), rgb(0x000000)));
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(5, 5),
              rgb(0xCCCCCC)));
}

TEST(Os2WarpLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, one line of light above
  //   under the mouse, one in the shade when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xCCCCCC);
  EXPECT_TRUE(is_near(button(flat).at(40, 0), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 0),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 0), rgb(0x808080)));
}

TEST(Os2WarpLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 17, off, on, between on and
  //   off, pressed and disabled: their edges and their middle.
  // Success criteria: a raised box of the window's color in a sunken line,
  // which
  //   is sunken while pressed; a black sign when on, a gray one when disabled,
  //   a gray square between on and off.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return drawn(17, 17,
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
  // the box lies 2 inside the square; its check mark crosses (8, 11)
  const test::Image off_box = mark(false, {});
  EXPECT_TRUE(is_near(off_box.at(8, 2), rgb(0x808080)));
  EXPECT_TRUE(is_near(off_box.at(8, 3), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(off_box.at(8, 11), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(off_box.at(8, 13), rgb(0x808080)));
  EXPECT_TRUE(is_near(off_box.at(8, 14), rgb(0xFFFFFF)));
  const test::Image on_box = mark(false, on);
  EXPECT_TRUE(is_near(on_box.at(8, 10), rgb(0x000000), 40));
  // over the box's edge, which it crosses at the right
  EXPECT_TRUE(is_near(on_box.at(12, 2), rgb(0x000000)));
  EXPECT_TRUE(is_near(on_box.at(5, 5), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(mark(false, on | ControlState::disabled).at(8, 10),
                      rgb(0x666666), 20));
  EXPECT_TRUE(is_near(mark(false, ControlState::partially_activated).at(5, 5),
                      rgb(0x666666)));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::clicked).at(8, 3), rgb(0x808080)));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::clicked).at(8, 13), rgb(0xFFFFFF)));

  EXPECT_TRUE(is_near(mark(true, {}).at(8, 8), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(mark(true, on).at(8, 8), rgb(0x000000)));
  EXPECT_TRUE(is_near(mark(true, on).at(4, 8), rgb(0xCCCCCC)));
  EXPECT_TRUE(
      is_near(mark(true, on | ControlState::disabled).at(8, 8), rgb(0x666666)));
  EXPECT_TRUE(
      is_near(mark(true, ControlState::focused).at(0, 0), rgb(0x000000)));
}

TEST(Os2WarpLookTest, ColorsLabels) {
  // What is tested: a label drawn by each of the four ways a look has: with the
  //   panel's color, with another one, disabled, and a control's label without
  //   a color.
  // Success criteria: drawn once each; black instead of the panel's blue, the
  //   other color as given, gray when disabled, black for the control.
  // Why it matters: in OS/2 only labels that stand alone are blue; NewGUI gives
  //   the same color to those of tabs. Gray is how one sees that a control
  //   cannot be used.
  const OneGlyphText text;
  const look::Palette palette = os2warplook::os2_warp_palette(false);
  const gfx::Color blue = palette.get(ColorRole::panel_text);
  const gfx::Color white = color(0xFFFFFF);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = os2warplook::create_os2_warp_look();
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
      {.name = "tab", .flags = {}, .ink = &blue, .expected = 0x000000},
      {.name = "own color", .flags = {}, .ink = &white, .expected = 0xFFFFFF},
      {.name = "disabled",
       .flags = ControlState::disabled,
       .ink = &blue,
       .expected = 0x666666},
      {.name = "control",
       .flags = ControlState::is_control,
       .ink = nullptr,
       .expected = 0x000000}};
  for (int way = 0; way < 4; way++) {
    for (const Case& check : cases) {
      SCOPED_TRACE(testing::Message() << way << ' ' << check.name);
      const std::vector<Rgba8> runs = written(way, check.flags, check.ink);
      ASSERT_EQ(runs.size(), 1U);
      EXPECT_TRUE(is_near(runs[0], rgb(check.expected)));
    }
  }
}

TEST(Os2WarpLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xCCCCCC)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(Os2WarpLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 34 x 16, off and on.
  // Success criteria: off, the raised thumb is the left half and the field
  //   beside it white; on, the thumb is the right half and the field blue.
  // Why it matters: NewGUI has this control and OS/2 had not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(34, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(9, 8), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(off.at(25, 8), rgb(0xFFFFFF)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(9, 8), rgb(0x2B00AA)));
  EXPECT_TRUE(is_near(on.at(25, 8), rgb(0xCCCCCC)));
}

TEST(Os2WarpLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 100 x 16 filled to 40, and one whose
  //   position lies beyond its end.
  // Success criteria: the shaft of a slider, 8 high in the middle: three dark
  //   lines above, the color without gaps up to the position and the window's
  //   after it, a light line below; the color never leaves the shaft.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position) {
    return drawn(100, 16,
                 [position](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(0x0000AA),
                                        position);
                 });
  };
  const test::Image part = progress(40);
  EXPECT_TRUE(is_near(part.at(20, 3), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(part.at(20, 4), rgb(0x808080)));
  EXPECT_TRUE(is_near(part.at(20, 6), rgb(0x808080)));
  EXPECT_TRUE(is_near(part.at(2, 8), rgb(0x808080)));
  EXPECT_TRUE(is_near(part.at(3, 8), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(39, 8), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(part.at(40, 8), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(part.at(20, 11), rgb(0xFFFFFF)));
  const test::Image full = progress(1e6F);
  EXPECT_TRUE(is_near(full.at(97, 8), rgb(0x0000AA)));
  EXPECT_TRUE(is_near(full.at(98, 8), rgb(0x808080)));
}

TEST(Os2WarpLookTest, FillsSlidersOnlyWhenAsked) {
  // What is tested: a slider's bar of 100 x 21 with the look's color, and with
  //   another one before the thumb at 40 percent, horizontal and vertical.
  // Success criteria: a shaft of 8 pixels in the middle, three dark lines
  // above,
  //   a dark and a white one below; the color shows in it before the position,
  //   from below when vertical.
  // Why it matters: an application that asks for the color wants its user to
  //   see it.
  const auto slider = [](bool horizontal, bool filled) {
    return drawn(
        horizontal ? 100 : 21, horizontal ? 21 : 100,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(context, rect, {},
                               filled ? color(0x00FF00) : bar, bar, 0.4F, {},
                               horizontal ? layout::Orientation::horizontal
                                          : layout::Orientation::vertical);
        });
  };
  const test::Image plain = slider(true, false);
  EXPECT_TRUE(is_near(plain.at(20, 5), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(plain.at(20, 6), rgb(0x808080)));
  EXPECT_TRUE(is_near(plain.at(20, 8), rgb(0x808080)));
  EXPECT_TRUE(is_near(plain.at(20, 10), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(plain.at(20, 12), rgb(0x808080)));
  EXPECT_TRUE(is_near(plain.at(20, 13), rgb(0xFFFFFF)));
  const test::Image across = slider(true, true);
  EXPECT_TRUE(is_near(across.at(20, 10), rgb(0x00FF00)));
  EXPECT_FALSE(is_near(across.at(60, 10), rgb(0x00FF00)));
  const test::Image upright = slider(false, true);
  EXPECT_TRUE(is_near(upright.at(10, 80), rgb(0x00FF00)));
  EXPECT_FALSE(is_near(upright.at(10, 40), rgb(0x00FF00)));
}

TEST(Os2WarpLookTest, DrawsTheThumbOfASlider) {
  // What is tested: a slider's thumb of 8 x 12, horizontal and vertical, at
  // rest
  //   and with the focus, and the size the look gives for it.
  // Success criteria: a raised bar that is longer across the shaft, with a dark
  //   and a light line in its middle; with the focus its lower right side and
  //   the line are black.
  // Why it matters: the line shows the value on the scale, the black which
  //   slider the keys move.
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto look = os2warplook::create_os2_warp_look();
  for (const auto orientation :
       {layout::Orientation::horizontal, layout::Orientation::vertical}) {
    SCOPED_TRACE(static_cast<int>(orientation));
    const bool horizontal = orientation == layout::Orientation::horizontal;
    const auto size = look->slider_thumb_size(system, orientation);
    if (!size.has_value()) {
      FAIL() << "the look names no size";
    }
    EXPECT_EQ(size->w < size->h, horizontal);
    const auto draw = [&](ControlStateFlags flags) {
      return drawn(horizontal ? 8 : 12, horizontal ? 12 : 8,
                   [=](const look::ControlLook& given,
                       look::DrawContext& context, gfx::Rect& rect) {
                     given.draw_slider_thumb(context, rect, {}, flags,
                                             orientation);
                   });
    };
    // \a along the shaft, \a depth across it
    const auto at = [horizontal](const test::Image& image, std::int32_t along,
                                 std::int32_t depth) {
      return horizontal ? image.at(along, depth) : image.at(depth, along);
    };
    const test::Image thumb = draw({});
    EXPECT_TRUE(is_near(at(thumb, 0, 5), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(at(thumb, 1, 5), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(at(thumb, 2, 5), rgb(0xCCCCCC)));
    EXPECT_TRUE(is_near(at(thumb, 3, 5), rgb(0x808080)));
    EXPECT_TRUE(is_near(at(thumb, 4, 5), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(at(thumb, 5, 5), rgb(0xCCCCCC)));
    EXPECT_TRUE(is_near(at(thumb, 7, 5), rgb(0x808080)));
    EXPECT_TRUE(is_near(at(thumb, 4, 11), rgb(0x808080)));
    const test::Image focused = draw(ControlState::focused);
    EXPECT_TRUE(is_near(at(focused, 3, 5), rgb(0x000000)));
    EXPECT_TRUE(is_near(at(focused, 7, 5), rgb(0x000000)));
    EXPECT_TRUE(is_near(at(focused, 4, 11), rgb(0x000000)));
  }
}

TEST(Os2WarpLookTest, CarvesTheMarksOfASlider) {
  // What is tested: the marks of a slider of 101 x 30, eleven above and below,
  //   and a million of them.
  // Success criteria: 6 long, a dark line and a light one beside it, the first
  //   at the left end and the last at the right one; the drawing ends however
  //   many an application asks for.
  // Why it matters: the marks are the scale; one for each of a million would
  //   hang the application.
  const auto marks = [](std::int32_t count) {
    return drawn(101, 30,
                 [count](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_slider_hash_marks(context, rect, {}, count,
                                               HashMarkLocation::both, {},
                                               layout::Orientation::horizontal);
                 });
  };
  const test::Image few = marks(11);
  for (const std::int32_t y : {0, 5, 24, 29}) {
    EXPECT_TRUE(is_near(few.at(0, y), rgb(0x808080)));
    EXPECT_TRUE(is_near(few.at(1, y), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(few.at(99, y), rgb(0x808080)));
    EXPECT_TRUE(is_near(few.at(100, y), rgb(0xFFFFFF)));
  }
  EXPECT_TRUE(is_near(few.at(0, 6), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(few.at(5, 0), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(marks(1000000).at(0, 0), rgb(0x808080)));
}

TEST(Os2WarpLookTest, KeepsTheDotsOfTheFocusInsideATab) {
  // What is tested: the selected tab of 60 x 24 with and without the focus, at
  //   each side of a tab view.
  // Success criteria: the two differ in black dots only, and only where the tab
  //   without the focus has its own color.
  // Why it matters: the sides of a tab are slanted; dots in the corners of its
  //   rectangle would lie on its edge and beside it.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    const std::int32_t width = level ? 60 : 24;
    const std::int32_t height = level ? 24 : 60;
    const auto tab = [=](ControlStateFlags flags) {
      return drawn(static_cast<float>(width), static_cast<float>(height),
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     look.draw_active_tab(context, rect, {}, flags,
                                          look::all_borders, side, 0, 0, 0, 1);
                   });
    };
    const test::Image rest = tab({});
    const test::Image focused = tab(ControlState::focused);
    int dots = 0;
    for (std::int32_t y = 0; y < height; ++y) {
      for (std::int32_t x = 0; x < width; ++x) {
        if (is_near(focused.at(x, y), rest.at(x, y))) {
          continue;
        }
        ++dots;
        EXPECT_TRUE(is_near(focused.at(x, y), rgb(0x000000)));
        EXPECT_TRUE(is_near(rest.at(x, y), rgb(0x55DBFF))) << x << ' ' << y;
      }
    }
    EXPECT_GT(dots, 40);
  }
}

TEST(Os2WarpLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: the color of its place, slanted sides, light where the
  //   tab begins and dark where it ends; the other tab is a pixel lower; the
  //   page's edge goes on below it, while the selected one reaches over it into
  //   the page.
  // Why it matters: tabs can be at any side of their page; a line at the wrong
  //   side would close the selected tab.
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
    const Rgba8 window = rgb(0xCCCCCC);
    const bool lit = side == look::Border::top || side == look::Border::left;
    const Rgba8 outer = rgb(lit ? 0xFFFFFF : 0x808080);
    for (const bool selected : {true, false}) {
      SCOPED_TRACE(selected);
      const test::Image image = tab(selected);
      const Rgba8 own = rgb(selected ? 0x80DBAA : 0x55DBFF);
      const std::int32_t edge = selected ? 0 : 1;
      EXPECT_TRUE(is_near(at_depth(image, edge, 20), outer));
      EXPECT_TRUE(is_near(at_depth(image, 0, 20), selected ? outer : window));
      EXPECT_TRUE(is_near(at_depth(image, edge, 0), window));
      EXPECT_TRUE(is_near(at_depth(image, edge, 39), window));
      EXPECT_TRUE(is_near(at_depth(image, 17, 20), own));
      EXPECT_TRUE(is_near(at_depth(image, 33, 38), rgb(0x808080), 40));
      // the page's edge, and what is below it
      EXPECT_TRUE(is_near(at_depth(image, 35, 20), selected ? own : outer));
      EXPECT_TRUE(is_near(at_depth(image, 38, 20), selected ? own : window));
      EXPECT_TRUE(is_near(at_depth(image, 38, 39), rgb(0x808080)));
    }
  }
}

TEST(Os2WarpLookTest, DrawsTheScrollBarWithItsButtons) {
  // What is tested: a scroll bar of 14 x 100 and one of 100 x 14 with a thumb
  //   from 20 to 60, at rest and with nothing to scroll, and a button at its
  //   end in every direction, at rest, pressed and disabled.
  // Success criteria: a sunken bar that is a little darker than the window, in
  //   it a raised thumb with six black lines and white ones between them, none
  //   with nothing to scroll; black arrows of 6 x 3 in the middle, a pixel
  //   further when pressed, gray when disabled.
  // Why it matters: a thumb over a bar that does nothing would mislead.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 14 : 100, upright ? 100 : 14,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 20, 13, 60} : gfx::Rect{20, 1, 60, 13};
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
  expect_at(0, 10, 0x808080);
  expect_at(1, 10, 0x808080);
  expect_at(7, 10, 0xC0C0C0);
  expect_at(13, 10, 0xFFFFFF);
  expect_at(0, 40, 0x808080);
  expect_at(1, 40, 0xFFFFFF);
  expect_at(2, 40, 0xFFFFFF);
  expect_at(4, 40, 0xCCCCCC);
  expect_at(11, 40, 0x808080);
  expect_at(12, 40, 0x808080);
  expect_at(7, 59, 0x808080);
  // the lines to hold it by
  expect_at(7, 33, 0xCCCCCC);
  expect_at(7, 34, 0x000000);
  expect_at(7, 35, 0xFFFFFF);
  expect_at(7, 45, 0xFFFFFF);
  expect_at(7, 46, 0xCCCCCC);
  EXPECT_TRUE(
      is_near(bar(true, ControlState::disabled).at(7, 40), rgb(0xC0C0C0)));

  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    return drawn(12, 12,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect, {}, {}, flags, direction,
                       layout::Orientation::vertical, down);
                 });
  };
  struct Tip {
    Direction direction;
    std::int32_t x;
    std::int32_t y;
  };
  const Rgba8 black = rgb(0x000000);
  for (const Tip& tip : {Tip{.direction = Direction::up, .x = 5, .y = 4},
                         Tip{.direction = Direction::down, .x = 5, .y = 6},
                         Tip{.direction = Direction::left, .x = 4, .y = 5},
                         Tip{.direction = Direction::right, .x = 6, .y = 5}}) {
    SCOPED_TRACE(static_cast<int>(tip.direction));
    const test::Image rest = end(tip.direction, {}, false);
    int count = 0;
    for (std::int32_t y = 0; y < 12; y++) {
      for (std::int32_t x = 0; x < 12; x++) {
        count += is_near(rest.at(x, y), black) ? 1 : 0;
      }
    }
    EXPECT_EQ(count, 12);  // 2, 4 and 6
    EXPECT_TRUE(is_near(rest.at(tip.x, tip.y), black));
    EXPECT_TRUE(is_near(rest.at(6, 0), rgb(0xFFFFFF)));
    const test::Image pressed = end(tip.direction, {}, true);
    EXPECT_TRUE(is_near(pressed.at(tip.x + 1, tip.y + 1), black));
    EXPECT_TRUE(is_near(pressed.at(6, 0), rgb(0x808080)));
    EXPECT_TRUE(is_near(pressed.at(6, 11), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(
        end(tip.direction, ControlState::disabled, true).at(tip.x, tip.y),
        rgb(0x666666)));
  }
  EXPECT_TRUE(os2warplook::create_os2_warp_look()->has_scroll_bar_arrows());
}

// Where the black pixels of an image are.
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
      if (is_near(image.at(x, y), rgb(0x000000))) {
        balance.count++;
        balance.right += side(x, width);
        balance.below += side(y, height);
      }
    }
  }
  return balance;
}

TEST(Os2WarpLookTest, PointsArrowsWhereAsked) {
  // What is tested: draw_arrow_shape() in all eight directions in an area of
  //   21 x 21, and downwards in one 3 wide.
  // Success criteria: the base, which has more pixels, lies on the side the
  //   arrow does not point to; an arrow into a corner has more of them there;
  //   in the narrow area it is as large.
  // Why it matters: a spinner or a submenu whose arrow points elsewhere
  //   misleads, and the button beside a color is that narrow, where only a dot
  //   would be left.
  using Direction = look::ArrowDirection;
  const auto arrow = [](std::int32_t width, Direction direction) {
    return balance_of(
        drawn(static_cast<float>(width), 21,
              [direction](const look::ControlLook& look,
                          look::DrawContext& context, gfx::Rect& rect) {
                look.draw_arrow_shape(context, rect, {}, direction, {}, 1);
              }),
        width, 21);
  };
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
  // the middle three pixels of its rows of 6, 4 and 2
  EXPECT_EQ(arrow(3, Direction::down).count, 8);
}

TEST(Os2WarpLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar as widgets::MenuBar draws it, 60 x 20 with a
  // line
  //   below, and an open title in it.
  // Success criteria: the window's color with a dark and a light line below it;
  //   the open title is blue, the look names white for its text.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to; black on blue could not be read.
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
  EXPECT_TRUE(is_near(closed.at(30, 0), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(closed.at(30, 10), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(closed.at(30, 18), rgb(0x808080)));
  EXPECT_TRUE(is_near(closed.at(30, 19), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(bar(true).at(30, 10), rgb(0x2B00AA)));
  EXPECT_EQ(os2warplook::create_os2_warp_look()->menu_bar_item_text_color(
                os2warplook::os2_warp_palette(false)),
            color(0xFFFFFF));
}

TEST(Os2WarpLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with a selected item of 17, the mark of
  //   an item, and the arrow of a selected one with a submenu; the room for a
  //   shadow.
  // Success criteria: a raised menu in a dark line; the item blue but for 3
  //   pixels at its sides; a white mark and an arrow with a white back on it;
  //   there is no shadow.
  // Why it matters: the selected item is what a click chooses; a black sign on
  //   blue could not be seen.
  const gfx::Color text = color(0xFFFFFF);
  const test::Image image =
      drawn(66, 60,
            [&text](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              gfx::Rect item{0, 20, 66, 37};
              look.draw_menu_item_background(context, item, {},
                                             ControlState::activated);
              look.draw_menu_item_mark(context, {0, 20, 20, 37}, text, {});
              gfx::Rect arrow{44, 20, 60, 37};
              look.draw_arrow_shape(context, arrow, text,
                                    look::ArrowDirection::right, {}, 1);
            });
  EXPECT_TRUE(is_near(image.at(33, 0), rgb(0x808080)));
  EXPECT_TRUE(is_near(image.at(33, 1), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(image.at(33, 10), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(image.at(33, 58), rgb(0x808080)));
  EXPECT_TRUE(is_near(image.at(33, 59), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(33, 20), rgb(0x2B00AA)));
  EXPECT_TRUE(is_near(image.at(33, 36), rgb(0x2B00AA)));
  EXPECT_TRUE(is_near(image.at(2, 28), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(image.at(3, 28), rgb(0x2B00AA)));
  EXPECT_TRUE(is_near(image.at(65, 28), rgb(0x000000)));
  int mark = 0;
  int arrow = 0;
  for (std::int32_t y = 20; y < 37; y++) {
    for (std::int32_t x = 3; x < 60; x++) {
      const bool white = is_near(image.at(x, y), rgb(0xFFFFFF), 30);
      mark += white && x < 20 ? 1 : 0;
      arrow += white && x >= 44 ? 1 : 0;
    }
  }
  EXPECT_GT(mark, 6);
  EXPECT_LT(mark, 60);
  EXPECT_GT(arrow, 6);
  EXPECT_EQ(os2warplook::create_os2_warp_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(Os2WarpLookTest, DropDownsAreFieldsWithAButton) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 26 at rest,
  //   pressed, disabled and with the focus.
  // Success criteria: a sunken edge around white with a raised button at the
  //   right, which is sunken when pressed; white when disabled too; dots in
  //   the white with the focus.
  // Why it matters: the button is what tells it from a text field.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 26,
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
  EXPECT_TRUE(is_near(rest.at(30, 0), rgb(0x808080)));
  EXPECT_TRUE(is_near(rest.at(30, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(30, 13), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(30, 25), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(62, 13), rgb(0x808080)));
  EXPECT_TRUE(is_near(rest.at(70, 2), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(70, 5), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(rest.at(70, 13), rgb(0x000000)));
  EXPECT_TRUE(is_near(rest.at(70, 23), rgb(0x808080)));
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(70, 2), rgb(0x808080)));
  EXPECT_TRUE(is_near(field(ControlState::disabled).at(30, 13), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(field(ControlState::focused).at(3, 3), rgb(0x000000)));
}

TEST(Os2WarpLookTest, SpinnerButtonsAreRaised) {
  // What is tested: a spinner's button of 20 x 22 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled; the area it leaves for its sign.
  // Success criteria: raised at rest and disabled, sunken in both ways of
  //   pressing; the sign's area is what is inside the edge.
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
  EXPECT_TRUE(is_near(spinner({}).at(10, 1), rgb(0xFFFFFF)));
  EXPECT_EQ(sign, (gfx::Rect{2, 2, 18, 20}));
  EXPECT_TRUE(
      is_near(spinner(ControlState::disabled).at(10, 1), rgb(0xE6E6E6)));
  EXPECT_TRUE(
      is_near(spinner(ControlState::activated).at(10, 0), rgb(0x808080)));
  EXPECT_TRUE(is_near(spinner(ControlState::clicked).at(10, 0), rgb(0x808080)));
}

TEST(Os2WarpLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 21 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the measured sunken edge; white inside, when disabled
  // too,
  //   which is also the text's background; a red line when invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t outer = 0x808080;
    std::uint32_t inside = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus", .flags = ControlState::focused},
      {.name = "disabled", .flags = ControlState::disabled},
      {.name = "invalid", .flags = ControlState::invalid, .outer = 0xC00000}};
  const auto look = os2warplook::create_os2_warp_look();
  const look::Palette palette = os2warplook::os2_warp_palette(false);
  const gfx::Color panel = palette.get(ColorRole::panel_background);
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = drawn(
        100, 21,
        [&](const look::ControlLook& given, look::DrawContext& context,
            gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, panel, check.flags);
        });
    EXPECT_TRUE(is_near(image.at(50, 0), rgb(check.outer)));
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(0x000000)));
    EXPECT_TRUE(is_near(image.at(50, 19), rgb(0xCCCCCC)));
    EXPECT_TRUE(is_near(image.at(50, 10), rgb(check.inside)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.inside)));
  }
}

TEST(Os2WarpLookTest, EtchesGroups) {
  // What is tested: the frame of a group of 60 x 40 and its insets.
  // Success criteria: a dark line and a light one at every side, light first
  //   seen from inside at the right and below; the content begins inside both.
  // Why it matters: the frame is what holds the controls of a group together.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), rgb(0x808080)));
  EXPECT_TRUE(is_near(group.at(30, 1), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(group.at(58, 20), rgb(0x808080)));
  EXPECT_TRUE(is_near(group.at(59, 20), rgb(0xFFFFFF)));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);
}

TEST(Os2WarpLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles are black; the look wants
  //   the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = os2warplook::create_os2_warp_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(os2warplook::os2_warp_palette(false)),
            color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(Os2WarpLookTest, MarksSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is gray from edge to edge with white text;
  //   the mouse marks nothing; every list is white, the sidebars too.
  // Why it matters: the selection is what the next command acts on; black text
  //   on gray could not be read.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = os2warplook::create_os2_warp_look();
  const look::Palette palette = os2warplook::os2_warp_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    EXPECT_TRUE(is_near(row(kind, selected).at(0, 0), rgb(0x808080)));
    EXPECT_TRUE(is_near(row(kind, selected).at(99, 21), rgb(0x808080)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 10), rgb(0xCCCCCC)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(Os2WarpLookTest, BoxesTheSignsOfATree) {
  // What is tested: the sign of an open and of a closed row in 16 x 16.
  // Success criteria: a raised button of the window's color in a black line; a
  //   black line across it, crossed by another one when closed.
  // Why it matters: plus and minus are what says whether a row has more to
  //   show.
  const auto latch = [](bool expanded) {
    return drawn(16, 16,
                 [expanded](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_latch(context, rect, {}, expanded, {},
                                        look::ListKind::outline);
                 });
  };
  const auto black = [](const test::Image& image) {
    int count = 0;
    for (std::int32_t y = 4; y < 12; y++) {
      for (std::int32_t x = 4; x < 12; x++) {
        count += is_near(image.at(x, y), rgb(0x000000)) ? 1 : 0;
      }
    }
    return count;
  };
  const test::Image open = latch(true);
  EXPECT_TRUE(is_near(open.at(8, 1), rgb(0x000000)));
  EXPECT_TRUE(is_near(open.at(8, 2), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(open.at(8, 13), rgb(0x808080)));
  EXPECT_TRUE(is_near(open.at(8, 14), rgb(0x000000)));
  EXPECT_EQ(black(open), 5);
  EXPECT_EQ(black(latch(false)), 9);
}

TEST(Os2WarpLookTest, ColumnTitlesBelongToTheList) {
  // What is tested: the title of a column of 80 x 17 at rest and pressed, and
  //   the lines between two titles and below them.
  // Success criteria: white without an edge at rest, sunken when pressed; one
  //   gray line.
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
  EXPECT_TRUE(is_near(title({}).at(40, 16), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 0), rgb(0x808080)));
  const auto line = [](layout::Orientation orientation) {
    return drawn(3, 3,
                 [orientation](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_separator(context, rect, {}, {},
                                                    orientation);
                 });
  };
  const test::Image beside = line(layout::Orientation::vertical);
  EXPECT_TRUE(is_near(beside.at(1, 1), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(beside.at(2, 1), rgb(0x808080)));
  EXPECT_TRUE(is_near(beside.at(2, 0), rgb(0x808080)));
  const test::Image below = line(layout::Orientation::horizontal);
  EXPECT_TRUE(is_near(below.at(1, 1), rgb(0xCCCCCC)));
  EXPECT_TRUE(is_near(below.at(1, 2), rgb(0x808080)));
}

TEST(Os2WarpLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 26, 24 and 17 pixels and 34 x 16 times the font's size
  //   over 9 pt, rounded; text fields and drop-downs are equally high and have
  //   room for their line inside the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = os2warplook::create_os2_warp_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor =
      system.font_size(text::FontRole::plain) / (9.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(26 * factor));
  EXPECT_GE(height(look::ControlKind::menu_field), std::round(22 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field),
            height(look::ControlKind::text_control));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(24 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(17 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(34 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(Os2WarpLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = os2warplook::create_os2_warp_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = os2warplook::os2_warp_palette(false);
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
