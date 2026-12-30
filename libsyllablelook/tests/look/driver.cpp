// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsyllablelook/syllable_look.hpp>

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
  draw(*syllablelook::create_syllable_look(), context, rect);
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
  return drawn_in(syllablelook::syllable_palette(dark), width, height, draw);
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

// The colors measured with Syllable Desktop 0.6.7
// (docs/syllable-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xD3D3D3);
constexpr Rgba8 green = rgb(0x00CC00);
constexpr Rgba8 gray = rgb(0x646464);
constexpr Rgba8 row_blue = rgb(0xBAC7E3);
constexpr Rgba8 menu_blue = rgb(0x6586F7);

// The name of a color of the original's controls; '?' for any other.
char name_of(const Rgba8& there) {
  struct Name {
    std::uint32_t color = 0;
    char name = ' ';
  };
  // '.' is the color of windows and controls, ',' that of menus and 'c' that of
  // column titles; 'W' and 'd' are the light and the dark half of a line, 'e'
  // the line around what is raised, 's' the soft one inside what is sunken; 'p'
  // and 'q' are the outer lines of tabs; 'l' is a lane, 'f' a field and 'G' a
  // disabled one; 'x' and 'y' are disabled signs, 'h' and 'i' the shades of
  // radio buttons; 'g' is the focus, 'b' a chosen row and 'B' a chosen item
  for (const Name& check : {Name{.color = 0xD3D3D3, .name = '.'},
                            Name{.color = 0xD7D7D7, .name = ','},
                            Name{.color = 0xD3D3D7, .name = 'c'},
                            Name{.color = 0xFFFFFF, .name = 'W'},
                            Name{.color = 0x969696, .name = 'd'},
                            Name{.color = 0x8A8A8A, .name = 'e'},
                            Name{.color = 0xCBCBCB, .name = 's'},
                            Name{.color = 0x797979, .name = 'p'},
                            Name{.color = 0x484848, .name = 'q'},
                            Name{.color = 0x787878, .name = 'l'},
                            Name{.color = 0xF8FCF8, .name = 'f'},
                            Name{.color = 0xD0D0D0, .name = 'G'},
                            Name{.color = 0x646464, .name = 'x'},
                            Name{.color = 0x707070, .name = 'y'},
                            Name{.color = 0x7F7F7F, .name = 'h'},
                            Name{.color = 0xDFDFDF, .name = 'i'},
                            Name{.color = 0x00CC00, .name = 'g'},
                            Name{.color = 0xBAC7E3, .name = 'b'},
                            Name{.color = 0x6586F7, .name = 'B'},
                            Name{.color = 0x000000, .name = '#'}}) {
    if (is_near(there, rgb(check.color), 0)) {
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

// The scale of the look's signs: the pixels compared are those at 1.
float font_factor() {
  return text::TextSystem::get_default().font_size(text::FontRole::plain) / 12;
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

TEST(SyllableLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_syllable_look() twice in one registry, and
  //   find() for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "syllable", the name
  //   "Syllable" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(syllablelook::register_syllable_look(registry).has_value());
  const auto again = syllablelook::register_syllable_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(syllablelook::syllable_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "syllable");
  EXPECT_EQ(info.display_name, "Syllable");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(SyllableLookTest, HasItsMeasuredColors) {
  // What is tested: syllable_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by.
  using enum ColorRole;
  const look::Palette light = syllablelook::syllable_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = control_background, .expected = paper},
        Role{.role = menu_background, .expected = rgb(0xD7D7D7)},
        Role{.role = menu_item_text, .expected = black},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = document_background, .expected = rgb(0xF8FCF8)},
        Role{.role = list_selected_background, .expected = row_blue},
        Role{.role = list_selected_item_text, .expected = black},
        Role{.role = menu_selected_background, .expected = menu_blue},
        Role{.role = menu_selected_item_text, .expected = black},
        Role{.role = keyboard_navigation, .expected = green},
        Role{.role = window_tab, .expected = rgb(0x3E65AC)},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_tab, .expected = rgb(0xBFBFBF)},
        Role{.role = window_inactive_text, .expected = rgb(0x808080)},
        Role{.role = window_border, .expected = rgb(0x0F2032)},
        Role{.role = window_inactive_border, .expected = rgb(0x0F2032)},
        Role{.role = control_border, .expected = rgb(0x969696)},
        Role{.role = status_bar, .expected = row_blue},
        Role{.role = tool_tip_background, .expected = rgb(0xFFF1BE)},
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
    const look::Palette palette = syllablelook::syllable_palette(dark);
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
        syllablelook::create_syllable_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(SyllableLookTest, FollowsTheAccent) {
  // What is tested: syllable_palette() with a green, a yellow, a dark red
  //   and an invalid accent, and a button with the focus in each.
  // Success criteria: chosen items of menus and the frame of windows have the
  //   accent, chosen rows and progress bars a paler one, and the text on each
  //   can be read; windows, buttons and the green line of the focus stay; the
  //   invalid color (a NaN) gives the original's blues.
  // Why it matters: a NaN would draw nothing.
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      syllablelook::syllable_palette(false, broken).get(ColorRole::status_bar),
      color(0xBAC7E3));
  struct Case {
    std::uint32_t accent = 0;
    Rgba8 text{};
  };
  for (const Case& check : {Case{.accent = 0x4E9A06, .text = white},
                            Case{.accent = 0xFFE000, .text = black},
                            Case{.accent = 0x600000, .text = white}}) {
    SCOPED_TRACE(check.accent);
    const look::Palette palette =
        syllablelook::syllable_palette(false, color(check.accent));
    for (const ColorRole role :
         {ColorRole::menu_selected_background, ColorRole::window_tab}) {
      EXPECT_EQ(palette.get(role), color(check.accent));
    }
    for (const ColorRole role :
         {ColorRole::menu_selected_item_text, ColorRole::window_text}) {
      EXPECT_TRUE(is_near(pixel(palette.get(role)), check.text));
    }
    for (const ColorRole role :
         {ColorRole::status_bar, ColorRole::list_selected_background}) {
      EXPECT_GT(seen(palette.get(role)), seen(color(check.accent)));
    }
    EXPECT_EQ(palette.get(ColorRole::list_selected_item_text), color(0));
    EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xD3D3D3));
    const test::Image image = drawn_in(
        palette, 80, 24,
        [](const look::ControlLook& look, look::DrawContext& context,
           gfx::Rect& rect) {
          look.draw_button_frame(context, rect, {}, {}, ControlState::focused);
        });
    EXPECT_TRUE(is_near(image.at(0, 0), green));
    EXPECT_TRUE(is_near(image.at(40, 11), paper));
  }
}

