// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libkde1look/kde1_look.hpp>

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

#include <algorithm>
#include <array>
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
  const look::Palette palette = kde1look::kde1_palette(false);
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
  draw(*kde1look::create_kde1_look(), context, rect);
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

// The pixels of \a area of \a image by the names of their colors, one line for
// each row; '?' for any other color. The patterns below are those of the
// original's pictures (docs/kde1-look.md, "Measuring again").
std::string pattern(const test::Image& image, const gfx::Rect& area) {
  constexpr std::array<std::pair<char, std::uint32_t>, 9> names{
      {{'.', 0xC0C0C0},
       {'W', 0xFFFFFF},
       {'m', 0xDCDCDC},
       {'d', 0x606060},
       {'i', 0xA0A0A0},
       {'#', 0x000000},
       {'A', 0x000080},
       {'t', 0xFFFFDC},
       {'~', 0xDFDFDF}}};
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      const Rgba8 found = image.at(x, y);
      const auto* const name =
          std::ranges::find_if(names, [&found](const auto& each) {
            return static_cast<bool>(is_near(found, rgb(each.second), 1));
          });
      rows += name == names.end() ? '?' : name->first;
    }
    rows += '\n';
  }
  return rows;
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

TEST(Kde1LookTest, RegistersOnceUnderItsId) {
  // What is tested: register_kde1_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "kde1",
  //   the name "KDE 1" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(kde1look::register_kde1_look(registry).has_value());
  const auto again = kde1look::register_kde1_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(kde1look::kde1_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "kde1");
  EXPECT_EQ(info.display_name, "KDE 1");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(Kde1LookTest, SuppliesTheColorsOfKde) {
  // What is tested: kde1_palette() without an accent and
  //   ControlLook::colors().
  // Success criteria: the measured colors of windows, fields, menus, lists,
  //   selections, title bars and tool tips; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = kde1look::kde1_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xC0C0C0},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x000080},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xC0C0C0},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x000080},
        Expected{.role = ColorRole::status_bar, .color = 0x000080},
        Expected{.role = ColorRole::window_tab, .color = 0x000080},
        Expected{.role = ColorRole::window_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0xC0C0C0},
        Expected{.role = ColorRole::window_inactive_text, .color = 0x808080},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xFFFFDC}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      kde1look::create_kde1_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(Kde1LookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // Success criteria: a contrast of 4.5 : 1, which the accessibility guidelines
  //   (WCAG 2) ask of text; windows are darker than their text.
  // Why it matters: these colors are the look's own; no original vouches for
  //   them.
  const look::Palette palette = kde1look::kde1_palette(true);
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

TEST(Kde1LookTest, FollowsAnotherAccent) {
  // What is tested: kde1_palette() with a green accent, with a
  //   yellow one and with an invalid one.
  // Success criteria: the title bar and what is selected are the green, windows
  //   and menus stay; text on the yellow is black; the invalid color (a NaN)
  //   gives the navy of KDE.
  // Why it matters: white text on yellow could not be read, a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette own = kde1look::kde1_palette(false);
  const look::Palette palette = kde1look::kde1_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::window_tab, ColorRole::menu_selected_background,
        ColorRole::list_selected_background, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }
  EXPECT_EQ(kde1look::kde1_palette(false, color(0xF9E440))
                .get(ColorRole::list_selected_item_text),
            color(0x000000));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(kde1look::kde1_palette(false, broken).get(ColorRole::window_tab),
            color(0x000080));
}

TEST(Kde1LookTest, DrawsButtonsAsKde) {
  // What is tested: a button of 80 x 26 in every state: the corners of its
  //   edge, and the surface.
  // Success criteria: the pixels of the original: two lines of light above and
  //   at the left, a gray and a black one at the right and below, which have
  //   the corners; sunken when pressed and when on, then with a lighter
  //   surface; a black line around the default button; the mouse changes
  //   nothing.
  // Why it matters: the edges are all that tells a button from the window, and
  //   whether it is down.
  const gfx::Rect upper{0, 0, 5, 5};
  const gfx::Rect lower{75, 21, 80, 26};
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::disabled)}) {
    const test::Image image = button(flags);
    EXPECT_EQ(pattern(image, upper),
              "WWWWW\n"
              "Wmmmm\n"
              "Wm...\n"
              "Wm...\n"
              "Wm...\n");
    EXPECT_EQ(pattern(image, lower),
              "...d#\n"
              "...d#\n"
              "...d#\n"
              "dddd#\n"
              "#####\n");
  }
  const test::Image pressed = button(ControlState::clicked);
  EXPECT_EQ(pattern(pressed, upper),
            "#####\n"
            "#dddd\n"
            "#d...\n"
            "#d...\n"
            "#d...\n");
  EXPECT_EQ(pattern(pressed, lower),
            "....W\n"
            "....W\n"
            "....W\n"
            "....W\n"
            "WWWWW\n");

  const test::Image on = button(ControlState::activated);
  EXPECT_EQ(pattern(on, {0, 0, 5, 3}),
            "#####\n"
            "#dddd\n"
            "#d~~~\n");

  const test::Image standard = button(ControlState::default_button);
  EXPECT_EQ(pattern(standard, {0, 0, 5, 5}),
            "#####\n"
            "#WWWW\n"
            "#Wmmm\n"
            "#Wm..\n"
            "#Wm..\n");
  EXPECT_EQ(pattern(standard, {75, 21, 80, 26}),
            "..d##\n"
            "..d##\n"
            "ddd##\n"
            "#####\n"
            "#####\n");
}

