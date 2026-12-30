// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liboceandreamlook/ocean_dream_look.hpp>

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
test::Image drawn_in(const look::Palette& palette, float width, float height,
                     const Drawing& draw) {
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
  draw(*oceandreamlook::create_ocean_dream_look(), context, rect);
  gfx::SkiaBackend backend;
  auto image = test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    ADD_FAILURE() << image.error().message;
    return {};
  }
  return *image;
}

test::Image drawn(float width, float height, const Drawing& draw,
                  bool dark = false) {
  return drawn_in(oceandreamlook::ocean_dream_palette(dark), width, height,
                  draw);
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

// The colors measured with Ocean Dream in Debian 3.1
// (docs/ocean-dream-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xEEEEE0);
constexpr Rgba8 water = rgb(0x5F7CA8);
constexpr Rgba8 pale = rgb(0xF5F5F5);
constexpr Rgba8 gray = rgb(0x747474);
constexpr Rgba8 brown = rgb(0x2D2D2A);
constexpr Rgba8 face = rgb(0xDDDDD0);

// The name of a color of the original's controls; '?' for any other.
char name_of(const Rgba8& there) {
  struct Name {
    std::uint32_t color = 0;
    char name = ' ';
  };
  // '#' is black, 'W' white, 'a' the accent; 'l', 'k' and 'm' the lines around
  // buttons, handles and fields; 'o', 'h', 'q', 'x' buttons at rest, under the
  // mouse, on and disabled
  for (const Name& check : {Name{.color = 0x000000, .name = '#'},
                            Name{.color = 0xFFFFFF, .name = 'W'},
                            Name{.color = 0x5F7CA8, .name = 'a'},
                            Name{.color = 0xEEEEE0, .name = '.'},
                            Name{.color = 0x5B5B50, .name = 'l'},
                            Name{.color = 0x676751, .name = 'k'},
                            Name{.color = 0xADAD86, .name = 'm'},
                            Name{.color = 0xDDDDD0, .name = 'o'},
                            Name{.color = 0xFFFFF0, .name = 'h'},
                            Name{.color = 0xCCCCC0, .name = 'q'},
                            Name{.color = 0xD6D6D6, .name = 'x'},
                            Name{.color = 0xCACAB7, .name = 'c'},
                            Name{.color = 0xDCDCC3, .name = 'd'},
                            Name{.color = 0xB5B58F, .name = 'b'},
                            Name{.color = 0xA2A28A, .name = 'e'},
                            Name{.color = 0xC3C3A0, .name = 't'},
                            Name{.color = 0xF5F5F5, .name = 'f'},
                            Name{.color = 0xE9E9E9, .name = 'n'},
                            Name{.color = 0xE6E6E0, .name = 'u'},
                            Name{.color = 0x9B9B83, .name = 'G'},
                            Name{.color = 0x969696, .name = 'g'},
                            Name{.color = 0xE7E774, .name = 'y'},
                            Name{.color = 0xF9F9F4, .name = 'w'},
                            Name{.color = 0x2D2D2A, .name = 'r'}}) {
    if (is_near(there, rgb(check.color), 1)) {
      return check.name;
    }
  }
  return '?';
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

// A row of the names in a column of \a image, from \a y0 to \a y1.
std::string column(const test::Image& image, std::int32_t x, std::int32_t y0,
                   std::int32_t y1) {
  std::string names;
  for (std::int32_t y = y0; y < y1; y++) {
    names += name_of(image.at(x, y));
  }
  return names;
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
      80, 25,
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

TEST(OceanDreamLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_ocean_dream_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "ocean-dream", the name
  //   "Ocean Dream" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(oceandreamlook::register_ocean_dream_look(registry).has_value());
  const auto again = oceandreamlook::register_ocean_dream_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found = registry.find(oceandreamlook::ocean_dream_look_id,
                                   gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "ocean-dream");
  EXPECT_EQ(info.display_name, "Ocean Dream");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(OceanDreamLookTest, HasItsMeasuredColors) {
  // What is tested: ocean_dream_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by.
  using enum ColorRole;
  const look::Palette light = oceandreamlook::ocean_dream_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = paper},
        Role{.role = menu_item_text, .expected = black},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = pale},
        Role{.role = document_background, .expected = pale},
        Role{.role = list_selected_background, .expected = water},
        Role{.role = list_selected_item_text, .expected = pale},
        Role{.role = menu_selected_background, .expected = water},
        Role{.role = menu_selected_item_text, .expected = pale},
        Role{.role = window_text, .expected = black},
        Role{.role = window_inactive_text, .expected = white},
        Role{.role = window_border, .expected = rgb(0x2D2D2D)},
        Role{.role = window_inactive_border, .expected = rgb(0x2D2D2D)},
        Role{.role = control_border, .expected = rgb(0xADAD86)},
        Role{.role = status_bar, .expected = water},
        Role{.role = tool_tip_background, .expected = paper},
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
    const look::Palette palette = oceandreamlook::ocean_dream_palette(dark);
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
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.3F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        oceandreamlook::create_ocean_dream_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(OceanDreamLookTest, FollowsTheAccent) {
  // What is tested: ocean_dream_palette() with a green, a yellow, a dark red
  //   and an invalid accent, and a default button in each.
  // Success criteria: progress bars, chosen rows and chosen items of menus have
  //   the accent, whose text is black on yellow and nearly white on the others;
  //   so has the inner line of the default button; windows and the surface of
  //   the button stay; the invalid color (a NaN) gives the original's blue.
  // Why it matters: in the original too the accent changes only these; a NaN
  //   would draw nothing.
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(oceandreamlook::ocean_dream_palette(false, broken)
                .get(ColorRole::status_bar),
            color(0x5F7CA8));
  struct Case {
    std::uint32_t accent = 0;
    Rgba8 text{};
  };
  for (const Case& check : {Case{.accent = 0x4E9A06, .text = pale},
                            Case{.accent = 0xFFE000, .text = black},
                            Case{.accent = 0x600000, .text = pale}}) {
    SCOPED_TRACE(check.accent);
    const look::Palette palette =
        oceandreamlook::ocean_dream_palette(false, color(check.accent));
    for (const ColorRole role :
         {ColorRole::status_bar, ColorRole::list_selected_background,
          ColorRole::menu_selected_background}) {
      EXPECT_EQ(palette.get(role), color(check.accent));
    }
    for (const ColorRole role : {ColorRole::list_selected_item_text,
                                 ColorRole::menu_selected_item_text}) {
      EXPECT_TRUE(is_near(pixel(palette.get(role)), check.text));
    }
    EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xEEEEE0));
    const test::Image image =
        drawn_in(palette, 80, 25,
                 [](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
                   look.draw_button_frame(context, rect, {}, {},
                                          ControlState::default_button);
                 });
    EXPECT_TRUE(is_near(image.at(40, 3), rgb(check.accent)));
    EXPECT_TRUE(is_near(image.at(40, 12), face));
  }
}

TEST(OceanDreamLookTest, ButtonsHaveMissingCorners) {
  // What is tested: the corners of a button of 80 x 25 in every state, and the
  //   default one.
  // Success criteria: as measured: a line without its corner pixels, inside it
  //   a white edge above and at the left and a darker one below and at the
  //   right, which change places while pressed and when on; another surface for
  //   each state; the default one has a second line, in the accent color.
  // Why it matters: these fine lines are what one knows this look by.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string first;
    std::string last;
  };
  const ControlStateFlags on = ControlState::activated;
  const std::string pressed_first = ".lll\nlccc\nlcqq\nlcqq\n";
  const std::string pressed_last = "qqWl\nqqWl\nWWWl\nlll.\n";
  for (const Case& check : {Case{.name = "rest",
                                 .flags = {},
                                 .first = ".lll\nlWWW\nlWoo\nlWoo\n",
                                 .last = "oocl\noocl\ncccl\nlll.\n"},
                            Case{.name = "disabled",
                                 .flags = ControlState::disabled,
                                 .first = ".lll\nlWWW\nlWxx\nlWxx\n",
                                 .last = "xxcl\nxxcl\ncccl\nlll.\n"},
                            Case{.name = "disabled, on",
                                 .flags = on | ControlState::disabled,
                                 .first = ".lll\nlccc\nlcxx\nlcxx\n",
                                 .last = "xxWl\nxxWl\nWWWl\nlll.\n"},
                            Case{.name = "hover",
                                 .flags = ControlState::hover,
                                 .first = ".lll\nlWWW\nlWhh\nlWhh\n",
                                 .last = "hhcl\nhhcl\ncccl\nlll.\n"},
                            Case{.name = "pressed",
                                 .flags = ControlState::clicked,
                                 .first = pressed_first,
                                 .last = pressed_last},
                            Case{.name = "on",
                                 .flags = on,
                                 .first = pressed_first,
                                 .last = pressed_last},
                            Case{.name = "on, hover",
                                 .flags = on | ControlState::hover,
                                 .first = pressed_first,
                                 .last = pressed_last}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), check.first);
    EXPECT_EQ(picture(image, {76, 21, 80, 25}), check.last);
  }
  const test::Image standard = button(ControlState::default_button);
  EXPECT_EQ(picture(standard, {0, 0, 6, 6}),
            ".lllll\n"
            "lWWWWW\n"
            "lWoooo\n"
            "lWooaa\n"
            "lWoaoo\n"
            "lWoaoo\n");
}