TEST(SyllableLookTest, ButtonsHaveTwoLines) {
  // What is tested: the four corners of a button of 80 x 24 in every state, and
  //   those of the default one.
  // Success criteria: as measured: a gray line around it and inside that a
  //   light one above and at the left and a dark one below and at the right;
  //   while pressed and when on the inner line is dark above and light below;
  //   the mouse changes nothing; the default one has a black line around it.
  // Why it matters: these edges are what one knows this look by.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    bool sunken = false;
  };
  const ControlStateFlags on = ControlState::activated;
  for (const Case& check :
       {Case{.name = "rest", .flags = {}},
        Case{.name = "disabled", .flags = ControlState::disabled},
        Case{.name = "hover", .flags = ControlState::hover},
        Case{.name = "pressed", .flags = ControlState::clicked, .sunken = true},
        Case{.name = "on", .flags = on, .sunken = true},
        Case{.name = "on, hover",
             .flags = on | ControlState::hover,
             .sunken = true},
        Case{.name = "disabled, on",
             .flags = on | ControlState::disabled,
             .sunken = true}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    const bool sunken = check.sunken;
    EXPECT_EQ(picture(image, {0, 0, 4, 3}),
              sunken ? "dddd\ndeee\nde..\n" : "eeee\neWWW\neW..\n");
    EXPECT_EQ(picture(image, {76, 0, 80, 3}),
              sunken ? "dddd\neeed\n..sd\n" : "eeee\nWWWe\n..de\n");
    EXPECT_EQ(picture(image, {0, 21, 4, 24}),
              sunken ? "de..\ndess\ndddd\n" : "eW..\neWdd\neeee\n");
    EXPECT_EQ(picture(image, {76, 21, 80, 24}),
              sunken ? "..sd\nsssd\ndddd\n" : "..de\nddde\neeee\n");
    EXPECT_EQ(image.at(40, 12), paper);
  }
  const test::Image standard = button(ControlState::default_button);
  EXPECT_EQ(picture(standard, {0, 0, 5, 4}), "#####\n#eeee\n#eWWW\n#eW..\n");
  EXPECT_EQ(picture(standard, {75, 20, 80, 24}),
            "..de#\nddde#\neeee#\n#####\n");
  EXPECT_EQ(picture(button(ControlStateFlags(ControlState::default_button) |
                           ControlState::disabled),
                    {0, 0, 4, 3}),
            "eeee\neWWW\neW..\n");
}

TEST(SyllableLookTest, IsDarkInDarkWindows) {
  // What is tested: a button at rest and on in dark windows.
  // Success criteria: a dark surface whose upper inner line is lighter than it,
  //   and darker when it is on.
  // Why it matters: nobody could read the light text on light surfaces.
  const test::Image rest = button({}, true);
  const test::Image on = button(ControlState::activated, true);
  EXPECT_LT(rest.at(40, 12).g, 0x60);
  EXPECT_GT(rest.at(40, 1).g, rest.at(40, 12).g + 0x20);
  EXPECT_LT(on.at(40, 1).g, on.at(40, 12).g - 0x10);
}

TEST(SyllableLookTest, LinesTheFocus) {
  // What is tested: the corners of a button with the focus, at rest, pressed,
  //   as the default one and disabled.
  // Success criteria: as measured, a green line around it, for which the button
  //   gets smaller by a pixel at every side, and which takes the place of the
  //   default one's black line; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  for (const ControlStateFlags flags :
       {focused, focused | ControlState::default_button}) {
    EXPECT_EQ(picture(button(flags), {0, 0, 5, 4}),
              "ggggg\ngeeee\ngeWWW\ngeW..\n");
    EXPECT_EQ(picture(button(flags), {75, 20, 80, 24}),
              "..deg\ndddeg\neeeeg\nggggg\n");
  }
  EXPECT_EQ(picture(button(focused | ControlState::clicked), {0, 0, 5, 4}),
            "ggggg\ngdddd\ngdeee\ngde..\n");
  EXPECT_EQ(count(pattern(button(focused | ControlState::disabled),
                          {0, 0, 80, 24}, green)),
            0);
  EXPECT_TRUE(is_near(button(focused, true).at(0, 0), green));
}

TEST(SyllableLookTest, FlatButtonsRiseUnderTheMouse) {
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
    EXPECT_FALSE(is_near(image.at(40, 0), paper));
    EXPECT_EQ(picture(image, {0, 0, 80, 24}),
              picture(button(state), {0, 0, 80, 24}));
  }
}