TEST(Kde1LookTest, DotsTheFocus) {
  // What is tested: a button with the focus, and one that is disabled too.
  // Success criteria: the pixels of the original: dots a pixel inside the edge;
  //   nothing on the disabled one.
  // Why it matters: who works with the keyboard sees by it alone where a key
  //   goes.
  const test::Image focused = button(ControlState::focused);
  EXPECT_EQ(pattern(focused, {0, 0, 9, 7}),
            "WWWWWWWWW\n"
            "Wmmmmmmmm\n"
            "Wm.......\n"
            "Wm.#.#.#.\n"
            "Wm.......\n"
            "Wm.#.....\n"
            "Wm.......\n");
  EXPECT_EQ(pattern(focused, {71, 19, 80, 26}),
            ".......d#\n"
            ".....#.d#\n"
            ".......d#\n"
            ".#.#.#.d#\n"
            ".......d#\n"
            "dddddddd#\n"
            "#########\n");
  EXPECT_EQ(pattern(button(ControlState::focused | ControlState::disabled),
                    {0, 0, 5, 5}),
            "WWWWW\n"
            "Wmmmm\n"
            "Wm...\n"
            "Wm...\n"
            "Wm...\n");
}

TEST(Kde1LookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the edge of a button in
  //   the original's pixels under the mouse, a sunken one when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const gfx::Rect corner{0, 0, 4, 4};
  const std::string nothing = "....\n....\n....\n....\n";
  EXPECT_EQ(pattern(button(flat), corner), nothing);
  EXPECT_EQ(pattern(button(flat | ControlState::hover | ControlState::disabled),
                    corner),
            nothing);
  EXPECT_EQ(pattern(button(flat | ControlState::hover), corner),
            "WWWW\n"
            "Wmmm\n"
            "Wm..\n"
            "Wm..\n");
  EXPECT_EQ(pattern(button(flat | ControlState::clicked), corner),
            "####\n"
            "#ddd\n"
            "#d..\n"
            "#d..\n");
}

TEST(Kde1LookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 13, off, on, disabled,
  //   pressed, between on and off, and with the focus.
  // Success criteria: the pixels of the original; the same for disabled ones;
  //   a gray sign between on and off; dots inside with the focus.
  // Why it matters: the sign is the control's value.
  const auto mark = [](bool radio, ControlStateFlags flags) {
    return pattern(drawn(13, 13,
                         [=](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
                           if (radio) {
                             look.draw_radio_button(context, rect, {}, flags);
                           } else {
                             look.draw_check_box(context, rect, {}, flags);
                           }
                         }),
                   {0, 0, 13, 13});
  };
  const ControlStateFlags on = ControlState::activated;
  const std::string checked =
      "ddddddddddddW\n"
      "d##########mW\n"
      "d#WWWWWWWWWmW\n"
      "d#WWWWWWW#WmW\n"
      "d#WWWWWW##WmW\n"
      "d#W#WWW###WmW\n"
      "d#W##W###WWmW\n"
      "d#W#####WWWmW\n"
      "d#WW###WWWWmW\n"
      "d#WWW#WWWWWmW\n"
      "d#WWWWWWWWWmW\n"
      "dmmmmmmmmmmmW\n"
      "WWWWWWWWWWWWW\n";
  EXPECT_EQ(mark(false, {}),
            "ddddddddddddW\n"
            "d##########mW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "d#WWWWWWWWWmW\n"
            "dmmmmmmmmmmmW\n"
            "WWWWWWWWWWWWW\n");
  EXPECT_EQ(mark(false, on), checked);
  EXPECT_EQ(mark(false, on | ControlState::disabled), checked);
  EXPECT_EQ(mark(false, ControlState::clicked),
            "ddddddddddddW\n"
            "d##########mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "d#.........mW\n"
            "dmmmmmmmmmmmW\n"
            "WWWWWWWWWWWWW\n");
  std::string partly = checked;
  // the mark alone: the box's line is black in every state
  for (std::size_t i = 0; i < partly.size(); i++) {
    const std::size_t column = i % 14;
    if (partly.at(i) == '#' && column > 2 && i / 14 > 1) {
      partly.at(i) = 'i';
    }
  }
  EXPECT_EQ(mark(false, ControlState::partially_activated), partly);
  // the third row, of 14 characters each
  EXPECT_EQ(mark(false, ControlState::focused).substr(28, 13), "d##W#W#W#W#mW");

  const std::string chosen =
      "....dddd.....\n"
      "..dd####dd...\n"
      ".d##WWWW##W..\n"
      ".d#WWWWWWmW..\n"
      "d#WWW##WWWmW.\n"
      "d#WW####WWmW.\n"
      "d#WW####WWmW.\n"
      "d#WWW##WWWmW.\n"
      ".d#WWWWWWmW..\n"
      ".dmmWWWWmmW..\n"
      "..WWmmmmWW...\n"
      "....WWWW.....\n"
      ".............\n";
  EXPECT_EQ(mark(true, {}),
            "....dddd.....\n"
            "..dd####dd...\n"
            ".d##WWWW##W..\n"
            ".d#WWWWWWmW..\n"
            "d#WWWWWWWWmW.\n"
            "d#WWWWWWWWmW.\n"
            "d#WWWWWWWWmW.\n"
            "d#WWWWWWWWmW.\n"
            ".d#WWWWWWmW..\n"
            ".dmmWWWWmmW..\n"
            "..WWmmmmWW...\n"
            "....WWWW.....\n"
            ".............\n");
  EXPECT_EQ(mark(true, on), chosen);
  EXPECT_EQ(mark(true, on | ControlState::disabled), chosen);
  EXPECT_NE(mark(true, on | ControlState::focused), chosen);
}

