// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libwaimealook/waimea_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
#include <libngui/gfx/extension/backend.hpp>
#include <libngui/gfx/image_registry.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/material.hpp>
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
test::Image drawn(float width, float height, const Drawing& draw,
                  bool dark = false) {
  const look::Palette palette = waimealook::waimea_palette(dark);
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
  draw(*waimealook::create_waimea_look(), context, rect);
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

constexpr Rgba8 white = rgb(0xFFFFFF);
constexpr Rgba8 black = rgb(0x000000);

// The colors measured with Waimea in Debian 3.1, and those of windows
// (docs/waimea-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xDFDFDF);
constexpr Rgba8 line = black;
constexpr Rgba8 gray = rgb(0x666666);
constexpr Rgba8 rule = rgb(0x9F9F9F);
constexpr Rgba8 blue = rgb(0x5060A0);
constexpr Rgba8 pale = rgb(0xDFDFDF);
constexpr Rgba8 lane = rgb(0xC8C8C8);

// The surfaces: their color at the upper right and at the lower left corner.
struct Surface {
  std::uint32_t from = 0;
  std::uint32_t to = 0;
};
constexpr Surface button_surface{.from = 0xFFFFFF, .to = 0xBFBFBF};
constexpr Surface gray_surface{.from = 0xA0A0A0, .to = 0x7F7F7F};
constexpr Surface menu_title{.from = 0x8090C0, .to = 0x405070};
constexpr Surface edge_surface{.from = 0x90B098, .to = 0x506058};
constexpr Surface grip{.from = 0xFFF0A0, .to = 0xC0A040};
// what is chosen: from the right to the left
constexpr Surface chosen{.from = 0x4D5573, .to = 0x1A213F};

constexpr Surface turned(const Surface& surface) {
  return {.from = surface.to, .to = surface.from};
}

// The color of \a surface, which fills \a rect, at the pixel (x, y): as
// measured, the pixel at the upper right has the first color, and each pixel
// further to the left or further down is the same step nearer to the second.
Rgba8 surface_at(const Surface& surface, const gfx::Rect& rect, std::int32_t x,
                 std::int32_t y) {
  const float part = (((rect.x1 - 1 - static_cast<float>(x)) / rect.width()) +
                      ((static_cast<float>(y) - rect.y0) / rect.height())) /
                     2;
  const auto between = [part](std::uint8_t from, std::uint8_t to) {
    return static_cast<std::uint8_t>(std::lround(
        std::lerp(static_cast<float>(from), static_cast<float>(to), part)));
  };
  const Rgba8 from = rgb(surface.from);
  const Rgba8 to = rgb(surface.to);
  return {.r = between(from.r, to.r),
          .g = between(from.g, to.g),
          .b = between(from.b, to.b),
          .a = 255};
}

// Whether \a rect of \a image is filled with \a surface: its four corners.
testing::AssertionResult has_surface(const test::Image& image,
                                     const gfx::Rect& rect,
                                     const Surface& surface) {
  const auto left = static_cast<std::int32_t>(rect.x0);
  const auto top = static_cast<std::int32_t>(rect.y0);
  const auto right = static_cast<std::int32_t>(rect.x1) - 1;
  const auto bottom = static_cast<std::int32_t>(rect.y1) - 1;
  for (const auto& [x, y] : {std::pair{right, top}, std::pair{left, bottom},
                             std::pair{left, top}, std::pair{right, bottom}}) {
    testing::AssertionResult there =
        is_near(image.at(x, y), surface_at(surface, rect, x, y));
    if (!there) {
      return there << " at " << x << ", " << y;
    }
  }
  return testing::AssertionSuccess();
}

// The name of a color: '#' for black, that of lines and signs, and 'W' for
// white; 'o' for the light gray of windows and buttons, 'v' for the darker
// gray, 'b' for blue, 'e' for the green of the edge below a window and 'g' for
// the gold of its grips, whatever pixel of a surface it is; '?' for any other
// color.
char name_of(const Rgba8& there) {
  if (is_near(there, black)) {
    return '#';
  }
  if (is_near(there, white)) {
    return 'W';
  }
  constexpr int blue_least = 20;
  constexpr int gold_least = 40;
  constexpr int green_least = 6;
  constexpr int light_least = 0xA8;
  constexpr int gray_least = 0x70;
  if (there.b > there.r + blue_least) {
    return 'b';
  }
  if (there.r > there.b + gold_least) {
    return 'g';
  }
  if (there.g > there.r + green_least) {
    return 'e';
  }
  if (there.r != there.g || there.g != there.b || there.r < gray_least) {
    return '?';
  }
  return there.r < light_least ? 'v' : 'o';
}

// The pixels of \a area by the names of their colors, a row a line.
std::string picture(const test::Image& image, const gfx::Rect& area) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      rows += name_of(image.at(x, y));
    }
    rows += '\n';
  }
  return rows;
}

float seen(const gfx::Color& given) {
  return (0.3F * given.r) + (0.59F * given.g) + (0.11F * given.b);
}

// The pixels of \a image from (x, y) on that are near \a wanted, a row a line.
std::string pattern(const test::Image& image, const gfx::Rect& area,
                    const Rgba8& wanted) {
  std::string rows;
  for (auto y = static_cast<std::int32_t>(area.y0);
       y < static_cast<std::int32_t>(area.y1); y++) {
    for (auto x = static_cast<std::int32_t>(area.x0);
         x < static_cast<std::int32_t>(area.x1); x++) {
      rows += is_near(image.at(x, y), wanted) ? '#' : '.';
    }
    rows += '\n';
  }
  return rows;
}