TEST(SyllableLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the color a label is written in, the application's color
  //   being the text's: at rest, under the mouse, on, pressed and disabled; and
  //   one without a color of the application, as that of a check box, in the
  //   same states.
  // Success criteria: once, black in every state; as measured, it moves a pixel
  //   to the right and down on a button that is pressed or on; when disabled it
  //   is gray and moves a pixel the other way, with a white copy where it was.
  // Why it matters: the original's disabled labels look engraved by the copy,
  //   and its buttons go in with their label.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = syllablelook::syllable_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    syllablelook::create_syllable_look()->draw_label(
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
      const bool is_held =
          flags.has_any(ControlState::activated | ControlState::clicked);
      const float held = is_held ? 1.0F : 0.0F;
      const float moved = disabled ? held - 1 : held;
      EXPECT_EQ(once.back().origin.x, rest.front().origin.x + moved);
      EXPECT_EQ(once.back().origin.y, rest.front().origin.y + moved);
      if (disabled) {
        EXPECT_TRUE(is_near(once.front().color, white));
        EXPECT_EQ(once.front().origin.x, rest.front().origin.x + held);
        EXPECT_EQ(once.front().origin.y, rest.front().origin.y + held);
      }
    }
  }
}

test::Image mark(bool radio, ControlStateFlags flags, bool dark = false) {
  return drawn(
      14, 14,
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

TEST(SyllableLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 14 x 14 off, on, with the
  //   focus, in between, under the mouse, pressed and disabled.
  // Success criteria: as measured: a raised square with a cross, which is
  //   smaller inside the line of the focus and, disabled, gray with a light
  //   copy; a white disk of 12 x 12 with a black dot, the same when disabled;
  //   neither the mouse nor pressing changes them.
  // Why it matters: the mark is all that is on.
  const ControlStateFlags on = ControlState::activated;
  const gfx::Rect all{0, 0, 14, 14};
  EXPECT_EQ(picture(mark(false, on), all),
            "eeeeeeeeeeeeee\n"
            "eWWWWWWWWWWWWe\n"
            "eW..........de\n"
            "eW.##.....##de\n"
            "eW..##...##.de\n"
            "eW...##.##..de\n"
            "eW....###...de\n"
            "eW....###...de\n"
            "eW...##.##..de\n"
            "eW..##...##.de\n"
            "eW.##.....##de\n"
            "eW..........de\n"
            "eWddddddddddde\n"
            "eeeeeeeeeeeeee\n");
  EXPECT_EQ(picture(mark(false, on | ControlState::focused), all),
            "gggggggggggggg\n"
            "geeeeeeeeeeeeg\n"
            "geWWWWWWWWWWeg\n"
            "geW........deg\n"
            "geW.##...##deg\n"
            "geW..##.##.deg\n"
            "geW...###..deg\n"
            "geW...###..deg\n"
            "geW..##.##.deg\n"
            "geW.##...##deg\n"
            "geW........deg\n"
            "geWdddddddddeg\n"
            "geeeeeeeeeeeeg\n"
            "gggggggggggggg\n");
  EXPECT_EQ(picture(mark(false, on | ControlState::disabled), all),
            "eeeeeeeeeeeeee\n"
            "eWWWWWWWWWWWWe\n"
            "eWxx.....xx.de\n"
            "eW.xx...xxWWde\n"
            "eW..xx.xxWW.de\n"
            "eW...xxxWW..de\n"
            "eW...xxxW...de\n"
            "eW..xxWxx...de\n"
            "eW.xxWW.xx..de\n"
            "eWxxWW...xx.de\n"
            "eW.WW.....WWde\n"
            "eW..........de\n"
            "eWddddddddddde\n"
            "eeeeeeeeeeeeee\n");
  const std::string empty = "eW..........de\n";
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::clicked)}) {
    EXPECT_EQ(picture(mark(false, flags), {0, 6, 14, 7}), empty);
  }
  EXPECT_EQ(
      picture(mark(false, ControlState::partially_activated), {0, 5, 14, 9}),
      empty + "eW..######..de\neW..######..de\n" + empty);
  const std::string disk =
      ".....hhhh.....\n"
      "...hh####hh...\n"
      "..h##WWWW##W..\n"
      "..h#WWWWWWiW..\n"
      ".h#WWW##WWWiW.\n"
      ".h#WW####WWiW.\n"
      ".h#WW####WWiW.\n"
      ".h#WWW##WWWiW.\n"
      "..h#WWWWWWiW..\n"
      "..hiiWWWWiiW..\n"
      "...WWiiiiWW...\n"
      ".....WWWW.....\n";
  EXPECT_EQ(picture(mark(true, on), {0, 1, 14, 13}), disk);
  EXPECT_EQ(picture(mark(true, on | ControlState::disabled), {0, 1, 14, 13}),
            disk);
  EXPECT_EQ(picture(mark(true, {}), {0, 6, 14, 7}), ".h#WWWWWWWWiW.\n");
  EXPECT_EQ(
      picture(mark(true, ControlState::partially_activated), {0, 6, 14, 7}),
      ".h#W######WiW.\n");
  EXPECT_TRUE(is_near(mark(false, {}, true).at(7, 6), rgb(0x3A3A3A)));
  EXPECT_TRUE(is_near(mark(false, on, true).at(7, 6), rgb(0xE6E6E6)));
  EXPECT_TRUE(is_near(mark(true, on, true).at(7, 7), rgb(0xE6E6E6)));
}