TEST(OceanDreamLookTest, IsDarkInDarkWindows) {
  // What is tested: a button at rest, under the mouse and on in dark windows.
  // Success criteria: what the original's engine makes of a dark theme: each is
  //   darker than half of white, on is the darkest, under the mouse the
  //   lightest.
  // Why it matters: nobody could read the light text on light surfaces.
  EXPECT_TRUE(is_near(button({}, true).at(40, 12), rgb(0x50504A)));
  EXPECT_TRUE(
      is_near(button(ControlState::hover, true).at(40, 12), rgb(0x62625C)));
  EXPECT_TRUE(
      is_near(button(ControlState::activated, true).at(40, 12), rgb(0x34342F)));
  EXPECT_TRUE(is_near(button({}, true).at(40, 0), rgb(0x1F1F1E)));
}

TEST(OceanDreamLookTest, DotsTheFocus) {
  // What is tested: the upper left corner of a button with the focus, at rest,
  //   disabled and in dark windows.
  // Success criteria: as measured, a line of black dots three pixels inside, in
  //   dark windows of light ones; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  EXPECT_EQ(picture(button(focused), {2, 2, 8, 7}),
            "oooooo\n"
            "o#o#o#\n"
            "oooooo\n"
            "o#oooo\n"
            "oooooo\n");
  EXPECT_EQ(count(pattern(button(focused | ControlState::disabled),
                          {0, 0, 80, 25}, black)),
            0);
  EXPECT_TRUE(is_near(button(focused, true).at(3, 3), rgb(0xE6E6E0)));
}