std::int64_t count(const std::string& rows) {
  return std::ranges::count(rows, '#');
}

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 24,
      [flags](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
        const gfx::Color base{};
        look.draw_button_frame(context, rect, base, base, flags);
        look.draw_button_background(context, rect, base, flags);
      },
      dark);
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

TEST(WaimeaLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_waimea_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "waimea", the name
  //   "Waimea" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(waimealook::register_waimea_look(registry).has_value());
  const auto again = waimealook::register_waimea_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(waimealook::waimea_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "waimea");
  EXPECT_EQ(info.display_name, "Waimea");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(WaimeaLookTest, HasItsMeasuredColors) {
  // What is tested: waimea_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on (but for the titles of windows without
  //   the focus, which are as dark as measured); the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by.
  using enum ColorRole;
  const look::Palette light = waimealook::waimea_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = rgb(0xB4BBD9)},
        Role{.role = menu_item_text, .expected = black},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = rgb(chosen.to)},
        Role{.role = list_selected_item_text, .expected = white},
        Role{.role = menu_selected_background, .expected = rgb(chosen.to)},
        Role{.role = menu_selected_item_text, .expected = white},
        Role{.role = window_tab, .expected = blue},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_text, .expected = rgb(0x222222)},
        Role{.role = window_border, .expected = line},
        Role{.role = status_bar, .expected = rgb(0x708878)},
        Role{.role = tool_tip_background, .expected = white},
        Role{.role = tool_tip_text, .expected = black}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = waimealook::waimea_palette(dark);
    for (const Pair& pair :
         {Pair{.text = panel_text, .below = panel_background},
          Pair{.text = document_text, .below = document_background},
          Pair{.text = menu_item_text, .below = menu_background},
          Pair{.text = control_text, .below = control_background},
          Pair{.text = menu_selected_item_text,
               .below = menu_selected_background},
          Pair{.text = list_item_text, .below = list_background},
          Pair{.text = list_selected_item_text,
               .below = list_selected_background},
          Pair{.text = window_text, .below = window_tab},
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.3F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        waimealook::create_waimea_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(WaimeaLookTest, FollowsTheAccent) {
  // What is tested: waimea_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: title bars and progress bars have the accent, what is
  //   chosen is a dark tone of it, windows keep their color; text on yellow is
  //   black; the invalid color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = waimealook::waimea_palette(false, accent);
  EXPECT_EQ(palette.get(ColorRole::status_bar), accent);
  EXPECT_EQ(palette.get(ColorRole::window_tab), accent);
  for (const ColorRole role : {ColorRole::list_selected_background,
                               ColorRole::menu_selected_background}) {
    const gfx::Color tone = palette.get(role);
    EXPECT_GT(tone.g, tone.r + 0.1F) << static_cast<int>(role);
    EXPECT_LT(seen(tone), 0.2F) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xDFDFDF));
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  EXPECT_EQ(waimealook::waimea_palette(false, color(0xFFE000))
                .get(ColorRole::window_text),
            color(0x000000));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  const look::Palette own = waimealook::waimea_palette(false, broken);
  EXPECT_EQ(own.get(ColorRole::window_tab), color(0x5060A0));
  EXPECT_EQ(own.get(ColorRole::status_bar), color(0x708878));
}

TEST(WaimeaLookTest, LightsButtonsFromTheUpperRight) {
  // What is tested: a button of 80 x 24 in every state: its line and the four
  //   corners of its surface.
  // Success criteria: a black line around a gradient from the upper right to
  //   the lower left corner, as that of a title bar; the same under the mouse
  //   and disabled; on it has the blue of a menu's title, gray when disabled;
  //   pressed the gradient is turned; a second line in the default button.
  // Why it matters: the colors are all that tells what is pressed or on.
  const ControlStateFlags on = ControlState::activated;
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    Surface surface{};
  };
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .surface = button_surface},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .surface = button_surface},
        Case{.name = "hover",
             .flags = ControlState::hover,
             .surface = button_surface},
        Case{.name = "on", .flags = on, .surface = menu_title},
        Case{.name = "on, disabled",
             .flags = on | ControlState::disabled,
             .surface = gray_surface},
        Case{.name = "pressed",
             .flags = ControlState::clicked,
             .surface = turned(button_surface)},
        Case{.name = "on, pressed",
             .flags = on | ControlState::clicked,
             .surface = turned(menu_title)}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_TRUE(has_surface(image, {1, 1, 79, 23}, check.surface));
    for (const auto& [x, y] : {std::pair{0, 0}, std::pair{40, 0},
                               std::pair{79, 12}, std::pair{40, 23}}) {
      EXPECT_TRUE(is_near(image.at(x, y), line));
    }
  }
  const test::Image standard = button(ControlState::default_button);
  EXPECT_EQ(picture(standard, {40, 0, 41, 3}), "#\n#\no\n");
  EXPECT_EQ(picture(standard, {40, 21, 41, 24}), "o\n#\n#\n");
}

TEST(WaimeaLookTest, LinesTheFocus) {
  // What is tested: the upper rows of a button with the focus, at rest, pressed
  //   and on, of one in dark windows and of a disabled one.
  // Success criteria: a line inside the other one, blue on gray and white on
  //   blue; lighter in dark windows; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  EXPECT_TRUE(is_near(button(focused).at(40, 1), blue));
  EXPECT_EQ(picture(button(focused), {40, 0, 41, 3}), "#\nb\no\n");
  EXPECT_EQ(picture(button(focused | ControlState::clicked), {40, 0, 41, 3}),
            "#\nb\no\n");
  EXPECT_TRUE(is_near(button(focused, true).at(40, 1), rgb(menu_title.from)));
  EXPECT_EQ(picture(button(focused | ControlState::activated), {40, 0, 41, 3}),
            "#\nW\nb\n");
  EXPECT_EQ(picture(button(focused | ControlState::disabled), {40, 0, 41, 3}),
            "#\no\no\n");
}