TEST(Kde1LookTest, EmbossesDisabledLabels) {
  // What is tested: a label drawn by each of the four ways a look has, enabled
  //   and disabled, and a disabled one with an icon.
  // Success criteria: once in the text's color when enabled; when disabled
  //   white first and then gray, a pixel to the upper left of it; with an icon
  //   gray alone.
  // Why it matters: it is how KDE says that a control cannot be used; an
  //   icon drawn twice would be blurred.
  struct Written {
    Rgba8 color;
    gfx::Point origin;
  };
  const OneGlyphText text;
  const look::Palette palette = kde1look::kde1_palette(false);
  const gfx::Color ink = palette.get(ColorRole::panel_text);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = kde1look::create_kde1_look();
  const auto written = [&](int way, ControlStateFlags flags) {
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
        look->draw_label(context, "Look", area, base, flags, &ink);
        break;
      case 1:
        look->draw_label(context, "Look", area, base, flags, middle, &ink);
        break;
      case 2:
        look->draw_label(context, "Look", base, flags, gfx::Point{5, 20}, &ink);
        break;
      default:
        look->draw_label(context, "Look",
                         way == 3 ? gfx::ImageHandle{} : gfx::ImageHandle{1},
                         area, base, flags, middle, &ink);
        break;
    }
    std::vector<Written> runs;
    const gfx::DisplayListRef list = canvas.finish();
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        const auto& run = operation.as<gfx::GlyphRunRecord>();
        runs.push_back({.color = pixel(run.color), .origin = run.origin});
      }
    }
    return runs;
  };
  for (int way = 0; way < 4; way++) {
    SCOPED_TRACE(way);
    const std::vector<Written> enabled = written(way, {});
    ASSERT_EQ(enabled.size(), 1U);
    EXPECT_TRUE(is_near(enabled[0].color, rgb(0x000000)));
    const std::vector<Written> disabled = written(way, ControlState::disabled);
    ASSERT_EQ(disabled.size(), 2U);
    EXPECT_TRUE(is_near(disabled[0].color, rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(disabled[1].color, rgb(0xA0A0A0)));
    EXPECT_EQ(disabled[0].origin.x, disabled[1].origin.x + 1);
    EXPECT_EQ(disabled[0].origin.y, disabled[1].origin.y + 1);
  }
  const std::vector<Written> with_icon = written(4, ControlState::disabled);
  ASSERT_EQ(with_icon.size(), 1U);
  EXPECT_TRUE(is_near(with_icon[0].color, rgb(0xA0A0A0)));
}

TEST(Kde1LookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xC0C0C0)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(Kde1LookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 34 x 16, off and on.
  // Success criteria: off, the raised thumb is the left half and the field
  //   beside it white; on, the thumb is the right half and the field navy.
  // Why it matters: NewGUI has this control and KDE had not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(34, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(9, 8), rgb(0xC0C0C0)));
  EXPECT_TRUE(is_near(off.at(25, 8), rgb(0xFFFFFF)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(9, 8), rgb(0x000080)));
  EXPECT_TRUE(is_near(on.at(25, 8), rgb(0xC0C0C0)));
}