TEST(OceanDreamLookTest, FlatButtonsRiseUnderTheMouse) {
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
    EXPECT_EQ(column(image, 40, 0, 1), "l");
    EXPECT_EQ(image.at(40, 12), button(state).at(40, 12));
  }
}

TEST(OceanDreamLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the color a label is written in, the application's color
  //   being the text's: at rest, under the mouse, on, pressed and disabled; and
  //   one without a color of the application, as that of a check box, in the
  //   same states.
  // Success criteria: once, black in every state, also on what is on; when
  //   disabled gray, with a white copy a pixel below and to the right of it; it
  //   does not move while the button is pressed.
  // Why it matters: the original's disabled labels look engraved by the copy.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = oceandreamlook::ocean_dream_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    oceandreamlook::create_ocean_dream_look()->draw_label(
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
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::activated),
        ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::disabled),
        ControlStateFlags(ControlState::activated) | ControlState::disabled,
        ControlStateFlags(ControlState::flat),
        ControlStateFlags(ControlState::flat) | ControlState::disabled}) {
    for (const bool is_button : {false, true}) {
      const std::vector<Written> rest = label({}, is_button);
      const std::vector<Written> once = label(flags, is_button);
      ASSERT_EQ(rest.size(), 1U);
      const bool disabled = flags.has(ControlState::disabled);
      ASSERT_EQ(once.size(), disabled ? 2U : 1U);
      EXPECT_TRUE(is_near(once.back().color, disabled ? gray : black));
      EXPECT_EQ(once.back().origin, rest.front().origin);
      if (disabled) {
        EXPECT_TRUE(is_near(once.front().color, white));
        EXPECT_EQ(once.front().origin.x, rest.front().origin.x + 1);
        EXPECT_EQ(once.front().origin.y, rest.front().origin.y + 1);
      }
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

TEST(OceanDreamLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 13 x 13 off, on, under
  //   the mouse and disabled, and a check box in between.
  // Success criteria: as measured: a square of 11 x 11 and a disk of 12 x 12
  //   with a light and a dark edge and no line around them; on, the edges
  //   change places around a blue square or dot; the one under the mouse has a
  //   yellow edge; a groove for the one in between.
  // Why it matters: the mark is all that is on.
  const ControlStateFlags on = ControlState::activated;
  const auto shows = [](ControlStateFlags flags) {
    return picture(mark(false, flags), {1, 1, 12, 6});
  };
  EXPECT_EQ(shows({}),
            ".WWWWWWWWW.\n"
            "Woooooooooe\n"
            "Woooooooooe\n"
            "Woooooooooe\n"
            "Woooooooooe\n");
  EXPECT_EQ(shows(on),
            ".eeeeeeeee.\n"
            "eoooooooooW\n"
            "eoooooooooW\n"
            "eooaaaaaooW\n"
            "eooaaaaaooW\n");
  EXPECT_EQ(shows(ControlState::hover).substr(12, 12), "Whhhhhhhhhy\n");
  EXPECT_EQ(shows(on | ControlState::disabled).substr(36, 12), "gxxaaaaaxxW\n");
  EXPECT_EQ(column(mark(false, {}), 6, 0, 13), ".Woooooooooe.");
  EXPECT_EQ(column(mark(false, on), 6, 0, 13), ".eooaaaaaooW.");
  EXPECT_EQ(
      picture(mark(false, ControlState::partially_activated), {1, 1, 12, 4}),
      ".eeeeeeee..\n"
      "eWWWWWWWWeW\n"
      "eW.......eW\n");
  EXPECT_EQ(picture(mark(true, on), {0, 0, 12, 12}),
            "....eeee....\n"
            "..eeooooeW..\n"
            ".eooooooooW.\n"
            ".eooaaaaooW.\n"
            "eooaaaaaaooW\n"
            "eooaaaaaaooW\n"
            "eooaaaaaaooW\n"
            "eooaaaaaaooW\n"
            ".eooaaaaooW.\n"
            ".eooooooooW.\n"
            "..WWooooWW..\n"
            "....WWWW....\n");
  EXPECT_EQ(picture(mark(true, {}), {0, 5, 12, 6}), "Wooooooooooe\n");
  EXPECT_LT(mark(false, {}, true).at(6, 6).g, 0x60);
  EXPECT_TRUE(is_near(mark(false, on, true).at(6, 6), water));
}

TEST(OceanDreamLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels of its room differ clearly.
  // Why it matters: NewGUI draws the label without the look; without dots
  //   around the sign one would not find the focus.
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

TEST(OceanDreamLookTest, DrawsTheIconOfAToolButton) {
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

TEST(OceanDreamLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 36 x 16, off, on, with the focus and on but
  //   disabled.
  // Success criteria: a handle, off at the left end of a lane, on at the right
  //   end of a blue one; no blue when disabled; dots for the focus.
  // Why it matters: NewGUI has this control and GNOME 2 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(36, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  EXPECT_EQ(picture(toggle({}), {0, 8, 36, 9}),
            "kW............bk" + std::string(19, 't') + "k\n");
  EXPECT_EQ(picture(toggle(on), {0, 8, 36, 9}),
            "kt" + std::string(18, 'a') + "kW............bk\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {0, 8, 36, 9}),
            "k" + std::string(19, 't') + "kWxxxxxxxxxxxxgk\n");
  EXPECT_TRUE(is_near(toggle(ControlState::focused).at(3, 3), black));
}

TEST(OceanDreamLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 140 x 20 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: as measured, a lane in a line, and in it the color up to
  //   the place given, with a pixel of the lane around it.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 20,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0x5F7CA8);
  EXPECT_EQ(picture(image, {0, 0, 4, 4}), ".kkk\nkttt\nktaa\nktaa\n");
  EXPECT_EQ(picture(image, {52, 9, 60, 10}), "aaaatttt\n");
  EXPECT_EQ(picture(progress(140, 0x5F7CA8), {136, 16, 140, 20}),
            "aatk\naatk\ntttk\nkkk.\n");
  EXPECT_EQ(picture(progress(0, 0x5F7CA8), {0, 9, 5, 10}), "ktttt\n");
  EXPECT_TRUE(is_near(progress(140, 0x4E9A06).at(70, 9), rgb(0x4E9A06)));
}

TEST(OceanDreamLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, with the
  //   focus and disabled, in both directions.
  // Success criteria: as measured, a lane of 5 whatever NewGUI gives, and a
  //   thumb of 31 x 15 at a font of 12 with three grips; the lane is filled up
  //   to the thumb if the application gives a second color, from below when
  //   upright.
  // Why it matters: the thumb is what one takes.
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
  EXPECT_EQ(column(slider(across, false), 50, 12, 19), ".ktttk.");
  EXPECT_EQ(picture(slider(upright, false), {12, 50, 19, 51}), ".ktttk.\n");
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0xF0 && there.r < 0x10 && there.b < 0x10;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 15)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 15)));
  EXPECT_TRUE(is_green(slider(upright, true).at(15, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(15, 40)));

  const auto look = oceandreamlook::create_ocean_dream_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  EXPECT_EQ(look->slider_thumb_size(system, across),
            (gfx::Size{std::round(31 * factor), std::round(15 * factor)}));
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{std::round(15 * factor), std::round(31 * factor)}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == across;
    return drawn(level ? 31 : 15, level ? 15 : 31,
                 [&](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  EXPECT_EQ(picture(thumb({}, across), {0, 0, 31, 6}),
            ".kkkkkkkkkkkkkkkkkkkkkkkkkkkkk.\n"
            "kWWWWWWWWWWWWWWWWWWWWWWWWWWWWWk\n"
            "kW...........................bk\n"
            "kW...........................bk\n"
            "kW.........b..b..b...........bk\n"
            "kW.........bW.bW.bW..........bk\n");
  EXPECT_EQ(column(thumb({}, across), 11, 0, 15), "kW..bbbbbb...bk");
  EXPECT_EQ(column(thumb({}, across), 12, 0, 15), "kW...WWWWWW..bk");
  EXPECT_EQ(picture(thumb({}, upright), {0, 11, 15, 13}),
            "kW..bbbbbb...bk\nkW...WWWWWW..bk\n");
  EXPECT_EQ(column(thumb(ControlState::hover, across), 11, 0, 15),
            "kWooeeeeeeoooek");
  EXPECT_EQ(column(thumb(ControlState::disabled, across), 11, 0, 15),
            "kWxxggggggxxxgk");
  EXPECT_TRUE(is_near(thumb(ControlState::focused, across).at(2, 2), black));
}

TEST(OceanDreamLookTest, TabsStandInARow) {
  // What is tested: a tab of 60 x 26 above its page and of 40 x 40 at the other
  //   sides, chosen, with the focus and not chosen, in the bar the look draws.
  // Success criteria: as measured, the chosen tab stands three pixels over the
  //   others, has the color of its page and is open towards it; the others are
  //   lighter, and the line of the page goes on below them.
  // Why it matters: the chosen tab says which page one sees.
  const auto tab = [](look::Border side, bool selected,
                      ControlStateFlags flags = {}) {
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    return drawn(
        level ? 80 : 40, level ? 26 : 60,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          gfx::Rect bar = rect;
          look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                              BorderStyle::fancy, side);
          rect = level ? gfx::Rect{0, 0, 60, 26} : gfx::Rect{0, 0, 40, 40};
          if (selected) {
            look.draw_active_tab(context, rect, {}, flags, look::all_borders,
                                 side, 0, 0, 0, 1);
          } else {
            look.draw_inactive_tab(context, rect, {}, flags, look::all_borders,
                                   side, 1, 0, 0, 1);
          }
        });
  };
  const auto above = look::Border::top;
  const test::Image chosen = tab(above, true);
  EXPECT_EQ(picture(chosen, {0, 0, 4, 4}), ".lll\nlWWW\nlWoo\nlWoo\n");
  EXPECT_EQ(picture(chosen, {56, 0, 60, 3}), "lll.\nWWWl\noocl\n");
  EXPECT_EQ(picture(chosen, {56, 23, 62, 26}), "oocl..\noocl..\nooooll\n");
  const test::Image other = tab(above, false);
  EXPECT_EQ(column(other, 30, 0, 26), "...lW" + std::string(20, 'u') + "l");
  EXPECT_EQ(column(other, 70, 0, 26), std::string(25, '.') + "l");
  EXPECT_EQ(picture(tab(above, true, ControlState::focused), {3, 3, 8, 7}),
            "ooooo\n"
            "o#o#o\n"
            "ooooo\n"
            "o#ooo\n");
  EXPECT_EQ(column(tab(look::Border::bottom, false), 30, 0, 26),
            "l" + std::string(20, 'u') + "cl...");
  EXPECT_EQ(column(tab(look::Border::bottom, true), 30, 0, 26),
            std::string(24, 'o') + "cl");
  EXPECT_EQ(picture(tab(look::Border::left, false), {0, 20, 40, 21}),
            "...lW" + std::string(34, 'u') + "l\n");
  EXPECT_EQ(picture(tab(look::Border::left, true), {0, 20, 40, 21}),
            "lW" + std::string(38, 'o') + "\n");
  EXPECT_EQ(picture(tab(look::Border::right, false), {0, 20, 40, 21}),
            "l" + std::string(34, 'u') + "cl...\n");
}