TEST(WaimeaLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  for (const ControlState state :
       {ControlState::hover, ControlState::clicked, ControlState::activated}) {
    const test::Image image = button(flat | state);
    EXPECT_TRUE(is_near(image.at(40, 0), line));
    EXPECT_EQ(image.at(40, 12), button(state).at(40, 12));
  }
}

TEST(WaimeaLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the color a label is written in, the application's color
  //   being the text's: at rest, under the mouse, on, pressed and disabled; and
  //   one without a color of the application, as that of a check box, in the
  //   same states.
  // Success criteria: once, black, white on what is on, gray when disabled;
  //   beside a check box black also when that is on; none moves.
  // Why it matters: black on blue could hardly be read, and white on the window
  //   not at all.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = waimealook::waimea_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    waimealook::create_waimea_look()->draw_label(
        context, "Look", area, palette.get(ColorRole::control_background),
        flags | ControlState::is_control,
        layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                          .vertical = layout::VerticalAlignment::middle},
        is_button ? &given : nullptr);
    std::vector<Written> written;
    const gfx::DisplayListRef list = canvas.finish();
    for (const gfx::Op operation : list->ops()) {
      if (operation.code() == gfx::OpCode::draw_glyph_run) {
        const auto& run = operation.as<gfx::GlyphRunRecord>();
        written.push_back({.color = pixel(run.color), .origin = run.origin});
      }
    }
    return written;
  };
  struct Case {
    ControlStateFlags flags;
    Rgba8 on_button{};
    Rgba8 beside{};
  };
  for (const Case& check :
       {Case{.flags = {}, .on_button = black, .beside = black},
        Case{.flags = ControlState::hover, .on_button = black, .beside = black},
        Case{.flags = ControlState::activated,
             .on_button = white,
             .beside = black},
        Case{.flags = ControlState::clicked,
             .on_button = black,
             .beside = black},
        Case{
            .flags = ControlState::disabled, .on_button = gray, .beside = gray},
        Case{.flags = ControlStateFlags(ControlState::activated) |
                      ControlState::disabled,
             .on_button = pale,
             .beside = gray},
        Case{.flags = ControlState::flat, .on_button = black, .beside = black},
        Case{.flags =
                 ControlStateFlags(ControlState::flat) | ControlState::disabled,
             .on_button = gray,
             .beside = gray}}) {
    for (const bool is_button : {false, true}) {
      const std::vector<Written> rest = label({}, is_button);
      const std::vector<Written> once = label(check.flags, is_button);
      ASSERT_EQ(rest.size(), 1U);
      ASSERT_EQ(once.size(), 1U);
      EXPECT_TRUE(is_near(once.front().color,
                          is_button ? check.on_button : check.beside));
      EXPECT_EQ(once.front().origin, rest.front().origin);
    }
  }
}

test::Image mark(bool radio, ControlStateFlags flags, bool dark = false) {
  return drawn(
      13, 13,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        if (radio) {
          look.draw_radio_button(context, rect, {}, flags);
        } else {
          look.draw_check_box(context, rect, {}, flags);
        }
      },
      dark);
}

TEST(WaimeaLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 13 x 13 off, on, under
  //   the mouse, pressed and disabled, and a check box in between; and in dark
  //   windows.
  // Success criteria: a white field in a line, that of a radio button round; on
  //   it is the blue of a menu's title with a white cross, as on the button
  //   that closes a window, or a dot; in between a bar; the mouse changes
  //   nothing, pressed the field has the color of windows; disabled what is on
  //   is gray.
  // Why it matters: the mark is all that is on.
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  EXPECT_EQ(pattern(mark(false, on), {3, 3, 10, 10}, white),
            "#.....#\n"
            ".#...#.\n"
            "..#.#..\n"
            "...#...\n"
            "..#.#..\n"
            ".#...#.\n"
            "#.....#\n");
  EXPECT_EQ(pattern(mark(false, ControlState::partially_activated),
                    {2, 4, 11, 9}, white),
            ".........\n"
            ".#######.\n"
            ".#######.\n"
            ".#######.\n"
            ".........\n");
  EXPECT_TRUE(is_near(mark(false, {}).at(0, 0), line));
  EXPECT_TRUE(has_surface(mark(false, on), {1, 1, 12, 12}, menu_title));
  EXPECT_TRUE(
      has_surface(mark(false, on | disabled), {1, 1, 12, 12}, gray_surface));
  EXPECT_TRUE(is_near(mark(true, {}).at(0, 0), paper));
  for (const bool radio : {false, true}) {
    SCOPED_TRACE(radio);
    const test::Image off = mark(radio, {});
    EXPECT_LT(off.at(0, 6).g, 0x30);
    EXPECT_LT(off.at(6, 0).g, 0x30);
    EXPECT_EQ(picture(off, {2, 6, 11, 7}), "WWWWWWWWW\n");
    const test::Image marked = mark(radio, on);
    EXPECT_EQ(picture(marked, {6, 2, 7, 3}), "b\n");
    EXPECT_EQ(picture(marked, {6, 10, 7, 11}), "b\n");
    EXPECT_TRUE(is_near(marked.at(6, 6), white));
    for (std::int32_t i = 0; i < 13 * 13; i++) {
      EXPECT_EQ(mark(radio, ControlState::hover).at(i % 13, i / 13),
                off.at(i % 13, i / 13));
    }
    EXPECT_TRUE(is_near(mark(radio, ControlState::clicked).at(6, 6), paper));
    EXPECT_TRUE(is_near(mark(radio, on | disabled).at(6, 6), pale));
    EXPECT_EQ(picture(mark(radio, on | disabled), {6, 10, 7, 11}), "v\n");
    EXPECT_TRUE(is_near(mark(radio, disabled).at(6, 6), paper));
    EXPECT_TRUE(is_near(mark(radio, on, true).at(6, 6), white));
    EXPECT_TRUE(is_near(mark(radio, {}, true).at(6, 6), rgb(0x1A1A1A)));
  }
}