TEST(SyllableLookTest, MarksTheFocusOfCheckBoxes) {
  // What is tested: a check box and a radio button with the focus, on and off,
  //   in both variants, against one without it.
  // Success criteria: more than five pixels of its room differ clearly.
  // Why it matters: NewGUI draws the label without the look; without a
  //   line around the sign one would not find the focus.
  for (const bool dark : {false, true}) {
    for (const bool radio : {false, true}) {
      for (const ControlStateFlags state :
           {ControlStateFlags{}, ControlStateFlags(ControlState::activated)}) {
        const test::Image without = mark(radio, state, dark);
        const test::Image with =
            mark(radio, state | ControlState::focused, dark);
        int differing = 0;
        for (std::int32_t i = 0; i < 14 * 14; i++) {
          const Rgba8 before = without.at(i % 14, i / 14);
          const Rgba8 after = with.at(i % 14, i / 14);
          const int step = std::max({std::abs(after.r - before.r),
                                     std::abs(after.g - before.g),
                                     std::abs(after.b - before.b)});
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(SyllableLookTest, DrawsTheIconOfAToolButton) {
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

TEST(SyllableLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 36 x 16, off, on, with the focus and on but
  //   disabled.
  // Success criteria: a handle, off at the left end of a dark lane, on at the
  //   right end of a blue one; no blue when disabled; a green line for the
  //   focus.
  // Why it matters: NewGUI has this control and Syllable has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(36, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const ControlStateFlags on = ControlState::activated;
  const std::string handle = "eW" + std::string(12, '.') + "de";
  const gfx::Rect middle{0, 8, 36, 9};
  EXPECT_EQ(picture(toggle({}), middle),
            "de" + handle + std::string(16, 'l') + "sd\n");
  EXPECT_EQ(picture(toggle(on), middle),
            "de" + std::string(16, 'b') + handle + "sd\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), middle),
            "de" + std::string(16, 'G') + handle + "sd\n");
  EXPECT_TRUE(is_near(toggle(ControlState::focused).at(2, 2), green));
}

TEST(SyllableLookTest, FillsProgressBars) {
  // What is tested: a progress bar of 140 x 18 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: as measured, a black line around the color of windows,
  //   and beside it the color, up to the place given.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 18,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0xBAC7E3);
  EXPECT_EQ(picture(image, {0, 0, 4, 3}), "####\n#bbb\n#bbb\n");
  EXPECT_EQ(picture(image, {53, 9, 59, 10}), "bbb...\n");
  EXPECT_EQ(picture(image, {137, 15, 140, 18}), "..#\n..#\n###\n");
  EXPECT_EQ(picture(progress(140, 0xBAC7E3), {137, 9, 140, 10}), "bb#\n");
  EXPECT_EQ(picture(progress(0, 0xBAC7E3), {0, 9, 4, 10}), "#...\n");
  EXPECT_TRUE(is_near(progress(140, 0x4E9A06).at(70, 9), rgb(0x4E9A06)));
}

TEST(SyllableLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   its marks; the size of the thumb, and the thumb at rest, under the mouse,
  //   with the focus and disabled, in both directions.
  // Success criteria: as measured, a sunken lane of 7 as long as NewGUI's bar,
  //   marks of a dark and a light line two pixels below it, and a raised thumb
  //   of 11 x 15 at a font of 12, which only the focus changes, by a green
  //   line; the lane is filled up to the thumb if the application gives a
  //   second color, from below when upright.
  // Why it matters: the thumb is what one takes.
  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 100 : 30, level ? 30 : 100,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& /*rect*/) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   const gfx::Rect place = level ? gfx::Rect{15, 12, 85, 19}
                                                 : gfx::Rect{12, 15, 19, 85};
                   look.draw_slider_bar(context, place, {},
                                        filled ? color(0x00FF00) : bar, bar,
                                        0.4F, {}, orientation);
                   gfx::Rect marks = level ? gfx::Rect{15, 6, 85, 25}
                                           : gfx::Rect{6, 15, 25, 85};
                   look.draw_slider_hash_marks(
                       context, marks, {}, 3, HashMarkLocation::bottom_or_right,
                       {}, orientation);
                 });
  };
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  const test::Image level = slider(across, false);
  EXPECT_EQ(column(level, 40, 10, 28), "..delllsd.........");
  EXPECT_EQ(column(level, 49, 10, 28), "..delllsd..ddddd..");
  EXPECT_EQ(column(level, 50, 10, 28), "..delllsd..WWWWW..");
  EXPECT_EQ(picture(level, {14, 15, 18, 16}), ".del\n");
  EXPECT_EQ(picture(level, {82, 15, 86, 16}), "lsd.\n");
  EXPECT_EQ(picture(level, {82, 22, 86, 23}), ".dW.\n");
  EXPECT_EQ(picture(slider(upright, false), {10, 49, 28, 50}),
            "..delllsd..ddddd..\n");
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0xF0 && there.r < 0x10 && there.b < 0x10;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 15)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 15)));
  EXPECT_TRUE(is_green(slider(upright, true).at(15, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(15, 40)));

  const auto look = syllablelook::create_syllable_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = font_factor();
  EXPECT_EQ(look->slider_thumb_size(system, across),
            (gfx::Size{std::round(11 * factor), std::round(15 * factor)}));
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{std::round(15 * factor), std::round(11 * factor)}));
  const auto thumb = [](ControlStateFlags flags,
                        layout::Orientation orientation) {
    const bool is_level = orientation == layout::Orientation::horizontal;
    return drawn(is_level ? 11 : 15, is_level ? 15 : 11,
                 [&](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover),
        ControlStateFlags(ControlState::clicked),
        ControlStateFlags(ControlState::disabled)}) {
    EXPECT_EQ(picture(thumb(flags, across), {0, 0, 11, 3}),
              "eeeeeeeeeee\neWWWWWWWWWe\neW.......de\n");
    EXPECT_EQ(picture(thumb(flags, across), {0, 12, 11, 15}),
              "eW.......de\neWdddddddde\neeeeeeeeeee\n");
  }
  EXPECT_EQ(picture(thumb({}, upright), {0, 8, 15, 11}),
            "eW...........de\neWdddddddddddde\neeeeeeeeeeeeeee\n");
  EXPECT_EQ(picture(thumb(ControlState::focused, across), {0, 0, 11, 4}),
            "ggggggggggg\ngeeeeeeeeeg\ngeWWWWWWWeg\ngeW.....deg\n");
}