TEST(OceanDreamLookTest, FramesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's, and the color the look names for what stands on it.
  // Success criteria: as measured, a surface like a button's, in its line, with
  //   none above; the color named is that of the surface.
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
  EXPECT_EQ(picture(page, {246, 36, 250, 40}), "oocl\noocl\ncccl\nllll\n");
  EXPECT_EQ(picture(page, {0, 1, 4, 3}), "lWoo\nlWoo\n");
  EXPECT_EQ(inside, (gfx::Rect{2, 0, 248, 38}));
  EXPECT_EQ(oceandreamlook::create_ocean_dream_look()->tab_background(
                oceandreamlook::ocean_dream_palette(false)),
            color(0xDDDDD0));
}

TEST(OceanDreamLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 15 and one of 15 x 100 at rest and
  //   with nothing to scroll, with its buttons at rest, under the mouse and
  //   pressed, and the handle under the mouse.
  // Success criteria: as measured, a lane in a line that is that of the buttons
  //   and the handle too, which have the color of windows; under the mouse they
  //   are darker, pressing changes no more; with nothing to scroll the handle
  //   takes all the room.
  // Why it matters: the handle shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 100, upright ? 100 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(
              context, rect, {},
              flags.has(ControlState::disabled) ? flags : ControlStateFlags{},
              orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 14, 14}, {}, {}, flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 86, 14, 99} : gfx::Rect{86, 1, 99, 14}, {},
              {}, flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, false);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 14, 64} : gfx::Rect{30, 1, 64, 14};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image tall = bar(upright, {});
  EXPECT_EQ(picture(tall, {0, 0, 15, 17}),
            ".kkkkkkkkkkkkk.\n"
            "kWWWWWWWWWWWWWk\n"
            "kW...........bk\n"
            "kW...........bk\n"
            "kW...........bk\n"
            "kW.....#.....bk\n"
            "kW....###....bk\n"
            "kW...#####...bk\n"
            "kW..#######..bk\n"
            "kW...........bk\n"
            "kW...........bk\n"
            "kW...........bk\n"
            "kW...........bk\n"
            "kWbbbbbbbbbbbbk\n"
            "kkkkkkkkkkkkkkk\n"
            "ktttttttttttttk\n"
            "ktttttttttttttk\n");
  EXPECT_EQ(picture(tall, {0, 90, 15, 95}),
            "kW...........bk\n"
            "kW..#######..bk\n"
            "kW...#####...bk\n"
            "kW....###....bk\n"
            "kW.....#.....bk\n");
  EXPECT_EQ(column(tall, 4, 29, 65), "tkW...........b..b..b............bkt");
  EXPECT_EQ(picture(tall, {0, 43, 15, 45}),
            "kW..bbbbbb...bk\nkW...WWWWWW..bk\n");
  const test::Image level = bar(across, {});
  EXPECT_EQ(picture(level, {0, 4, 15, 11}),
            "kW......#....bk\n"
            "kW.....##....bk\n"
            "kW....###....bk\n"
            "kW...####....bk\n"
            "kW....###....bk\n"
            "kW.....##....bk\n"
            "kW......#....bk\n");
  EXPECT_EQ(picture(level, {85, 7, 100, 8}), "kW....####...bk\n");
  EXPECT_EQ(column(level, 44, 0, 15), "kW...WWWWWW..bk");
  for (const ControlStateFlags state :
       {ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::hover) | ControlState::clicked}) {
    const test::Image hovered =
        bar(upright, state, state.has(ControlState::clicked));
    EXPECT_EQ(picture(hovered, {0, 3, 15, 4}), "kWoooooooooooek\n");
    EXPECT_EQ(picture(hovered, {0, 35, 15, 36}), "kWoooooooooooek\n");
  }
  EXPECT_EQ(column(bar(upright, ControlState::disabled), 2, 12, 18), ".bkkW.");
  EXPECT_EQ(picture(bar(across, ControlState::disabled), {12, 7, 18, 8}),
            ".bkkW.\n");
  EXPECT_TRUE(
      oceandreamlook::create_ocean_dream_look()->has_scroll_bar_arrows());
}