TEST(WaimeaLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels of its room differ clearly.
  // Why it matters: NewGUI draws the label without the look; without a line in
  //   the sign one would not find the focus.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < 13 * 13; i++) {
          const int step = std::abs(with.at(i % 13, i / 13).g -
                                    without.at(i % 13, i / 13).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(WaimeaLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), paper));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(WaimeaLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 32 x 15, off, on, and on but disabled.
  // Success criteria: off, a golden handle is at the left end of a gray field;
  //   on, it is at the right end and the field is green; gray when disabled.
  // Why it matters: NewGUI has this control and Waimea has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(32, 15,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 7, 32, 8}),
            "#ggggggggggggg#vvvvvvvvvvvvvvvv#\n");
  EXPECT_EQ(picture(toggle(on), {0, 7, 32, 8}),
            "#eeeeeeeeeeeeeeee#ggggggggggggg#\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {0, 7, 32, 8}),
            "#vvvvvvvvvvvvvvvv#vvvvvvvvvvvvv#\n");
}

TEST(WaimeaLookTest, FillsProgressBarsLikeTheEdgeOfAWindow) {
  // What is tested: a progress bar of 140 x 13 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: the green of the edge below a window up to the place
  //   given, light gray after it, in a line; the gradient is that of the whole
  //   bar, so that it does not move with the value; the application's color
  //   takes the place of the green with the same gradient.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 13,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0x708878);
  EXPECT_EQ(picture(image, {52, 6, 60, 7}), "eeeeoooo\n");
  EXPECT_TRUE(is_near(image.at(90, 6), lane));
  EXPECT_TRUE(is_near(image.at(30, 0), line));
  EXPECT_TRUE(is_near(image.at(0, 6), line));
  const test::Image done = progress(140, 0x708878);
  EXPECT_TRUE(has_surface(done, {1, 1, 139, 12}, edge_surface));
  EXPECT_EQ(done.at(30, 6), image.at(30, 6));
  const test::Image other = progress(140, 0x4E9A06);
  EXPECT_GT(other.at(138, 1).g, other.at(1, 11).g + 60);
  EXPECT_GT(other.at(70, 6).g, other.at(70, 6).r + 40);
  EXPECT_EQ(picture(progress(0, 0x708878), {0, 6, 4, 7}), "#ooo\n");
}

TEST(WaimeaLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held, with
  //   the focus and disabled, in both directions.
  // Success criteria: a gray groove of 5 whatever NewGUI gives, filled up to
  // the
  //   thumb if the application gives a second color, from below when upright;
  //   a thumb across it, 9 x 17 at a font of 12, golden as the grips of a
  //   window, whose gradient is turned while it is held; gray when disabled.
  // Why it matters: the thumb is what one takes; all that can be dragged is
  //   golden in this look.
  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(
        level ? 100 : 30, level ? 30 : 100,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& /*rect*/) {
          const gfx::Color bar = look.slider_bar_color(context.palette, {});
          look.draw_slider_bar(
              context,
              level ? gfx::Rect{0, 12, 100, 19} : gfx::Rect{12, 0, 19, 100}, {},
              filled ? color(0x00FF00) : bar, bar, 0.4F, {}, orientation);
        });
  };
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  const test::Image one = slider(across, false);
  EXPECT_EQ(picture(one, {50, 12, 51, 19}), "o\n#\nv\nv\nv\n#\no\n");
  EXPECT_TRUE(has_surface(one, {1, 14, 99, 17}, gray_surface));
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0xB0 && there.r < 0x60 && there.b < 0x60;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 15)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 15)));
  EXPECT_TRUE(is_green(slider(upright, true).at(15, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(15, 40)));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = waimealook::create_waimea_look();
  const gfx::Size size{std::round(9 * factor), std::round(17 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == across;
    return drawn(level ? 9 : 17, level ? 17 : 9,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  const gfx::Rect inside{1, 1, 8, 16};
  const test::Image rest = thumb({}, across);
  EXPECT_TRUE(has_surface(rest, inside, grip));
  EXPECT_TRUE(is_near(rest.at(0, 0), line));
  EXPECT_EQ(picture(thumb({}, upright), {0, 4, 17, 5}), "#ggggggggggggggg#\n");
  EXPECT_EQ(picture(thumb(ControlState::hover, across), inside),
            picture(rest, inside));
  const test::Image held = thumb(ControlState::clicked, across);
  EXPECT_TRUE(has_surface(held, inside, turned(grip)));
  EXPECT_EQ(picture(thumb(ControlState::disabled, across), {4, 8, 5, 9}),
            "v\n");
  EXPECT_EQ(picture(thumb(ControlState::focused, across), {4, 0, 5, 3}),
            "#\nb\ng\n");
}

TEST(WaimeaLookTest, TabsStandInARow) {
  // What is tested: the first and the second tab of 60 x 22 above their page
  //   and of 40 x 40 at the other sides, chosen, with the focus and not chosen,
  //   in the bar the look draws.
  // Success criteria: surfaces in lines, the chosen one in the blue of a menu's
  //   title, the others like buttons,
  //   also at the end where the second lies over the last pixel of the first;
  //   the line of the page goes on below them; the focus is a line inside.
  // Why it matters: NewGUI's tabs overlap by a pixel; without its line at the
  //   near end a tab would cover the one between the two.
  const auto tab = [](look::Border side, bool selected, std::int32_t index,
                      ControlStateFlags flags = {}) {
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    return drawn(
        level ? 60 : 40, level ? 22 : 40,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          gfx::Rect bar = rect;
          look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                              BorderStyle::fancy, side);
          if (selected) {
            look.draw_active_tab(context, rect, {}, flags, look::all_borders,
                                 side, index, index, 0, 1);
          } else {
            look.draw_inactive_tab(context, rect, {}, flags, look::all_borders,
                                   side, index, 0, 0, 1);
          }
        });
  };
  const gfx::Rect upper{30, 0, 31, 3};
  const gfx::Rect lower{57, 19, 60, 22};
  const auto above = look::Border::top;
  EXPECT_EQ(picture(tab(above, true, 0), upper), "#\nb\nb\n");
  EXPECT_TRUE(has_surface(tab(above, true, 0), {1, 1, 59, 21}, menu_title));
  EXPECT_EQ(picture(tab(above, true, 0), lower), "bb#\nbb#\n###\n");
  EXPECT_EQ(picture(tab(above, true, 0, ControlState::focused), upper),
            "#\nW\nb\n");
  for (const std::int32_t index : {0, 1}) {
    const test::Image other = tab(above, false, index);
    EXPECT_EQ(pattern(other, upper, line), "#\n.\n.\n");
    EXPECT_EQ(pattern(other, lower, line), "..#\n..#\n###\n");
    EXPECT_TRUE(has_surface(other, {1, 1, 59, 21}, button_surface));
  }
  for (const look::Border side : {look::Border::left, look::Border::right}) {
    for (const std::int32_t index : {0, 1}) {
      EXPECT_EQ(pattern(tab(side, false, index), {18, 0, 21, 2}, line),
                "###\n...\n");
    }
    EXPECT_EQ(picture(tab(side, true, 1), {0, 18, 2, 19}), "#b\n");
    EXPECT_EQ(picture(tab(side, true, 1), {38, 18, 40, 19}), "b#\n");
  }
}

TEST(WaimeaLookTest, FramesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's.
  // Success criteria: a line, but none above.
  // Why it matters: a second line below the bar would cut the chosen tab from
  //   its page.
  gfx::Rect inside{};
  const test::Image page =
      drawn(250, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_tab_content_frame(
                  context, rect, {},
                  look::all_borders & ~look::BorderFlags(look::Border::top));
              inside = rect;
            });
  EXPECT_EQ(picture(page, {247, 37, 250, 40}), "oo#\noo#\n###\n");
  EXPECT_EQ(picture(page, {0, 0, 3, 2}), "#oo\n#oo\n");
  EXPECT_EQ(inside, (gfx::Rect{2, 0, 248, 38}));
}