TEST(Kde1LookTest, FillsProgressBars) {
  // What is tested: a progress bar of 90 x 20 filled to 36.
  // Success criteria: the pixels of the original: a sunken edge around white,
  //   and one area of the navy up to the position.
  // Why it matters: a bar's only message is where the color ends.
  const test::Image progress =
      drawn(90, 20,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x000080), 36);
            });
  EXPECT_EQ(pattern(progress, {0, 0, 5, 5}),
            "ddddd\n"
            "d####\n"
            "d#AAA\n"
            "d#AAA\n"
            "d#AAA\n");
  EXPECT_EQ(pattern(progress, {33, 16, 40, 20}),
            "AAAWWWW\n"
            "AAAWWWW\n"
            "mmmmmmm\n"
            "WWWWWWW\n");
}

TEST(Kde1LookTest, FillsSlidersOnlyWhenAsked) {
  // What is tested: a slider's bar of 120 x 16 with the look's color, and with
  //   another one before the thumb at 40 percent, horizontal and vertical.
  // Success criteria: the original's groove of 4 pixels in the middle; the
  //   color shows in it before the position, from below when vertical.
  // Why it matters: an application that asks for the color wants its user to
  //   see it.
  const auto slider = [](bool horizontal, bool filled) {
    return drawn(
        horizontal ? 120 : 16, horizontal ? 16 : 120,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(context, rect, {},
                               filled ? color(0x00FF00) : bar, bar, 0.4F, {},
                               horizontal ? layout::Orientation::horizontal
                                          : layout::Orientation::vertical);
        });
  };
  EXPECT_EQ(pattern(slider(true, false), {0, 5, 5, 11}),
            ".....\n"
            "ddddd\n"
            "d####\n"
            "d....\n"
            "WWWWW\n"
            ".....\n");
  EXPECT_EQ(pattern(slider(false, false), {5, 0, 11, 4}),
            ".dddW.\n"
            ".d#.W.\n"
            ".d#.W.\n"
            ".d#.W.\n");
  const auto green = [](const test::Image& image, std::int32_t x,
                        std::int32_t y) {
    return static_cast<bool>(is_near(image.at(x, y), rgb(0x00FF00)));
  };
  const test::Image across = slider(true, true);
  EXPECT_TRUE(green(across, 20, 8));
  EXPECT_FALSE(green(across, 80, 8));
  const test::Image upright = slider(false, true);
  EXPECT_TRUE(green(upright, 8, 100));
  EXPECT_FALSE(green(upright, 8, 40));
}

TEST(Kde1LookTest, PointsTheThumbToTheMarks) {
  // What is tested: the thumb of a slider without and with marks, at rest and
  //   held, the size the look gives for it, and a mark.
  // Success criteria: the pixels of the original: a button of 9 x 16, with
  //   marks one of 9 x 18 that ends in a tip; holding it changes nothing.
  // Why it matters: the tip shows the value on the scale.
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto look = kde1look::create_kde1_look();
  for (const auto orientation :
       {layout::Orientation::horizontal, layout::Orientation::vertical}) {
    const auto size = look->slider_thumb_size(system, orientation);
    if (!size.has_value()) {
      FAIL() << "the look names no size";
    }
    EXPECT_EQ(size->w < size->h,
              orientation == layout::Orientation::horizontal);
  }
  const auto thumb = [](bool pointed, ControlStateFlags flags) {
    const float height = pointed ? 18 : 16;
    return pattern(
        drawn(9, height,
              [=](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                constexpr auto horizontal = layout::Orientation::horizontal;
                if (pointed) {
                  given.draw_slider_triangle(context, rect, {}, flags,
                                             horizontal);
                } else {
                  given.draw_slider_thumb(context, rect, {}, flags, horizontal);
                }
              }),
        {0, 0, 9, height});
  };
  const std::string plain =
      "WWWWWWWW#\n"
      "Wmmmmmmd#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wm.....d#\n"
      "Wddddddd#\n"
      "#########\n";
  EXPECT_EQ(thumb(false, {}), plain);
  EXPECT_EQ(thumb(false, ControlState::clicked), plain);
  EXPECT_EQ(thumb(true, {}),
            "WWWWWWWW#\n"
            "Wmmmmmmd#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            "Wm.....d#\n"
            ".W....d#.\n"
            "..W..d#..\n"
            "...Wd#...\n"
            "....#....\n");
}