TEST(OceanDreamLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; the marks of an
  //   item at rest, chosen and disabled, and the arrow of a submenu; the room
  //   for a shadow; the color of an open title's text; the margins of an item.
  // Success criteria: as measured, two lines below the bar and an edge like
  //   that of buttons in the menu; the open title and the chosen item have the
  //   accent color and no corners; a tick in the color of the label; no shadow.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 25,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 1, 37, 22};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {2, 0, 6, 4}), "....\n..aa\n.aaa\n.aaa\n");
  EXPECT_EQ(column(bar, 50, 21, 25), "..dw");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{1, 32, 105, 53};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {0, 8, 21, 24}, text, {});
        look.draw_menu_item_mark(context, {0, 56, 21, 72}, text,
                                 ControlState::disabled);
        gfx::Rect arrow{90, 8, 100, 24};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  EXPECT_EQ(picture(menu, {0, 0, 3, 3}), "WWW\nW..\nW..\n");
  EXPECT_EQ(picture(menu, {103, 93, 106, 96}), "..d\n..d\nddd\n");
  EXPECT_EQ(picture(menu, {0, 31, 4, 35}), "W...\nW.aa\nWaaa\nWaaa\n");
  EXPECT_EQ(count(pattern(menu, {90, 8, 100, 24}, black)), 25);
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor == 1) {
    EXPECT_EQ(pattern(menu, {8, 12, 16, 20}, black),
              "......#.\n"
              "......#.\n"
              ".....##.\n"
              "....##..\n"
              "....#...\n"
              "##.#....\n"
              "..##....\n"
              "...#....\n");
    EXPECT_EQ(count(pattern(menu, {8, 60, 16, 68}, gray)), 13);
  }
  const auto look = oceandreamlook::create_ocean_dream_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(look->menu_bar_item_text_color(
                  oceandreamlook::ocean_dream_palette(dark)),
              color(0xF5F5F5));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
  const look::Insets margins =
      look->menu_item_margins(text::TextSystem::get_default());
  EXPECT_EQ(margins.top, 3);
  EXPECT_EQ(margins.bottom, 3);
}