TEST(WaimeaLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 15 and one of 15 x 100 at rest, under
  //   the mouse, held and with nothing to scroll, with its buttons at rest,
  //   pressed and disabled.
  // Success criteria: a light gray lane in a line, a golden handle as the grips
  //   of a window, and buttons with arrows; the mouse changes nothing; the
  //   gradient of a pressed button is turned; with nothing to scroll there are
  //   neither buttons nor a handle.
  // Why it matters: the handle shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      ControlStateFlags button_flags = {},
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 100, upright ? 100 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 14, 14}, {}, {}, button_flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 86, 14, 99} : gfx::Rect{86, 1, 99, 14}, {},
              {}, button_flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, pressed_button);
          if (flags.has(ControlState::disabled)) {
            return;
          }
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 14, 60} : gfx::Rect{30, 1, 60, 14};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image level = bar(across, {});
  EXPECT_EQ(pattern(level, {20, 0, 21, 15}, line),
            "#\n.\n.\n.\n.\n.\n.\n.\n.\n.\n.\n.\n.\n.\n#\n");
  EXPECT_TRUE(is_near(level.at(20, 7), lane));
  EXPECT_TRUE(is_near(level.at(30, 1), line));
  EXPECT_TRUE(has_surface(level, {31, 2, 59, 13}, grip));
  EXPECT_TRUE(is_near(level.at(1, 1), line));
  EXPECT_TRUE(has_surface(level, {2, 2, 13, 13}, button_surface));
  const gfx::Rect left_arrow{5, 4, 9, 11};
  EXPECT_EQ(pattern(level, left_arrow, black),
            "...#\n"
            "..#.\n"
            ".#..\n"
            "#...\n"
            ".#..\n"
            "..#.\n"
            "...#\n");
  EXPECT_EQ(pattern(level, {90, 4, 94, 11}, black),
            "#...\n"
            ".#..\n"
            "..#.\n"
            "...#\n"
            "..#.\n"
            ".#..\n"
            "#...\n");
  const test::Image tall = bar(upright, {});
  EXPECT_EQ(pattern(tall, {4, 5, 11, 9}, black),
            "...#...\n"
            "..#.#..\n"
            ".#...#.\n"
            "#.....#\n");
  EXPECT_TRUE(has_surface(tall, {2, 31, 13, 59}, grip));
  for (const auto orientation : {across, upright}) {
    const gfx::Rect whole = orientation == across ? gfx::Rect{0, 0, 100, 15}
                                                  : gfx::Rect{0, 0, 15, 100};
    const std::string rest = picture(bar(orientation, {}), whole);
    EXPECT_EQ(picture(bar(orientation, ControlState::hover), whole), rest);
    EXPECT_EQ(picture(bar(orientation, ControlState::clicked), whole), rest);
    // nothing but the lane and its line
    EXPECT_EQ(count(pattern(bar(orientation, ControlState::disabled,
                                ControlState::disabled),
                            whole, lane)),
              98 * 13);
  }
  const test::Image pressed = bar(across, {}, {}, true);
  EXPECT_TRUE(has_surface(pressed, {2, 2, 13, 13}, turned(button_surface)));
  EXPECT_EQ(count(pattern(pressed, left_arrow, black)), 7);
  EXPECT_TRUE(waimealook::create_waimea_look()->has_scroll_bar_arrows());
}