TEST(Kde1LookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected tab of 48 x 25 above its page and the same
  //   below it, and another one, in the bar the look draws.
  // Success criteria: the pixels of the original at the corners: one light
  //   line, a gray and a black one, cut corners; the other tab is 2 lower; the
  //   page's edge goes on below it and not below the selected one.
  // Why it matters: tabs can be at any side of their page; a line at the wrong
  //   side would close the selected tab.
  const auto tab = [](bool selected, look::Border side) {
    return drawn(48, 25,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   gfx::Rect bar = rect;
                   look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                                       BorderStyle::fancy, side);
                   if (selected) {
                     look.draw_active_tab(context, rect, {}, {},
                                          look::all_borders, side);
                   } else {
                     look.draw_inactive_tab(context, rect, {}, {},
                                            look::all_borders, side);
                   }
                 });
  };
  const test::Image above = tab(true, look::Border::top);
  EXPECT_EQ(pattern(above, {0, 0, 5, 5}),
            "..WWW\n"
            ".W...\n"
            "W....\n"
            "W....\n"
            "W....\n");
  EXPECT_EQ(pattern(above, {43, 0, 48, 5}),
            "WWW..\n"
            "...#.\n"
            "...d#\n"
            "...d#\n"
            "...d#\n");
  EXPECT_EQ(pattern(above, {41, 20, 48, 25}),
            ".....d#\n"
            ".....d#\n"
            ".....d#\n"
            ".....d#\n"
            ".....WW\n");
  const test::Image other = tab(false, look::Border::top);
  EXPECT_EQ(pattern(other, {0, 0, 5, 5}),
            ".....\n"
            ".....\n"
            "..WWW\n"
            ".W...\n"
            "W....\n");
  // the last two rows, of 6 characters each
  EXPECT_EQ(pattern(other, {43, 0, 48, 25}).substr(138),
            "...d#\n"
            "WWWWW\n");

  const test::Image below = tab(true, look::Border::bottom);
  EXPECT_EQ(pattern(below, {0, 20, 5, 25}),
            "W....\n"
            "W....\n"
            "Wd...\n"
            ".dddd\n"
            "..###\n");
  EXPECT_EQ(pattern(below, {43, 20, 48, 25}),
            "...d#\n"
            "...d#\n"
            "..dd#\n"
            "ddd##\n"
            "####.\n");
  EXPECT_EQ(pattern(tab(false, look::Border::bottom), {20, 0, 23, 3}),
            "ddd\n"
            "###\n"
            "...\n");
  EXPECT_EQ(pattern(below, {20, 0, 23, 3}),
            "...\n"
            "...\n"
            "...\n");
}

TEST(Kde1LookTest, DrawsTheScrollBarWithItsButtons) {
  // What is tested: a scroll bar of 16 x 100 with a thumb from 20 to 60, at
  //   rest and with nothing to scroll, and a button at its end in every
  //   direction, at rest, pressed and disabled.
  // Success criteria: the light pattern's mean with a raised thumb over the
  //   whole width, none with nothing to scroll; the buttons in the pixels of
  //   the original, with a gray, embossed arrow when disabled.
  // Why it matters: a thumb over a bar that does nothing would mislead.
  const auto bar = [](ControlStateFlags flags) {
    return drawn(16, 100,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   constexpr auto vertical = layout::Orientation::vertical;
                   look.draw_scroll_bar_border(context, rect, {}, flags,
                                               vertical);
                   gfx::Rect thumb{0, 20, 16, 60};
                   look.draw_scroll_bar_thumb(context, thumb, {}, flags,
                                              vertical, look::KnobStyle::none);
                 });
  };
  EXPECT_EQ(pattern(bar({}), {0, 19, 16, 23}),
            "~~~~~~~~~~~~~~~~\n"
            "mmmmmmmmmmmmmmm#\n"
            "mWWWWWWWWWWWWWd#\n"
            "mW............d#\n");
  EXPECT_EQ(pattern(bar(ControlState::disabled), {0, 40, 16, 41}),
            "~~~~~~~~~~~~~~~~\n");

  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    return pattern(drawn(16, 16,
                         [=](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
                           look.draw_scroll_bar_button(
                               context, rect, {}, {}, flags, direction,
                               layout::Orientation::vertical, down);
                         }),
                   {0, 0, 16, 16});
  };
  EXPECT_EQ(end(Direction::up, {}, false),
            "mmmmmmmmmmmmmmm#\n"
            "mWWWWWWWWWWWWWd#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW......#.....d#\n"
            "mW.....###....d#\n"
            "mW....#####...d#\n"
            "mW...#######..d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mdddddddddddddd#\n"
            "################\n");
  EXPECT_EQ(end(Direction::down, {}, false),
            "mmmmmmmmmmmmmmm#\n"
            "mWWWWWWWWWWWWWd#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW...#######..d#\n"
            "mW....#####...d#\n"
            "mW.....###....d#\n"
            "mW......#.....d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mdddddddddddddd#\n"
            "################\n");
  EXPECT_EQ(end(Direction::left, {}, false),
            "mmmmmmmmmmmmmmm#\n"
            "mWWWWWWWWWWWWWd#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW.......#....d#\n"
            "mW......##....d#\n"
            "mW.....###....d#\n"
            "mW....####....d#\n"
            "mW.....###....d#\n"
            "mW......##....d#\n"
            "mW.......#....d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mdddddddddddddd#\n"
            "################\n");
  EXPECT_EQ(end(Direction::right, {}, false),
            "mmmmmmmmmmmmmmm#\n"
            "mWWWWWWWWWWWWWd#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW.....#......d#\n"
            "mW.....##.....d#\n"
            "mW.....###....d#\n"
            "mW.....####...d#\n"
            "mW.....###....d#\n"
            "mW.....##.....d#\n"
            "mW.....#......d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mdddddddddddddd#\n"
            "################\n");
  // without the first three rows, of 17 characters each: the original has three
  // more pixels of the weaker light in them
  EXPECT_EQ(end(Direction::up, {}, true).substr(51),
            "d#.............W\n"
            "d#.............W\n"
            "d#.............W\n"
            "d#.............W\n"
            "d#.......#.....W\n"
            "d#......###....W\n"
            "d#.....#####...W\n"
            "d#....#######..W\n"
            "d#.............W\n"
            "d#.............W\n"
            "d#.............W\n"

            "d..............W\n"
            "WWWWWWWWWWWWWWWW\n");
  EXPECT_EQ(end(Direction::up, ControlState::disabled, true),
            "mmmmmmmmmmmmmmm#\n"
            "mWWWWWWWWWWWWWd#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW......i.....d#\n"
            "mW.....iii....d#\n"
            "mW....iiiii...d#\n"
            "mW...iiiiiii..d#\n"
            "mW....WWWWWWW.d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mW............d#\n"
            "mdddddddddddddd#\n"
            "################\n");
  EXPECT_TRUE(kde1look::create_kde1_look()->has_scroll_bar_arrows());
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