// The end of a drop-down of 27 pixels, from the line before the arrow on, as in
// the original.
const std::string drop_down_end =
    "ooooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooorooooooo\n"
    "eooooooooorrooooooo\n"
    "eoooooooorrrooooooo\n"
    "eooooooorrrrooooooo\n"
    "eoooooorrrrrooooooo\n"
    "eooooooorrrrooooooo\n"
    "eoooooooorrrooooooo\n"
    "eooooooooorrooooooo\n"
    "eoooooooooorooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "eoooooooooooooooooo\n"
    "ooooooooooooooooooo\n";

TEST(OceanDreamLookTest, DropDownsHaveAnArrowBehindALine) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 27 at rest, under
  //   the mouse, with the focus and disabled; a button of the same size with a
  //   menu, and one that is as narrow as the room for the arrow.
  // Success criteria: as measured, a button with a line near its end and an
  //   arrow to the left behind it, whose surface goes on from the frame into
  //   the bar without a seam; the line is yellow under the mouse; the dots of
  //   the focus end before the line; the narrow one has the arrow alone.
  // Why it matters: the arrow tells it from a button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 27,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves
                   rect = {2, 2, 78, 25};
                   look.draw_menu_field_background(context, rect, base, true,
                                                   flags);
                 });
  };
  const float factor =
      text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
  if (factor != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const gfx::Rect end{59, 2, 78, 24};
  EXPECT_EQ(picture(field({}), end), drop_down_end);
  EXPECT_EQ(picture(field({}), {0, 0, 4, 4}), ".lll\nlWWW\nlWoo\nlWoo\n");
  EXPECT_EQ(picture(field({}), {76, 23, 80, 27}), "oocl\noocl\ncccl\nlll.\n");
  EXPECT_EQ(picture(field(ControlState::hover), {57, 5, 62, 6}), "hhyhh\n");
  EXPECT_EQ(count(pattern(field(ControlState::disabled), end, gray)), 25);
  const test::Image focused = field(ControlState::focused);
  EXPECT_EQ(picture(focused, {2, 3, 7, 6}), "o#o#o\nooooo\no#ooo\n");
  EXPECT_EQ(count(pattern(focused, {58, 0, 80, 27}, black)), 0);
  EXPECT_GT(count(pattern(focused, {57, 0, 58, 27}, black)), 9);

  const auto with_menu = [](float width) {
    return drawn(width, 27,
                 [](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_button_frame(context, rect, base, base, {});
                   look.draw_button_with_pop_up_background(context, rect, base,
                                                           {});
                 });
  };
  EXPECT_EQ(count(pattern(with_menu(80), end, brown)), 25);
  EXPECT_EQ(count(pattern(with_menu(19), {0, 0, 19, 27}, brown)), 25);
}