TEST(WaimeaLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; the marks of an
  //   item at rest, chosen and disabled, and the sign of a submenu; the room
  //   for a shadow; the color of an open title's text; the margins of an item.
  // Success criteria: the bar is like a button with a line below; the open
  // title
  //   and the chosen item get lighter to the right, dark enough for white text;
  //   the mark is a cross of 7 x 7 in the color of the label; the measured sign
  //   of 5 x 9 leads to a submenu; no shadow;
  //   three pixels above and below the text.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 0, 37, 24};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {1, 18, 9, 19}), "oobbbbbb\n");
  EXPECT_EQ(picture(bar, {38, 22, 40, 25}), "oo\noo\n##\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{0, 32, 106, 48};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {0, 8, 18, 24}, text, {});
        look.draw_menu_item_mark(
            context, {0, 32, 18, 48},
            context.palette.get(ColorRole::menu_selected_item_text),
            ControlState::activated);
        look.draw_menu_item_mark(context, {0, 48, 18, 64}, text,
                                 ControlState::disabled);
        gfx::Rect arrow{90, 8, 100, 24};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  EXPECT_TRUE(is_near(menu.at(50, 4), rgb(0xB4BBD9)));
  for (const std::int32_t y : {32, 47}) {
    EXPECT_TRUE(is_near(menu.at(0, y), rgb(chosen.to)));
    EXPECT_TRUE(is_near(menu.at(105, y), rgb(chosen.from)));
  }
  const std::string cross =
      "#.....#\n"
      ".#...#.\n"
      "..#.#..\n"
      "...#...\n"
      "..#.#..\n"
      ".#...#.\n"
      "#.....#\n";
  EXPECT_EQ(pattern(menu, {5, 12, 12, 19}, black), cross);
  EXPECT_EQ(pattern(menu, {5, 36, 12, 43}, white), cross);
  EXPECT_EQ(pattern(menu, {5, 52, 12, 59}, gray), cross);
  EXPECT_EQ(pattern(menu, {92, 10, 98, 20}, black),
            "......\n"
            "#.....\n"
            ".#....\n"
            "..#...\n"
            "...#..\n"
            "....#.\n"
            "...#..\n"
            "..#...\n"
            ".#....\n"
            "#.....\n");
  const auto look = waimealook::create_waimea_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(look->menu_bar_item_text_color(waimealook::waimea_palette(dark)),
              color(0xFFFFFF));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
  const look::Insets margins =
      look->menu_item_margins(text::TextSystem::get_default());
  EXPECT_EQ(margins.top, 3);
  EXPECT_EQ(margins.bottom, 3);
}

TEST(WaimeaLookTest, MenusLetTheDesktopShowThrough) {
  // What is tested: the color of the look over a menu's material, and the
  //   background of a menu over blue and over white where the platform has
  //   materials (DrawContext::materials) and where it has none.
  // Success criteria: 60 percent white, as measured, or 80 percent of a dark
  //   gray; with materials what lies behind shows through once, without them
  //   the menu is opaque in the color it has over the original's desktop; text
  //   can be read over black and over white.
  // Why it matters: the translucent menus are what this window manager is known
  //   for; a tint drawn twice would hide what lies behind, a menu without
  //   anything behind it would be transparent.
  const auto look = waimealook::create_waimea_look();
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = waimealook::waimea_palette(dark);
    const auto tint = look->material_tint(look::Material::menu, palette);
    if (!tint.has_value()) {
      FAIL() << "the look has no tint";
    }
    EXPECT_NEAR(tint->a, dark ? 0.8F : 0.604F, 0.001F);
    const auto menu = [&](std::uint32_t behind, bool materials) {
      return drawn(
                 20, 20,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   context.canvas.fill_rect(rect, {.color = color(behind)});
                   context.materials = materials;
                   given.draw_menu_background(context, rect, {}, {});
                 },
                 dark)
          .at(10, 10);
    };
    for (const std::uint32_t behind : {0x4154A0U, 0xFFFFFFU, 0x000000U}) {
      EXPECT_TRUE(is_near(menu(behind, false),
                          pixel(palette.get(ColorRole::menu_background))));
      const Rgba8 there = menu(behind, true);
      const Rgba8 text = pixel(palette.get(ColorRole::menu_item_text));
      EXPECT_GT(std::abs(there.g - text.g), 0x70) << behind;
    }
    EXPECT_TRUE(is_near(menu(0x4154A0, true), menu(0x4154A0, false)));
    EXPECT_FALSE(is_near(menu(0xFFFFFF, true), menu(0x000000, true), 40));
  }
}