TEST(Kde1LookTest, PointsArrowsWhereAsked) {
  // What is tested: draw_arrow_shape() in all eight directions in an area of
  //   21 x 21, and downwards in one 3 wide.
  // Success criteria: the base, which has more pixels, lies on the side the
  //   arrow does not point to; an arrow into a corner has more of them there;
  //   in the narrow area it is smaller but there.
  // Why it matters: a spinner or a submenu whose arrow points elsewhere
  //   misleads, and the button beside a color is that narrow.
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
  EXPECT_EQ(arrow(3, Direction::down).count, 4);  // 3 and 1
}

TEST(Kde1LookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar of 60 x 25 and an open title in it.
  // Success criteria: the bar has the window's color without an edge; the open
  //   title the original's sunken line around it and the same color inside.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 25,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{3, 2, 37, 22};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  const std::string plain = pattern(bar(false), {0, 0, 60, 25});
  EXPECT_EQ(plain.find_first_not_of(".\n"), std::string::npos);
  EXPECT_EQ(pattern(bar(true), {1, 0, 8, 5}),
            ".......\n"
            ".......\n"
            "..ddddd\n"
            "..d....\n"
            "..d....\n");
  EXPECT_EQ(pattern(bar(true), {34, 19, 39, 23}),
            "..W..\n"
            "..W..\n"
            "WWW..\n"
            ".....\n");
}

TEST(Kde1LookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 66 x 60 with an item of 23 that is chosen, one
  //   that is checked, the arrow of a chosen one with a submenu, and the room
  //   for a shadow.
  // Success criteria: a raised menu; the item navy but for the menu's edge with
  //   a white arrow; the check mark in the original's hollow, black on gray
  //   also in a chosen item; there is no shadow.
  // Why it matters: the selected item is what a click chooses; a black sign on
  //   navy could not be seen.
  const gfx::Color text = color(0xFFFFFF);
  const auto menu = [&text](bool chosen) {
    return drawn(66, 60,
                 [&](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_menu_background(context, rect, {}, {});
                   gfx::Rect item{0, 20, 66, 43};
                   if (chosen) {
                     look.draw_menu_item_background(context, item, {},
                                                    ControlState::activated);
                   }
                   look.draw_menu_item_mark(context, {0, 20, 18, 43}, text, {});
                   gfx::Rect arrow{44, 20, 60, 43};
                   look.draw_arrow_shape(context, arrow, text,
                                         look::ArrowDirection::right, {}, 1);
                 });
  };
  const test::Image checked = menu(false);
  EXPECT_EQ(pattern(checked, {0, 0, 5, 5}),
            "mmmmm\n"
            "mWWWW\n"
            "mW...\n"
            "mW...\n"
            "mW...\n");
  EXPECT_EQ(pattern(checked, {61, 55, 66, 60}),
            "...d#\n"
            "...d#\n"
            "...d#\n"
            "dddd#\n"
            "#####\n");
  EXPECT_EQ(pattern(checked, {0, 20, 17, 43}),
            "mWddddddddddddW..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd........#..W..\n"
            "mWd.......##..W..\n"
            "mWd..#...###..W..\n"
            "mWd..##.###...W..\n"
            "mWd..#####....W..\n"
            "mWd...###.....W..\n"
            "mWd....#......W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWd...........W..\n"
            "mWWWWWWWWWWWWWW..\n");
  const test::Image chosen = menu(true);
  EXPECT_EQ(pattern(chosen, {0, 30, 20, 31}), "mWd.......##..W.AAAA\n");
  EXPECT_EQ(pattern(chosen, {60, 30, 66, 31}), "AAAAd#\n");
  const std::string arrow = pattern(chosen, {44, 20, 60, 43});
  EXPECT_EQ(std::ranges::count(arrow, 'W'), 16);  // 1, 3, 5 and 7
  EXPECT_EQ(kde1look::create_kde1_look()->menu_shadow_insets(), look::Insets{});
}