TEST(SyllableLookTest, TabsStandInARow) {
  // What is tested: a tab of 60 x 27 above its page and of 40 x 40 at the other
  //   sides, chosen, with the focus and not chosen, in the bar the look draws.
  // Success criteria: as measured, the chosen tab stands two pixels over the
  //   others and is open towards its page, whose two lines go on at both of its
  //   sides and below the others; the first corner of each is cut off; the
  //   focus is a green line within the tab.
  // Why it matters: the chosen tab says which page one sees.
  const auto tab = [](look::Border side, bool selected,
                      ControlStateFlags flags = {}) {
    const bool level =
        side == look::Border::top || side == look::Border::bottom;
    return drawn(
        level ? 80 : 40, level ? 27 : 60,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          gfx::Rect bar = rect;
          look.draw_tab_frame(context, bar, {}, {}, look::all_borders,
                              BorderStyle::fancy, side);
          rect = level ? gfx::Rect{0, 0, 60, 27} : gfx::Rect{0, 0, 40, 40};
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
  EXPECT_EQ(picture(chosen, {0, 0, 7, 6}),
            "...pppp\n"
            "..p.WWW\n"
            ".p.W...\n"
            "p.W....\n"
            "pW.....\n"
            "pW.....\n");
  EXPECT_EQ(picture(chosen, {56, 0, 62, 4}),
            "pppp..\nWWW...\n..dq..\n..dq..\n");
  EXPECT_EQ(picture(chosen, {56, 24, 62, 27}), "..dq..\n..pppp\n..WWWW\n");
  EXPECT_EQ(picture(chosen, {0, 24, 4, 27}), "pW..\npW..\nWW..\n");
  const test::Image other = tab(above, false);
  EXPECT_EQ(column(other, 30, 0, 27), "..pW" + std::string(21, '.') + "pW");
  EXPECT_EQ(column(other, 70, 0, 27), std::string(25, '.') + "pW");
  EXPECT_EQ(picture(other, {0, 10, 60, 11}),
            "pW" + std::string(56, '.') + "dq\n");
  const test::Image focused = tab(above, true, ControlState::focused);
  EXPECT_EQ(picture(focused, {3, 3, 6, 6}), "...\n.gg\n.g.\n");
  EXPECT_EQ(picture(focused, {54, 21, 57, 24}), ".g.\ngg.\n...\n");
  // at the other sides of the page, lit from above as well
  EXPECT_EQ(column(tab(look::Border::bottom, false), 30, 0, 27),
            "dq" + std::string(21, '.') + "dq..");
  EXPECT_EQ(column(tab(look::Border::bottom, true), 30, 0, 27),
            std::string(25, '.') + "dq");
  EXPECT_EQ(picture(tab(look::Border::left, false), {0, 20, 40, 21}),
            "..pW" + std::string(34, '.') + "pW\n");
  EXPECT_EQ(picture(tab(look::Border::left, true), {0, 20, 40, 21}),
            "pW" + std::string(38, '.') + "\n");
  EXPECT_EQ(picture(tab(look::Border::right, false), {0, 20, 40, 21}),
            "dq" + std::string(34, '.') + "dq..\n");
}

TEST(SyllableLookTest, FramesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's, and the color the look names for what stands on it.
  // Success criteria: as measured, two lines around the color of windows, but
  //   none above; the color named is that one.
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
  EXPECT_EQ(picture(page, {246, 37, 250, 40}), "..dq\ndddq\nqqqq\n");
  EXPECT_EQ(picture(page, {0, 1, 4, 3}), "pW..\npW..\n");
  EXPECT_EQ(inside, (gfx::Rect{2, 0, 248, 38}));
  EXPECT_EQ(syllablelook::create_syllable_look()->tab_background(
                syllablelook::syllable_palette(false)),
            color(0xD3D3D3));
}

TEST(SyllableLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 16 and one of 16 x 100 at rest, under
  //   the mouse and with nothing to scroll, with a button at rest and pressed.
  // Success criteria: as measured, a dark lane with lines at its sides, buttons
  //   with a single line as wide as the bar, and a raised handle with three
  //   notches; a pressed button has its dark line above; the mouse changes
  //   nothing; with nothing to scroll the handle takes all the room and the
  //   arrows stay black.
  // Why it matters: the handle shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(
              context, rect, {},
              flags.has(ControlState::disabled) ? flags : ControlStateFlags{},
              orientation);
          // NewGUI keeps a pixel for a line around the bar
          look.draw_scroll_bar_button(
              context, {1, 1, 15, 15}, {}, {}, flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 85, 15, 99} : gfx::Rect{85, 1, 99, 15}, {},
              {}, flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, false);
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 15, 63} : gfx::Rect{30, 1, 63, 15};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const std::string first_button =
      "WWWWWWWWWWWWWWWd\n"
      "W..............d\n"
      "W..............d\n"
      "W..............d\n"
      "W..............d\n"
      "W......#.......d\n"
      "W.....###......d\n"
      "W....#####.....d\n"
      "W...#######....d\n"
      "W..............d\n"
      "W..............d\n"
      "W..............d\n"
      "W..............d\n"
      "W..............d\n"
      "dddddddddddddddd\n"
      "elllllllllllllls\n";
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    const test::Image tall = bar(upright, flags);
    EXPECT_EQ(picture(tall, {0, 0, 16, 16}), first_button);
    EXPECT_EQ(picture(tall, {0, 29, 16, 33}),
              "elllllllllllllls\n"
              "eeeeeeeeeeeeeees\n"
              "eeWWWWWWWWWWWWes\n"
              "eeW..........des\n");
    EXPECT_EQ(picture(tall, {0, 40, 16, 47}),
              "eeW..dddddd..des\n"
              "eeW..WWWWWW..des\n"
              "eeW..........des\n"
              "eeW..........des\n"
              "eeW..........des\n"
              "eeW..dddddd..des\n"
              "eeW..WWWWWW..des\n");
    EXPECT_EQ(picture(tall, {0, 61, 16, 64}),
              "eeWdddddddddddes\n"
              "eeeeeeeeeeeeeees\n"
              "elllllllllllllls\n");
    EXPECT_EQ(picture(tall, {0, 98, 16, 100}),
              "W..............d\ndddddddddddddddd\n");
  }
  const test::Image level = bar(across, {});
  EXPECT_EQ(column(level, 20, 0, 16), "elllllllllllllls");
  EXPECT_EQ(column(level, 40, 0, 16), "eeW..dddddd..des");
  EXPECT_EQ(pattern(level, {1, 4, 12, 12}, black),
            ".......#...\n"
            "......##...\n"
            ".....###...\n"
            "....####...\n"
            ".....###...\n"
            "......##...\n"
            ".......#...\n"
            "...........\n");
  const test::Image held = bar(upright, ControlState::clicked, true);
  EXPECT_EQ(picture(held, {0, 0, 16, 2}),
            "dddddddddddddddW\nd..............W\n");
  EXPECT_EQ(picture(held, {0, 14, 16, 15}), "WWWWWWWWWWWWWWWW\n");
  const test::Image nothing = bar(upright, ControlState::disabled, true);
  EXPECT_EQ(picture(nothing, {0, 0, 16, 16}), first_button);
  EXPECT_EQ(column(nothing, 4, 14, 20), "dleW..");
  EXPECT_EQ(column(nothing, 4, 80, 86), "..delW");
  EXPECT_EQ(picture(bar(across, ControlState::disabled), {14, 4, 20, 5}),
            "dleW..\n");
  EXPECT_TRUE(syllablelook::create_syllable_look()->has_scroll_bar_arrows());
}