TEST(WaimeaLookTest, DropDownsHaveAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 110 x 24 at rest,
  //   under the mouse, pressed, with the focus and disabled; a button of the
  //   same size with a menu, at rest and on.
  // Success criteria: a button with an arrow behind a line, the same under the
  //   mouse, gray when disabled; the gradient of the
  //   part with the arrow is turned while pressed; the line of the focus where
  //   NewGUI leaves it visible; a button that is on has a white arrow.
  // Why it matters: the arrow tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(110, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves;
                   // the bar knows nothing of the focus
                   rect = {2, 2, 108, 22};
                   ControlStateFlags bar = flags;
                   bar.set(ControlState::focused, false);
                   look.draw_menu_field_background(context, rect, base, true,
                                                   bar);
                 });
  };
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const gfx::Rect whole{0, 0, 110, 24};
  const test::Image rest = field({});
  const gfx::Rect arrow{97, 10, 104, 14};
  EXPECT_EQ(pattern(rest, arrow, black),
            "#.....#\n"
            ".#...#.\n"
            "..#.#..\n"
            "...#...\n");
  EXPECT_EQ(count(pattern(rest, {91, 3, 92, 21}, line)), 18);
  EXPECT_TRUE(has_surface(rest, {1, 1, 109, 23}, button_surface));
  EXPECT_EQ(picture(field(ControlState::hover), whole), picture(rest, whole));
  const test::Image pressed = field(ControlState::clicked);
  EXPECT_EQ(count(pattern(pressed, arrow, black)), 7);
  EXPECT_TRUE(is_near(pressed.at(108, 1), rgb(button_surface.to)));
  EXPECT_LT(pressed.at(106, 3).g, rest.at(106, 3).g - 30);
  EXPECT_EQ(picture(pressed, {0, 0, 80, 24}), picture(rest, {0, 0, 80, 24}));
  EXPECT_TRUE(is_near(field(ControlState::focused).at(50, 1), blue));
  EXPECT_EQ(count(pattern(field(ControlState::disabled), arrow, gray)), 7);

  const auto with_menu = [](ControlStateFlags flags) {
    return drawn(110, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_button_frame(context, rect, base, base, flags);
                   look.draw_button_with_pop_up_background(context, rect, base,
                                                           flags);
                 });
  };
  EXPECT_EQ(count(pattern(with_menu({}), arrow, black)), 7);
  EXPECT_EQ(count(pattern(with_menu(ControlState::activated), arrow, white)),
            7);
}

TEST(WaimeaLookTest, NarrowDropDownsKeepTheirArrow) {
  // What is tested: a button with a menu that is as narrow as the room for the
  //   line and the arrow, 19 x 24, as NewGUI puts one beside a color.
  // Success criteria: the whole arrow in its middle, and no line before it.
  // Why it matters: without the arrow it is an empty button, whose menu nobody
  //   finds.
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const test::Image narrow =
      drawn(19, 24,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              const gfx::Color base{};
              look.draw_button_frame(context, rect, base, base, {});
              look.draw_button_with_pop_up_background(context, rect, base, {});
            });
  EXPECT_EQ(pattern(narrow, {5, 9, 14, 15}, black),
            ".........\n"
            ".#.....#.\n"
            "..#...#..\n"
            "...#.#...\n"
            "....#....\n"
            ".........\n");
}

TEST(WaimeaLookTest, ColorWellsHaveAnArrow) {
  // What is tested: the button of 24 x 24 that NewGUI draws beside a color
  //   (ColorWellStyle::expanded), at rest and while the picker is open.
  // Success criteria: the whole arrow in it, black on gray and white on the
  //   blue of a button that is on.
  // Why it matters: NewGUI puts the arrow where a label would be; with the
  //   room left beside labels nothing of it would be seen.
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const auto well = [](ControlStateFlags flags) {
    return drawn(72, 24,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_color_well(context, rect, {}, color(0xE88A1A),
                                        look::ColorWellStyle::expanded, flags);
                 });
  };
  const gfx::Rect button{52, 6, 68, 18};
  EXPECT_EQ(count(pattern(well({}), button, black)), 7);
  EXPECT_EQ(count(pattern(well(ControlState::activated), button, white)), 7);
}

TEST(WaimeaLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; a button each, whose gradient is turned while it
  // is held;
  //   the arrow is gray when disabled; nothing shows of what NewGUI has drawn
  //   below.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(waimealook::create_waimea_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    return drawn(13, 11,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  const gfx::Rect whole{0, 0, 13, 11};
  const gfx::Rect arrow{3, 3, 10, 7};
  EXPECT_EQ(pattern(button_of({}, up), arrow, black),
            "...#...\n"
            "..#.#..\n"
            ".#...#.\n"
            "#.....#\n");
  EXPECT_TRUE(is_near(button_of({}, up).at(6, 0), line));
  EXPECT_TRUE(has_surface(button_of({}, up), {1, 1, 12, 10}, button_surface));
  const test::Image held = button_of(ControlState::activated, down);
  EXPECT_TRUE(has_surface(held, {1, 1, 12, 10}, turned(button_surface)));
  EXPECT_EQ(pattern(held, arrow, black),
            "#.....#\n"
            ".#...#.\n"
            "..#.#..\n"
            "...#...\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), whole),
            picture(button_of({}, up), whole));
  const test::Image disabled = button_of(ControlState::disabled, down);
  EXPECT_EQ(count(pattern(disabled, arrow, gray)), 7);
  // NewGUI fills the button's view with another color first
  const test::Image filled =
      drawn(13, 11,
            [&](const look::ControlLook& look, look::DrawContext& context,
                gfx::Rect& rect) {
              context.canvas.fill_rect(rect, {.color = color(0x606060)});
              look.draw_stepper_button(context, rect, {}, {}, up);
            });
  const test::Image plain = button_of({}, up);
  for (std::int32_t i = 0; i < 13 * 11; i++) {
    EXPECT_EQ(filled.at(i % 13, i / 13), plain.at(i % 13, i / 13));
  }
}