TEST(OceanDreamLookTest, ColorWellsHaveAnArrow) {
  // What is tested: the button of 24 x 24 that NewGUI draws beside a color
  //   (ColorWellStyle::expanded), at rest and while the picker is open.
  // Success criteria: the whole arrow in it, black on both surfaces.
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
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
    EXPECT_EQ(count(pattern(well(flags), button, black)), 16);
  }
}

TEST(OceanDreamLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; as measured a small button each in the line of
  //   the field, with an arrow of 5 x 3; darker under the mouse, sunken while
  //   held; a gray arrow when disabled; nothing shows of what NewGUI has drawn
  //   below.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(oceandreamlook::create_ocean_dream_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    return drawn(12, 11,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  EXPECT_EQ(picture(button_of({}, up), {0, 0, 12, 11}),
            ".mmmmmmmmmm.\n"
            "mWWWWWWWWWWm\n"
            "mW........dm\n"
            "mW........dm\n"
            "mW...#....dm\n"
            "mW..###...dm\n"
            "mW.#####..dm\n"
            "mW........dm\n"
            "mW........dm\n"
            "mWdddddddddm\n"
            ".mmmmmmmmmm.\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), {0, 2, 12, 3}),
            "mWoooooooodm\n");
  const test::Image held = button_of(ControlState::activated, down);
  EXPECT_EQ(picture(held, {0, 2, 12, 3}), "mdqqqqqqqqWm\n");
  EXPECT_EQ(picture(held, {0, 4, 12, 7}),
            "mdq#####qqWm\n"
            "mdqq###qqqWm\n"
            "mdqqq#qqqqWm\n");
  EXPECT_EQ(count(pattern(button_of(ControlState::disabled, down),
                          {0, 0, 12, 11}, gray)),
            9);
}