TEST(SyllableLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; the marks of an
  //   item at rest, chosen and disabled, and the arrow of a submenu; the room
  //   for a shadow; the color of an open title's text; the margins of an item.
  // Success criteria: as measured, the bar and the menu are raised by a single
  //   line, the bar without the one below, which NewGUI draws; the open title
  //   and the chosen item have one color without an edge; a tick marks an item,
  //   in the color of its text; the arrow has five rows; no shadow.
  // Why it matters: the selected item is what a click chooses.
  const test::Image bar =
      drawn(60, 22,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{3, 1, 37, 21};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_EQ(picture(bar, {0, 0, 5, 3}), "WWWWW\nW,,BB\nW,,BB\n");
  EXPECT_EQ(picture(bar, {56, 0, 60, 2}), "WWWd\n,,,d\n");
  EXPECT_EQ(column(bar, 50, 0, 22), "W" + std::string(21, ','));

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{1, 32, 105, 52};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {1, 5, 18, 24}, text, {});
        look.draw_menu_item_mark(
            context, {1, 32, 18, 51},
            context.palette.get(ColorRole::menu_selected_item_text),
            ControlState::activated);
        look.draw_menu_item_mark(context, {1, 56, 18, 75}, text,
                                 ControlState::disabled);
        gfx::Rect arrow{90, 8, 100, 24};
        look.draw_arrow_shape(context, arrow, text, look::ArrowDirection::right,
                              {}, menu_tint);
      });
  EXPECT_EQ(picture(menu, {0, 0, 3, 3}), "WWW\nW,,\nW,,\n");
  EXPECT_EQ(picture(menu, {103, 0, 106, 2}), "WWd\n,,d\n");
  EXPECT_EQ(picture(menu, {103, 94, 106, 96}), ",,d\nddd\n");
  EXPECT_EQ(column(menu, 60, 31, 53), "," + std::string(20, 'B') + ",");
  if (font_factor() == 1) {
    const std::string tick =
        "......#\n"
        ".....##\n"
        "#...###\n"
        "##.###.\n"
        "#####..\n"
        ".###...\n"
        "..#....\n";
    EXPECT_EQ(pattern(menu, {5, 11, 12, 18}, black), tick);
    EXPECT_EQ(pattern(menu, {5, 38, 12, 45}, black), tick);
    EXPECT_EQ(pattern(menu, {5, 62, 12, 69}, gray), tick);
    EXPECT_EQ(count(pattern(menu, {90, 8, 100, 24}, black)), 25);
  }
  const auto look = syllablelook::create_syllable_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(
        look->menu_bar_item_text_color(syllablelook::syllable_palette(dark)),
        color(0));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
  const look::Insets margins =
      look->menu_item_margins(text::TextSystem::get_default());
  EXPECT_EQ(margins.top, 2);
  EXPECT_EQ(margins.bottom, 2);
}