TEST(WaimeaLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a white box in a line; with the focus a blue line
  //   inside that, a red one when invalid; the background named is the one
  //   drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = waimealook::create_waimea_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string corner;
  };
  const std::string rest = "####\n#WWW\n#WWW\n#WWW\n";
  const look::Palette light = waimealook::waimea_palette(false);
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .corner = rest},
        Case{.name = "hover", .flags = ControlState::hover, .corner = rest},
        Case{.name = "focus",
             .flags = ControlState::focused,
             .corner = "####\n#bbb\n#bWW\n#bWW\n"},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .corner = rest}}) {
    SCOPED_TRACE(check.name);
    const test::Image image =
        drawn(80, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, check.flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.corner);
    const auto background =
        look->text_control_background(light, {}, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), white));
  }
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const test::Image invalid = drawn(
        80, 23,
        [](const look::ControlLook& given, look::DrawContext& context,
           gfx::Rect& rect) {
          given.draw_text_control_border(context, rect, {},
                                         ControlState::invalid);
        },
        dark);
    EXPECT_GT(invalid.at(50, 1).r, invalid.at(50, 1).b + 80);
    const look::Palette palette = waimealook::waimea_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(WaimeaLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a gray line around a group, with room within; a dark one
  //   around a list, which is blue when it has the focus.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the blue one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_EQ(pattern(group, {0, 0, 3, 3}, rule), "###\n#..\n#..\n");
  EXPECT_EQ(pattern(group, {57, 37, 60, 40}, rule), "..#\n..#\n###\n");
  EXPECT_GE(inside.x0, 2);
  EXPECT_LE(inside.y1, 38);

  const auto list = [](ControlStateFlags flags) {
    return drawn(60, 40,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_scroll_view_frame(context, rect, {}, {}, {},
                                               BorderStyle::fancy, flags);
                 });
  };
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "###\n#oo\n#oo\n");
  EXPECT_EQ(picture(list(ControlState::focused), {57, 37, 60, 40}),
            "oob\noob\nbbb\n");
}

TEST(WaimeaLookTest, SplittersLookLikeTheEdgeOfAWindow) {
  // What is tested: the splitter of a split view beside each other, 6 x 60,
  //   and of one above each other, 60 x 6.
  // Success criteria: the green of the edge below a window between two lines,
  //   which lie at the sides when the views are beside each other.
  // Why it matters: the lines are all that shows that one can take it.
  const auto splitter = [](float width, float height) {
    return drawn(width, height,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_splitter(
                       context, rect,
                       context.palette.get(ColorRole::panel_background),
                       width < height ? layout::Orientation::horizontal
                                      : layout::Orientation::vertical);
                 });
  };
  const test::Image level = splitter(60, 6);
  EXPECT_EQ(picture(level, {30, 0, 31, 6}), "#\ne\ne\ne\ne\n#\n");
  EXPECT_TRUE(has_surface(level, {0, 1, 60, 5}, edge_surface));
  EXPECT_EQ(picture(splitter(6, 60), {0, 0, 6, 1}), "#eeee#\n");
  EXPECT_EQ(picture(splitter(6, 60), {0, 59, 6, 60}), "#eeee#\n");
}

TEST(WaimeaLookTest, WritesAllLabelsPlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain; the titles have the color of the text on
  //   buttons; the look wants the desktop's font.
  // Why it matters: labels in several fonts would be another look's.
  const auto look = waimealook::create_waimea_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    const look::Palette palette = waimealook::waimea_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::control_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(WaimeaLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: the colors of a chosen item of a menu, from edge to edge
  //   with white text; the mouse marks nothing; column titles are like buttons
  //   with a line at the right and below, turned while held; the arrows are
  //   thin lines.
  // Why it matters: the selection is what the next command acts on.
  const auto look = waimealook::create_waimea_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = waimealook::waimea_palette(dark);
    for (const look::ListKind kind :
         {look::ListKind::list, look::ListKind::outline,
          look::ListKind::columns, look::ListKind::sidebar_list,
          look::ListKind::sidebar_outline}) {
      SCOPED_TRACE(testing::Message()
                   << dark << ", " << static_cast<int>(kind));
      const auto row = [&](ControlStateFlags flags) {
        return drawn(
            100, 21,
            [kind, flags](const look::ControlLook& given,
                          look::DrawContext& context, gfx::Rect& rect) {
              given.draw_list_row(context, rect, {}, flags, kind);
            },
            dark);
      };
      EXPECT_TRUE(is_near(row(selected).at(0, 0), rgb(chosen.to)));
      EXPECT_TRUE(is_near(row(selected).at(99, 20), rgb(chosen.from)));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0xFFFFFF));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xF0F0F0 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x1A1A1A : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 20,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                   given.draw_column_title_separator(
                       context, rect, {}, {}, layout::Orientation::vertical);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_EQ(picture(title(flags), {0, 0, 3, 2}), "ooo\nooo\n");
    EXPECT_EQ(picture(title(flags), {77, 17, 80, 20}), "oo#\noo#\n###\n");
    EXPECT_TRUE(is_near(title(flags).at(0, 18),
                        surface_at(button_surface, {0, 0, 80, 19}, 0, 18)));
    EXPECT_TRUE(is_near(title(flags).at(78, 0),
                        surface_at(button_surface, {0, 0, 80, 19}, 78, 0)));
  }
  const test::Image held = title(ControlState::clicked);
  EXPECT_TRUE(is_near(held.at(0, 18), surface_at(turned(button_surface),
                                                 {0, 0, 80, 19}, 0, 18)));
  const auto latch = [](bool open) {
    return drawn(11, 11,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(pattern(latch(true), {2, 3, 9, 7}, black),
            "#.....#\n"
            ".#...#.\n"
            "..#.#..\n"
            "...#...\n");
  EXPECT_EQ(pattern(latch(false), {3, 2, 7, 9}, black),
            "#...\n"
            ".#..\n"
            "..#.\n"
            "...#\n"
            "..#.\n"
            ".#..\n"
            "#...\n");
}

TEST(WaimeaLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons and
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   13 and 32 x 15 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = waimealook::create_waimea_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 8);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(32 * factor), std::round(15 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(WaimeaLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = waimealook::create_waimea_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = waimealook::waimea_palette(false);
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