TEST(Kde1LookTest, DropDownsAreFieldsWithAButton) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 26 at rest,
  //   disabled and with the focus.
  // Success criteria: the pixels of the original: a sunken edge around white
  //   with a raised button and its arrow at the right; gray when disabled; dots
  //   in the white with the focus.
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
  EXPECT_EQ(pattern(field({}), {56, 0, 80, 26}),
            "dddddddddddddddddddddddW\n"
            "######################mW\n"
            "WWWWWWmmmmmmmmmmmmmmm#mW\n"
            "WWWWWWmWWWWWWWWWWWWWd#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW...#######..d#mW\n"
            "WWWWWWmW....#####...d#mW\n"
            "WWWWWWmW.....###....d#mW\n"
            "WWWWWWmW......#.....d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmW............d#mW\n"
            "WWWWWWmdddddddddddddd#mW\n"
            "WWWWWW################mW\n"
            "mmmmmmmmmmmmmmmmmmmmmmmW\n"
            "WWWWWWWWWWWWWWWWWWWWWWWW\n");
  EXPECT_EQ(pattern(field({}), {0, 0, 5, 5}),
            "ddddd\n"
            "d####\n"
            "d#WWW\n"
            "d#WWW\n"
            "d#WWW\n");
  EXPECT_EQ(pattern(field(ControlState::disabled), {56, 0, 80, 5}),
            "dddddddddddddddddddddddW\n"
            "######################mW\n"
            "......mmmmmmmmmmmmmmm#mW\n"
            "......mWWWWWWWWWWWWWd#mW\n"
            "......mW............d#mW\n");
  EXPECT_EQ(pattern(field(ControlState::focused), {0, 3, 8, 4}), "d#W#W#W#\n");
}

TEST(Kde1LookTest, SpinnerButtonsAreRaised) {
  // What is tested: a spinner's button of 20 x 20 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled; the area it leaves for its sign.
  // Success criteria: raised at rest and disabled, sunken in both ways of
  //   pressing, by the edges of the original; the sign's area is what is inside
  //   the edge.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect sign{};
  const auto spinner = [&sign](ControlStateFlags flags) {
    return pattern(
        drawn(20, 20,
              [flags, &sign](const look::ControlLook& look,
                             look::DrawContext& context, gfx::Rect& rect) {
                look.draw_spinner_button(context, rect, {}, flags,
                                         look::all_borders);
                sign = rect;
              }),
        {0, 0, 4, 4});
  };
  const std::string raised =
      "WWWW\n"
      "Wmmm\n"
      "Wm..\n"
      "Wm..\n";
  const std::string sunken =
      "####\n"
      "#ddd\n"
      "#d..\n"
      "#d..\n";
  EXPECT_EQ(spinner({}), raised);
  EXPECT_EQ(sign, (gfx::Rect{2, 2, 18, 18}));
  EXPECT_EQ(spinner(ControlState::disabled), raised);
  EXPECT_EQ(spinner(ControlState::activated), sunken);
  EXPECT_EQ(spinner(ControlState::clicked), sunken);
}

TEST(Kde1LookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 21 at rest, with the
  //   focus, disabled and invalid, and the background the look names for its
  //   text.
  // Success criteria: the measured sunken edge; white inside, the window's
  //   color when disabled, which is also the text's background; a red line when
  //   invalid.
  // Why it matters: the text view paints its own background over the frame's;
  //   in another color it would be a box within the field.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    std::uint32_t outer = 0x606060;
    std::uint32_t inside = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus", .flags = ControlState::focused},
      {.name = "disabled", .flags = ControlState::disabled, .inside = 0xC0C0C0},
      {.name = "invalid", .flags = ControlState::invalid, .outer = 0xB00020}};
  const auto look = kde1look::create_kde1_look();
  const look::Palette palette = kde1look::kde1_palette(false);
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
    EXPECT_TRUE(is_near(image.at(50, 19), rgb(0xDCDCDC)));
    EXPECT_TRUE(is_near(image.at(50, 10), rgb(check.inside)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.inside)));
  }
}