TEST(SyllableLookTest, DropDownsAreAFieldAndAButton) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 23 at rest, under
  //   the mouse, open, with the focus and disabled; a button of the same size
  //   with a menu, and one that is as narrow as the room for the arrow.
  // Success criteria: as measured, a sunken field and beside it, without a gap,
  //   a raised button with an arrow; the button is sunken while the list is
  //   open; no seam where NewGUI's bar begins; a green line around the button
  //   with the focus; disabled, a gray field and a gray arrow with a light
  //   copy; the other buttons have the arrow, too.
  // Why it matters: the arrow tells it from a text field.
  if (font_factor() != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 23,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   // NewGUI puts its bar 2 inside, whatever the frame leaves
                   rect = {2, 2, 78, 21};
                   look.draw_menu_field_background(context, rect, base, true,
                                                   flags);
                 });
  };
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    const test::Image rest = field(flags);
    EXPECT_EQ(picture(rest, {0, 0, 4, 4}), "dddd\ndeee\ndeff\ndeff\n");
    EXPECT_EQ(picture(rest, {55, 0, 80, 23}),
              "ddddeeeeeeeeeeeeeeeeeeeee\n"
              "eeedeWWWWWWWWWWWWWWWWWWWe\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW....#########....de\n"
              "ffsdeW.....#######.....de\n"
              "ffsdeW......#####......de\n"
              "ffsdeW.......###.......de\n"
              "ffsdeW........#........de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "ffsdeW.................de\n"
              "sssdeWdddddddddddddddddde\n"
              "ddddeeeeeeeeeeeeeeeeeeeee\n");
  }
  EXPECT_EQ(picture(field(ControlState::activated), {55, 0, 63, 4}),
            "dddddddd\neeeddeee\nffsdde..\nffsdde..\n");
  EXPECT_EQ(picture(field(ControlState::disabled), {55, 7, 80, 14}),
            "GGsdeW.................de\n"
            "GGsdeW....yyyyyyyyy....de\n"
            "GGsdeW.....yyyyyyyWW...de\n"
            "GGsdeW......yyyyyWW....de\n"
            "GGsdeW.......yyyWW.....de\n"
            "GGsdeW........yWW......de\n"
            "GGsdeW.........W.......de\n");
  EXPECT_EQ(picture(field(ControlState::focused), {57, 0, 63, 4}),
            "ddgggg\nedgeee\nsdgeWW\nsdgeW.\n");

  const auto with_menu = [](float width) {
    return drawn(width, 23,
                 [](const look::ControlLook& look, look::DrawContext& context,
                    gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_button_frame(context, rect, base, base, {});
                   look.draw_button_with_pop_up_background(context, rect, base,
                                                           {});
                 });
  };
  EXPECT_EQ(count(pattern(with_menu(80), {59, 2, 78, 21}, black)), 25);
  EXPECT_EQ(count(pattern(with_menu(19), {0, 0, 19, 23}, black)), 25);
}