TEST(OceanDreamLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: as measured, a line without its corners, a darker edge
  //   above and at the left and a white one below and at the right, alike with
  //   the focus; disabled a gray; a red line when invalid; the background named
  //   is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = oceandreamlook::create_ocean_dream_look();
  const look::Palette light = oceandreamlook::ocean_dream_palette(false);
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::focused),
        ControlStateFlags(ControlState::disabled)}) {
    const bool disabled = flags.has(ControlState::disabled);
    const test::Image image =
        drawn(80, 23,
              [&](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
                given.draw_text_control_border(context, rect, {}, flags);
              });
    EXPECT_EQ(picture(image, {0, 0, 4, 3}),
              disabled ? ".mmm\nmddd\nmdnn\n" : ".mmm\nmddd\nmdff\n");
    EXPECT_EQ(picture(image, {76, 20, 80, 23}),
              disabled ? "nnWm\nWWWm\nmmm.\n" : "ffWm\nWWWm\nmmm.\n");
    const auto background = look->text_control_background(light, {}, flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), image.at(40, 11)));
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
    EXPECT_GT(invalid.at(50, 0).r, invalid.at(50, 0).b + 80);
    const look::Palette palette = oceandreamlook::ocean_dream_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(OceanDreamLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: as measured, a single line around a group, without its
  //   corners and with room within, and the frame of a text field around a
  //   list; its line is blue with the focus.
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
  EXPECT_EQ(picture(group, {0, 0, 4, 3}), ".GGG\nG...\nG...\n");
  EXPECT_EQ(picture(group, {56, 37, 60, 40}), "...G\n...G\nGGG.\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), ".mm\nmdd\nmdf\n");
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "fWm\nWWm\nmm.\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            ".aa\nadd\nadf\n");
}

TEST(OceanDreamLookTest, SplittersHaveKnobs) {
  // What is tested: the splitter of a split view beside each other, 6 x 60,
  //   of one above each other, 60 x 6, and of one of 6 x 12.
  // Success criteria: as measured, seven knobs in its middle, each a light and
  // a
  //   dark corner, five pixels apart; fewer in a short one.
  // Why it matters: they are all that shows that one can take it.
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
  const test::Image tall = splitter(6, 60);
  const std::string knobs = picture(tall, {0, 0, 6, 60});
  EXPECT_EQ(std::ranges::count(knobs, 'W'), 7 * 3);
  EXPECT_EQ(std::ranges::count(knobs, 'm'), 7 * 3);
  EXPECT_EQ(picture(tall, {0, 13, 6, 19}),
            ".WW...\n"
            ".W.m..\n"
            "..mm..\n"
            "......\n"
            "......\n"
            ".WW...\n");
  const std::string level = picture(splitter(60, 6), {0, 0, 60, 6});
  EXPECT_EQ(std::ranges::count(level, 'm'), 7 * 3);
  const std::string small = picture(splitter(6, 12), {0, 0, 6, 12});
  EXPECT_EQ(std::ranges::count(small, 'm'), 2 * 3);
}

TEST(OceanDreamLookTest, WritesTheLabelsOfGroupsBold) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: as measured, only those of groups are bold; the titles
  //   have the color of the text on buttons; the look wants the desktop's font.
  // Why it matters: labels in other fonts would be another look's.
  const auto look = oceandreamlook::create_ocean_dream_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::bold);
  for (const bool dark : {false, true}) {
    const look::Palette palette = oceandreamlook::ocean_dream_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::control_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(OceanDreamLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: as measured with the focus, the blue from edge to edge
  //   with nearly white text; the mouse marks nothing; column titles are
  //   buttons;
  //   the arrows are hollow.
  // Why it matters: the selection is what the next command acts on.
  const auto look = oceandreamlook::create_ocean_dream_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = oceandreamlook::ocean_dream_palette(dark);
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
      for (const auto& [x, y] : {std::pair{0, 0}, std::pair{99, 20}}) {
        EXPECT_TRUE(is_near(row(selected).at(x, y), water));
      }
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0xF5F5F5));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E0 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x242422 : 0xF5F5F5));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 25,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                   given.draw_column_title_separator(
                       context, rect, {}, {}, layout::Orientation::vertical);
                 });
  };
  EXPECT_EQ(column(title({}), 40, 0, 25), "lW" + std::string(21, 'o') + "cl");
  EXPECT_EQ(column(title(ControlState::hover), 40, 0, 25),
            "lW" + std::string(21, 'h') + "cl");
  EXPECT_EQ(column(title(ControlState::clicked), 40, 0, 25),
            "lc" + std::string(21, 'q') + "Wl");
  EXPECT_EQ(look->column_title_height(10), 25);
  const auto latch = [](bool open) {
    return drawn(11, 11,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(picture(latch(true), {1, 3, 10, 8}),
            "#########\n"
            ".#fffff#.\n"
            "..#fff#..\n"
            "...#f#...\n"
            "....#....\n");
  EXPECT_EQ(picture(latch(false), {3, 1, 8, 10}),
            "#....\n"
            "##...\n"
            "#f#..\n"
            "#ff#.\n"
            "#fff#\n"
            "#ff#.\n"
            "#f#..\n"
            "##...\n"
            "#....\n");
}

TEST(OceanDreamLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: as measured, a line of the font and 10 pixels for
  //   buttons, 12 for drop-downs and at least 8 for text fields; the marks and
  //   the switch are 13 and 36 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = oceandreamlook::create_ocean_dream_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 10);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 12);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(13 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(36 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(OceanDreamLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = oceandreamlook::create_ocean_dream_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = oceandreamlook::ocean_dream_palette(false);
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