TEST(Kde1LookTest, EtchesGroups) {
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
  EXPECT_TRUE(is_near(group.at(30, 0), rgb(0x606060)));
  EXPECT_TRUE(is_near(group.at(30, 1), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(group.at(58, 20), rgb(0x606060)));
  EXPECT_TRUE(is_near(group.at(59, 20), rgb(0xFFFFFF)));
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);
}

TEST(Kde1LookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles are black; the look wants
  //   the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = kde1look::create_kde1_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(kde1look::kde1_palette(false)),
            color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(Kde1LookTest, MarksSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list.
  // Success criteria: a selected row is navy from edge to edge with white text;
  //   the mouse marks nothing; every list is white, the sidebars too.
  // Why it matters: the selection is what the next command acts on; black text
  //   on navy could not be read.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags selected = ControlState::activated;
  const auto look = kde1look::create_kde1_look();
  const look::Palette palette = kde1look::kde1_palette(false);
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    EXPECT_TRUE(is_near(row(kind, selected).at(0, 0), rgb(0x000080)));
    EXPECT_TRUE(is_near(row(kind, selected).at(99, 21), rgb(0x000080)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 10), rgb(0xC0C0C0)));
    EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(Kde1LookTest, BoxesTheSignsOfATree) {
  // What is tested: the sign of an open and of a closed row in 15 x 15.
  // Success criteria: a gray box with white inside; a black line across it,
  //   crossed by another one when closed.
  // Why it matters: plus and minus are what says whether a row has more to
  //   show.
  const auto latch = [](bool expanded) {
    return drawn(15, 15,
                 [expanded](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_latch(context, rect, {}, expanded, {},
                                        look::ListKind::outline);
                 });
  };
  const auto black = [](const test::Image& image) {
    int count = 0;
    for (std::int32_t y = 0; y < 15; y++) {
      for (std::int32_t x = 0; x < 15; x++) {
        count += is_near(image.at(x, y), rgb(0x000000)) ? 1 : 0;
      }
    }
    return count;
  };
  EXPECT_TRUE(is_near(latch(true).at(7, 7), rgb(0x000000)));
  EXPECT_TRUE(is_near(latch(true).at(7, 5), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(latch(false).at(7, 5), rgb(0x000000)));
  EXPECT_GE(black(latch(true)), 5);
  EXPECT_EQ(black(latch(false)), (2 * black(latch(true))) - 1);
}

TEST(Kde1LookTest, ColumnTitlesAreButtons) {
  // What is tested: the title of a column of 80 x 21 at rest and pressed, and
  //   the line between two titles.
  // Success criteria: the original's edge of a button, sunken when pressed;
  //   between two titles the shades of the one and the light of the next.
  // Why it matters: a click on it sorts the list.
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 21,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  EXPECT_EQ(pattern(title({}), {0, 0, 4, 21}),
            "WWWW\n"
            "Wmmm\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wm..\n"
            "Wddd\n"
            "####\n");
  EXPECT_EQ(pattern(title(ControlState::clicked), {0, 0, 4, 21}),
            "####\n"
            "#ddd\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#d..\n"
            "#...\n"
            "WWWW\n");
  const test::Image line =
      drawn(3, 21,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_column_title_separator(context, rect, {}, {},
                                               layout::Orientation::vertical);
            });
  EXPECT_EQ(pattern(line, {0, 10, 3, 11}), "d#W\n");
}

TEST(Kde1LookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 26, 25, 25 and 13 pixels and 34 x 16 times the font's
  //   size over 12, rounded; a text field has room for its line inside the
  //   edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = kde1look::create_kde1_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(26 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(25 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(25 * factor));
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(34 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  const text::FontHeight font = system.height(text::FontRole::plain);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(Kde1LookTest, RaisesTheBarOfASplitter) {
  // What is tested: the bar between two panes, 6 x 80.
  // Success criteria: the pixels of the original: a raised bar.
  // Why it matters: it is what one takes hold of to resize the panes.
  const test::Image splitter = drawn(
      6, 80,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        look.draw_splitter(context, rect, {}, layout::Orientation::vertical, {},
                           look::all_borders);
      });
  EXPECT_EQ(pattern(splitter, {0, 0, 6, 5}),
            "mmmmm#\n"
            "mWWWd#\n"
            "mW..d#\n"
            "mW..d#\n"
            "mW..d#\n");
}

TEST(Kde1LookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = kde1look::create_kde1_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = kde1look::kde1_palette(false);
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