TEST(SyllableLookTest, ColorWellsHaveAnArrow) {
  // What is tested: the button of 24 x 24 that NewGUI draws beside a color
  //   (ColorWellStyle::expanded), at rest and while the picker is open.
  // Success criteria: the whole arrow in it, black on both surfaces.
  // Why it matters: NewGUI puts the arrow where a label would be; with the
  //   room left beside labels nothing of it would be seen.
  if (font_factor() != 1) {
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

TEST(SyllableLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; as measured a raised button each, with an arrow
  //   of 7 x 4; the same under the mouse, sunken while held; a gray arrow with
  //   a light copy when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(syllablelook::create_syllable_look()->has_stepper());
  const auto button_of = [](ControlStateFlags flags,
                            look::ArrowDirection direction) {
    return drawn(15, 11,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  if (font_factor() != 1) {
    GTEST_SKIP() << "the pixels are those of a font of 12";
  }
  const auto up = look::ArrowDirection::up;
  const auto down = look::ArrowDirection::down;
  const gfx::Rect all{0, 0, 15, 11};
  for (const ControlStateFlags flags :
       {ControlStateFlags{}, ControlStateFlags(ControlState::hover)}) {
    EXPECT_EQ(picture(button_of(flags, up), all),
              "eeeeeeeeeeeeeee\n"
              "eWWWWWWWWWWWWWe\n"
              "eW...........de\n"
              "eW.....#.....de\n"
              "eW....###....de\n"
              "eW...#####...de\n"
              "eW..#######..de\n"
              "eW...........de\n"
              "eW...........de\n"
              "eWdddddddddddde\n"
              "eeeeeeeeeeeeeee\n");
  }
  EXPECT_EQ(picture(button_of(ControlState::activated, down), {0, 0, 15, 8}),
            "ddddddddddddddd\n"
            "deeeeeeeeeeeeed\n"
            "de...........sd\n"
            "de..#######..sd\n"
            "de...#####...sd\n"
            "de....###....sd\n"
            "de.....#.....sd\n"
            "de...........sd\n");
  EXPECT_EQ(picture(button_of(ControlState::disabled, down), {0, 1, 15, 8}),
            "eWWWWWWWWWWWWWe\n"
            "eW..yyyyyyy..de\n"
            "eW...yyyyyWW.de\n"
            "eW....yyyWW..de\n"
            "eW.....yWW...de\n"
            "eW......W....de\n"
            "eW...........de\n");
}

TEST(SyllableLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: as measured, a sunken field, the same with the focus,
  //   which only the caret shows; disabled a gray one; a red line when invalid;
  //   the background named is the one drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = syllablelook::create_syllable_look();
  const look::Palette light = syllablelook::syllable_palette(false);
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
    const std::string inside = disabled ? "G" : "f";
    EXPECT_EQ(picture(image, {0, 0, 3, 3}), "ddd\ndee\nde" + inside + "\n");
    EXPECT_EQ(picture(image, {77, 20, 80, 23}), inside + "sd\nssd\nddd\n");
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
    const look::Palette palette = syllablelook::syllable_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(SyllableLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: as measured, a groove around a group with room within,
  // and
  //   the frame of a text field around a list; its inner line is green with the
  //   focus.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the green one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_EQ(picture(group, {0, 0, 4, 3}), "dddd\ndWWW\ndW..\n");
  EXPECT_EQ(picture(group, {56, 37, 60, 40}), "..dW\ndddW\nWWWW\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "ddd\ndee\ndeW\n");
  EXPECT_EQ(picture(list({}), {57, 37, 60, 40}), "Wsd\nssd\nddd\n");
  EXPECT_EQ(picture(list(ControlState::focused), {0, 0, 3, 3}),
            "ddd\ndgg\ndgW\n");
  EXPECT_EQ(picture(list(ControlState::focused), {57, 37, 60, 40}),
            "Wgd\nggd\nddd\n");
}

TEST(SyllableLookTest, SplittersAreGrooves) {
  // What is tested: the splitter of a split view beside each other, 6 x 60, and
  //   of one above each other, 60 x 6; a plain and a fancy separator.
  // Success criteria: as measured, a dark line at its first side and a light
  //   one at the other, from end to end; the fancy separator has both side by
  //   side, the plain one the dark one alone.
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
  EXPECT_EQ(picture(splitter(6, 60), {0, 0, 6, 1}), "d....W\n");
  EXPECT_EQ(picture(splitter(6, 60), {0, 59, 6, 60}), "d....W\n");
  EXPECT_EQ(column(splitter(60, 6), 30, 0, 6), "d....W");
  const auto separator = [](BorderStyle style) {
    return drawn(20, 4,
                 [style](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_border(context, rect, {}, style, {},
                                    look::Border::top);
                 });
  };
  EXPECT_EQ(column(separator(BorderStyle::fancy), 9, 0, 4), "dW..");
  EXPECT_EQ(column(separator(BorderStyle::plain), 9, 0, 4), "d...");
  EXPECT_EQ(column(separator(BorderStyle::none), 9, 0, 4), "....");
}

TEST(SyllableLookTest, WritesEveryLabelPlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: as measured, none is bold; the titles
  //   have the color of the text on buttons; the look wants the desktop's font.
  // Why it matters: labels in other fonts would be another look's.
  const auto look = syllablelook::create_syllable_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    const look::Palette palette = syllablelook::syllable_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::control_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(SyllableLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: as measured, the pale blue with black text, round at the
  //   left; the mouse marks nothing; column titles are buttons in a color of
  //   their own, which look the same while they are pressed; a box with a minus
  //   or a plus closes and opens a row.
  // Why it matters: the selection is what the next command acts on.
  const auto look = syllablelook::create_syllable_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = syllablelook::syllable_palette(dark);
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
      const test::Image chosen = row(selected);
      EXPECT_EQ(pattern(chosen, {0, 0, 6, 5}, row_blue),
                "....##\n..####\n.#####\n.#####\n######\n");
      EXPECT_EQ(pattern(chosen, {0, 16, 6, 21}, row_blue),
                "######\n.#####\n.#####\n..####\n....##\n");
      for (const std::int32_t y : {0, 20}) {
        EXPECT_TRUE(is_near(chosen.at(99, y), row_blue));
      }
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind), color(0));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E6 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x262626 : 0xFFFFFF));
    }
  }
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 23,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_column_title_background(context, rect, {}, flags);
                   given.draw_column_title_separator(
                       context, rect, {}, {}, layout::Orientation::vertical);
                 });
  };
  for (const ControlState state :
       {ControlState::is_control, ControlState::hover, ControlState::clicked}) {
    EXPECT_EQ(picture(title(state), {0, 0, 4, 3}), "eeee\neWWW\neWcc\n");
    EXPECT_EQ(picture(title(state), {76, 20, 80, 23}), "ccde\nddde\neeee\n");
  }
  EXPECT_EQ(look->column_title_height(10), 20);
  if (font_factor() != 1) {
    return;
  }
  const auto latch = [](bool open) {
    return drawn(13, 13,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  const std::string end = ".###########.\n";
  const std::string side = "#...........#\n";
  const std::string line = "#.....#.....#\n";
  const std::string middle = "#.#########.#\n";
  EXPECT_EQ(picture(latch(true), {0, 0, 13, 13}),
            end + side + side + side + side + side + middle + side + side +
                side + side + side + end);
  EXPECT_EQ(picture(latch(false), {0, 0, 13, 13}),
            end + side + line + line + line + line + middle + line + line +
                line + line + side + end);
}

TEST(SyllableLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: as measured, a line of the font and 10 pixels for
  //   buttons, 9 for drop-downs and at least 8 for text fields; the marks and
  //   the switch are 14 and 36 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = syllablelook::create_syllable_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float text_line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), text_line + 10);
  EXPECT_EQ(height(look::ControlKind::menu_field), text_line + 9);
  EXPECT_GE(height(look::ControlKind::text_control), text_line + 8);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(14 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(36 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(SyllableLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = syllablelook::create_syllable_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = syllablelook::syllable_palette(false);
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
