// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libaftersteplook/afterstep_look.hpp>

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
test::Image drawn(float width, float height, const Drawing& draw,
                  bool dark = false) {
  const look::Palette palette = aftersteplook::afterstep_palette(dark);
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
  draw(*aftersteplook::create_afterstep_look(), context, rect);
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

// The colors measured with AfterStep in Debian 3.1, and that of windows
// (docs/afterstep-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xD9DDE1);
constexpr Rgba8 night = rgb(0x262D33);
constexpr Rgba8 gray = rgb(0x868E96);
constexpr Rgba8 blue = rgb(0x586C7F);
constexpr Rgba8 violet = rgb(0x5C5B66);
constexpr Rgba8 brown = rgb(0x665646);
constexpr Rgba8 bright = rgb(0xE6E6E6);
constexpr Rgba8 active_text = rgb(0xF5F8FA);

// The names of colors in the patterns of picture(): white and black, windows
// ('p'), disabled ('d') and the text on brown ('A') and on blue ('T').
constexpr std::array<std::pair<char, Rgba8>, 6> names{{{'#', black},
                                                       {'W', white},
                                                       {'p', paper},
                                                       {'d', gray},
                                                       {'A', active_text},
                                                       {'T', bright}}};

// Whether \a there is a shade of \a base, as all of a surface and its edges
// are.
bool is_shade(const Rgba8& there, const Rgba8& base) {
  constexpr float darkest = 0.2F;
  constexpr float brightest = 1.65F;
  const float factor = static_cast<float>(there.g) / static_cast<float>(base.g);
  const auto at = [factor](std::uint8_t channel) {
    return static_cast<std::uint8_t>(
        std::lround(std::min(factor * static_cast<float>(channel), 255.0F)));
  };
  return factor > darkest && factor < brightest &&
         is_near(there,
                 {.r = at(base.r), .g = at(base.g), .b = at(base.b), .a = 255});
}

// The name of a color: 'o' for a blue surface, 'b' for a brown one, 'v' for a
// violet one, whatever pixel of them it is; '?' for any other color.
char name_of(const Rgba8& there) {
  const auto* const name =
      std::ranges::find_if(names, [&there](const auto& each) {
        return static_cast<bool>(is_near(there, each.second));
      });
  if (name != names.end()) {
    return name->first;
  }
  if (is_shade(there, blue)) {
    return 'o';
  }
  if (is_shade(there, brown)) {
    return 'b';
  }
  return is_shade(there, violet) ? 'v' : '?';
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

TEST(AfterstepLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_afterstep_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "afterstep", the name
  //   "AfterStep" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(aftersteplook::register_afterstep_look(registry).has_value());
  const auto again = aftersteplook::register_afterstep_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(aftersteplook::afterstep_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "afterstep");
  EXPECT_EQ(info.display_name, "AfterStep");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(AfterstepLookTest, HasItsMeasuredColors) {
  // What is tested: afterstep_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by; menus and
  //   buttons are dark in light windows too, so that their text must not be
  //   that of the window.
  using enum ColorRole;
  const look::Palette light = aftersteplook::afterstep_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = blue},
        Role{.role = menu_item_text, .expected = bright},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = brown},
        Role{.role = list_selected_item_text, .expected = active_text},
        Role{.role = menu_selected_background, .expected = brown},
        Role{.role = menu_selected_item_text, .expected = active_text},
        Role{.role = window_tab, .expected = brown},
        Role{.role = window_text, .expected = active_text},
        Role{.role = window_inactive_tab, .expected = violet},
        Role{.role = window_inactive_text, .expected = bright},
        Role{.role = window_border, .expected = black},
        Role{.role = status_bar, .expected = brown},
        Role{.role = tool_tip_background, .expected = rgb(0x332B23)},
        Role{.role = tool_tip_text, .expected = active_text}}) {
    EXPECT_TRUE(is_near(pixel(light.get(check.role)), check.expected))
        << static_cast<int>(check.role);
  }
  struct Pair {
    ColorRole text;
    ColorRole below;
  };
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = aftersteplook::afterstep_palette(dark);
    for (const Pair& pair :
         {Pair{.text = panel_text, .below = panel_background},
          Pair{.text = document_text, .below = document_background},
          Pair{.text = menu_item_text, .below = menu_background},
          Pair{.text = control_text, .below = control_background},
          Pair{.text = window_inactive_text, .below = window_inactive_tab},
          Pair{.text = menu_selected_item_text,
               .below = menu_selected_background},
          Pair{.text = list_item_text, .below = list_background},
          Pair{.text = list_selected_item_text,
               .below = list_selected_background},
          Pair{.text = window_text, .below = window_tab},
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.35F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        aftersteplook::create_afterstep_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(AfterstepLookTest, FollowsTheAccent) {
  // What is tested: afterstep_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen and progress bars have the accent, title
  //   bars have the accent, windows, menus and buttons keep their colors; text
  //   on yellow is black; the invalid color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = aftersteplook::afterstep_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::window_tab), accent);
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xD9DDE1));
  EXPECT_EQ(palette.get(ColorRole::menu_background), color(0x586C7F));
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xF5F8FA));
  EXPECT_EQ(aftersteplook::afterstep_palette(false, color(0xFFE000))
                .get(ColorRole::window_text),
            color(0x000000));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  const look::Palette own = aftersteplook::afterstep_palette(false, broken);
  EXPECT_EQ(own.get(ColorRole::window_tab), color(0x665646));
  EXPECT_EQ(own.get(ColorRole::status_bar), color(0x665646));
}

TEST(AfterstepLookTest, DrawsButtonsLikeMenus) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 24 in every state, and pixels of its surface and its edges.
  // Success criteria: a black line around a blue surface that gets lighter to
  //   the right, with the edges of an item of AfterStep's menus, the same under
  //   the mouse and disabled; pressed brown without edges, lighter to the right
  //   too, as a button of a window; on the brown of an active title bar, violet
  //   when disabled; a second black line in the default button.
  // Why it matters: the color is all that tells what is pressed or on.
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    char surface = ' ';
  };
  for (const Case& check :
       {Case{.name = "rest", .flags = {}, .surface = 'o'},
        Case{.name = "disabled",
             .flags = ControlState::disabled,
             .surface = 'o'},
        Case{.name = "hover", .flags = ControlState::hover, .surface = 'o'},
        Case{.name = "pressed", .flags = ControlState::clicked, .surface = 'b'},
        Case{.name = "on", .flags = ControlState::activated, .surface = 'b'},
        Case{.name = "on, pressed",
             .flags = ControlStateFlags(ControlState::activated) |
                      ControlState::clicked,
             .surface = 'b'},
        Case{.name = "on, disabled",
             .flags = ControlStateFlags(ControlState::activated) |
                      ControlState::disabled,
             .surface = 'v'}}) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    std::string upper = "####\n";
    std::string lower;
    for (int row = 0; row < 3; row++) {
      upper += '#';
      upper.append(3, check.surface);
      upper += '\n';
      lower.append(3, check.surface);
      lower += "#\n";
    }
    lower += "####\n";
    EXPECT_EQ(picture(image, {0, 0, 4, 4}), upper);
    EXPECT_EQ(picture(image, {76, 20, 80, 24}), lower);
  }
  const test::Image standard = button(ControlState::default_button);
  EXPECT_EQ(picture(standard, {0, 0, 4, 4}), "####\n####\n##oo\n##oo\n");
  EXPECT_EQ(picture(standard, {76, 20, 80, 24}), "oo##\noo##\n####\n####\n");

  // the edges of an item, as measured
  const test::Image rest = button({});
  EXPECT_TRUE(is_near(rest.at(40, 1), rgb(0x698198)));
  EXPECT_TRUE(is_near(rest.at(40, 2), rgb(0x698198)));
  EXPECT_TRUE(is_near(rest.at(1, 12), rgb(0x698198)));
  EXPECT_TRUE(is_near(rest.at(40, 22), rgb(0x2C363F)));
  EXPECT_TRUE(is_near(rest.at(78, 12), rgb(0x2C363F)));
  EXPECT_TRUE(is_near(rest.at(3, 12), rgb(0x34404C), 4));
  EXPECT_TRUE(is_near(rest.at(75, 12), rgb(0x7994B0), 4));
  // a pressed one from its first to its last pixel
  const test::Image pressed = button(ControlState::clicked);
  EXPECT_TRUE(is_near(pressed.at(1, 1), brown));
  EXPECT_TRUE(is_near(pressed.at(78, 22), rgb(0x967E67)));
}

TEST(AfterstepLookTest, LinesTheFocus) {
  // What is tested: the upper left corner of a button with the focus, at rest,
  //   on and pressed, of one in dark windows and of a disabled one.
  // Success criteria: a line inside the black one in the color of the label;
  //   none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  const std::string at_rest = "####\n#TTT\n#Too\n#Too\n";
  EXPECT_EQ(picture(button(focused), {0, 0, 4, 4}), at_rest);
  EXPECT_EQ(picture(button(focused, true), {0, 0, 4, 4}), at_rest);
  EXPECT_EQ(picture(button(focused | ControlState::activated), {0, 0, 4, 4}),
            "####\n#AAA\n#Abb\n#Abb\n");
  EXPECT_EQ(picture(button(focused | ControlState::clicked), {0, 0, 4, 4}),
            "####\n#AAA\n#Abb\n#Abb\n");
  EXPECT_EQ(picture(button(focused | ControlState::disabled), {0, 0, 4, 4}),
            "####\n#ooo\n#ooo\n#ooo\n");
}

TEST(AfterstepLookTest, FlatButtonsRiseUnderTheMouse) {
  // What is tested: a flat button at rest, disabled, under the mouse, pressed
  //   and on.
  // Success criteria: nothing in the first two cases; else a button.
  // Why it matters: tool bars are made of them; the mouse is what shows that
  //   they are buttons.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), paper));
  EXPECT_TRUE(is_near(button(flat | ControlState::disabled).at(40, 0), paper));
  EXPECT_EQ(picture(button(flat | ControlState::hover), {0, 0, 3, 3}),
            "###\n#oo\n#oo\n");
  EXPECT_EQ(picture(button(flat | ControlState::clicked), {0, 0, 3, 3}),
            "###\n#bb\n#bb\n");
  EXPECT_EQ(picture(button(flat | ControlState::activated), {0, 0, 3, 3}),
            "###\n#bb\n#bb\n");
}

TEST(AfterstepLookTest, WritesLabelsInTheColorOfTheState) {
  // What is tested: the color a label is written in, the application's color
  //   being the text's: at rest, under the mouse, on, pressed and disabled; and
  //   one without a color of the application, as that of a check box, in the
  //   same states.
  // Success criteria: once, light on a button, white on one that is on or
  //   pressed, dark when disabled, as in AfterStep's menus; black on a flat
  //   button, which has no surface until the mouse is over it, and beside a
  //   check box, gray there when disabled; none moves.
  // Why it matters: black on blue could hardly be read, and white on the window
  //   not at all.
  const OneGlyphText text;
  struct Written {
    Rgba8 color{};
    gfx::Point origin{};
  };
  const auto label = [&text](ControlStateFlags flags, bool is_button = true) {
    const look::Palette palette = aftersteplook::afterstep_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    aftersteplook::create_afterstep_look()->draw_label(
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
       {Case{.flags = {}, .on_button = bright, .beside = black},
        Case{
            .flags = ControlState::hover, .on_button = bright, .beside = black},
        Case{.flags = ControlState::activated,
             .on_button = active_text,
             .beside = black},
        Case{.flags = ControlState::clicked,
             .on_button = active_text,
             .beside = black},
        Case{.flags = ControlState::disabled,
             .on_button = night,
             .beside = gray},
        Case{.flags = ControlState::flat, .on_button = black, .beside = black},
        Case{.flags =
                 ControlStateFlags(ControlState::flat) | ControlState::disabled,
             .on_button = gray,
             .beside = gray},
        Case{.flags =
                 ControlStateFlags(ControlState::flat) | ControlState::hover,
             .on_button = bright,
             .beside = black}}) {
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

TEST(AfterstepLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 14 x 14 off, on, under
  //   the mouse, pressed and disabled, and a check box in between; and in dark
  //   windows.
  // Success criteria: a white field in a black line, on with a brown square of
  //   8 x 8, a radio button with a disk
  //   of that size; in between a bar; the mouse changes nothing, pressed the
  //   field is pale blue; disabled the mark is gray on the window's color.
  // Why it matters: the mark is all that is on.
  const ControlStateFlags on = ControlState::activated;
  const ControlStateFlags disabled = ControlState::disabled;
  const gfx::Rect whole{0, 0, 14, 14};
  EXPECT_EQ(picture(mark(false, {}), whole),
            "##############\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "##############\n");
  EXPECT_EQ(picture(mark(false, on), whole),
            "##############\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "##############\n");
  EXPECT_EQ(picture(mark(false, ControlState::partially_activated), whole),
            "##############\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "##############\n");
  EXPECT_EQ(picture(mark(true, {}), whole),
            "pppp######pppp\n"
            "pp##WWWWWW##pp\n"
            "p#WWWWWWWWWW#p\n"
            "p#WWWWWWWWWW#p\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "p#WWWWWWWWWW#p\n"
            "p#WWWWWWWWWW#p\n"
            "pp##WWWWWW##pp\n"
            "pppp######pppp\n");
  EXPECT_EQ(picture(mark(true, on), whole),
            "pppp######pppp\n"
            "pp##WWWWWW##pp\n"
            "p#WWWWWWWWWW#p\n"
            "p#WWWbbbbWWW#p\n"
            "#WWWbbbbbbWWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWbbbbbbbbWW#\n"
            "#WWWbbbbbbWWW#\n"
            "p#WWWbbbbWWW#p\n"
            "p#WWWWWWWWWW#p\n"
            "pp##WWWWWW##pp\n"
            "pppp######pppp\n");
  for (const bool radio : {false, true}) {
    EXPECT_TRUE(is_near(mark(radio, on).at(7, 7), brown));
    EXPECT_EQ(picture(mark(radio, ControlState::hover), whole),
              picture(mark(radio, {}), whole));
    EXPECT_TRUE(
        is_near(mark(radio, ControlState::clicked).at(7, 7), rgb(0xC5CCD2)));
    EXPECT_TRUE(is_near(mark(radio, on | disabled).at(7, 7), gray));
    EXPECT_TRUE(is_near(mark(radio, disabled).at(7, 7), paper));
    EXPECT_TRUE(is_near(mark(radio, on, true).at(7, 7), rgb(0xCCAC8C)));
    EXPECT_TRUE(is_near(mark(radio, {}, true).at(7, 7), rgb(0x171C21)));
  }
}

TEST(AfterstepLookTest, MarksTheFocusOfCheckBoxes) {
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
        for (std::int32_t i = 0; i < 14 * 14; i++) {
          const int step = std::abs(with.at(i % 14, i / 14).g -
                                    without.at(i % 14, i / 14).g);
          differing += step > 40 ? 1 : 0;
        }
        EXPECT_GT(differing, 5) << dark << radio;
      }
    }
  }
}

TEST(AfterstepLookTest, DrawsTheIconOfAToolButton) {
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

TEST(AfterstepLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 36 x 16, off, on, and on but disabled.
  // Success criteria: off, a blue handle is in the left half and the rest is
  //   violet; on, it is in the right half and the rest is brown; violet when
  //   disabled.
  // Why it matters: NewGUI has this control and AfterStep has not; it must be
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
            "#oooooooooooooooo#vvvvvvvvvvvvvvvvv#\n");
  EXPECT_EQ(picture(toggle(on), {0, 8, 36, 9}),
            "#bbbbbbbbbbbbbbbbb#oooooooooooooooo#\n");
  EXPECT_EQ(picture(toggle(on | ControlState::disabled), {8, 8, 9, 9}), "v\n");
}

TEST(AfterstepLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 140 x 14 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: a white field in a black line, filled with the surface of
  //   an active title bar up to a black line; the application's color takes the
  //   place of the brown and gets lighter to the right too.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 14,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0x665646);
  EXPECT_EQ(picture(image, {0, 0, 4, 3}), "####\n#bbb\n#bbb\n");
  EXPECT_EQ(picture(image, {52, 11, 62, 14}),
            "bbbb#WWWWW\nbbbb#WWWWW\n##########\n");
  EXPECT_GT(image.at(50, 7).g, image.at(8, 7).g + 30);
  const test::Image green = progress(56, 0x4E9A06);
  EXPECT_GT(green.at(50, 7).g, green.at(8, 7).g + 50);
  EXPECT_GT(green.at(30, 7).g, green.at(30, 7).r + 40);
  EXPECT_EQ(count(pattern(progress(0, 0x665646), {1, 1, 139, 13}, white)),
            138 * 12);
  EXPECT_EQ(picture(progress(139, 0x665646), {136, 6, 140, 7}), "bbb#\n");
}

TEST(AfterstepLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held, with
  //   the focus and disabled, in both directions.
  // Success criteria: a groove of 6 whatever NewGUI gives, violet as the bar
  //   below a window without the focus, filled up to the thumb if the
  //   application gives a second color, from below when upright; a blue thumb
  //   of 11 x 18 at a font of 12, brown while held.
  // Why it matters: the thumb is what one takes; one that lay across the groove
  //   would be another look's.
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
  EXPECT_EQ(picture(one, {0, 12, 4, 18}),
            "####\n#vvv\n#vvv\n#vvv\n#vvv\n####\n");
  // its edges, as measured
  EXPECT_TRUE(is_near(one.at(50, 13), rgb(0x6E6D7A)));
  EXPECT_TRUE(is_near(one.at(50, 16), rgb(0x2E2D33)));
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0x70 && there.r < 8 && there.b < 8;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 14)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 14)));
  EXPECT_TRUE(is_green(slider(upright, true).at(14, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(14, 40)));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = aftersteplook::create_afterstep_look();
  const gfx::Size size{std::round(11 * factor), std::round(18 * factor)};
  EXPECT_EQ(look->slider_thumb_size(system, across), size);
  EXPECT_EQ(look->slider_thumb_size(system, upright),
            (gfx::Size{size.h, size.w}));
  const auto thumb = [&](ControlStateFlags flags,
                         layout::Orientation orientation) {
    const bool level = orientation == layout::Orientation::horizontal;
    return drawn(level ? 11 : 18, level ? 18 : 11,
                 [=](const look::ControlLook& given, look::DrawContext& context,
                     gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           orientation);
                 });
  };
  const gfx::Rect corner{0, 0, 3, 3};
  const test::Image rest = thumb({}, across);
  EXPECT_EQ(picture(rest, corner), "###\n#oo\n#oo\n");
  EXPECT_EQ(picture(thumb({}, upright), {15, 8, 18, 11}), "oo#\noo#\n###\n");
  for (const ControlState state :
       {ControlState::hover, ControlState::disabled}) {
    EXPECT_EQ(picture(thumb(state, across), corner), picture(rest, corner));
  }
  EXPECT_EQ(picture(thumb(ControlState::clicked, across), corner),
            "###\n#bb\n#bb\n");
  EXPECT_EQ(picture(thumb(ControlState::focused, across), corner),
            "###\n#TT\n#To\n");
}

TEST(AfterstepLookTest, TabsStandInARow) {
  // What is tested: the first and the second tab of 60 x 22 above their page
  //   and of 40 x 40 at the other sides, chosen, with the focus and not chosen,
  //   in the bar the look draws.
  // Success criteria: surfaces in black lines, brown when chosen and in the
  //   color of the window otherwise, since NewGUI writes their labels in that
  //   of its text, also at the end where the second lies over the last pixel of
  //   the first; the line of the page goes on below them; the focus is a line
  //   inside.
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
  const gfx::Rect upper{0, 0, 3, 3};
  const gfx::Rect lower{57, 19, 60, 22};
  const auto above = look::Border::top;
  EXPECT_EQ(picture(tab(above, true, 0), upper), "###\n#bb\n#bb\n");
  EXPECT_EQ(picture(tab(above, true, 0), lower), "bb#\nbb#\n###\n");
  EXPECT_EQ(picture(tab(above, true, 0, ControlState::focused), upper),
            "###\n#AA\n#Ab\n");
  // the lines on both sides and the window's color between them
  for (const std::int32_t index : {0, 1}) {
    const test::Image other = tab(above, false, index);
    EXPECT_EQ(pattern(other, upper, black), "###\n#..\n#..\n");
    EXPECT_EQ(pattern(other, lower, black), "..#\n..#\n###\n");
    EXPECT_TRUE(is_near(other.at(30, 11), paper));
    EXPECT_GT(other.at(30, 1).g, paper.g);
    EXPECT_LT(other.at(30, 20).g, paper.g - 80);
  }
  for (const look::Border side : {look::Border::left, look::Border::right}) {
    for (const std::int32_t index : {0, 1}) {
      EXPECT_EQ(pattern(tab(side, false, index), {18, 0, 21, 2}, black),
                "###\n...\n");
    }
    EXPECT_EQ(picture(tab(side, true, 1), {0, 18, 2, 19}), "#b\n");
    EXPECT_EQ(picture(tab(side, true, 1), {38, 18, 40, 19}), "b#\n");
  }
}

TEST(AfterstepLookTest, FramesThePageOfTabs) {
  // What is tested: the page of a tab view, 250 x 40, whose upper side is the
  //   bar's.
  // Success criteria: a black line, but none above.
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
  EXPECT_EQ(picture(page, {247, 37, 250, 40}), "pp#\npp#\n###\n");
  EXPECT_EQ(picture(page, {0, 0, 3, 2}), "#pp\n#pp\n");
  EXPECT_EQ(inside, (gfx::Rect{2, 0, 248, 38}));
}

TEST(AfterstepLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 16 and one of 16 x 100 at rest, under
  //   the mouse, held and with nothing to scroll, with its buttons at rest,
  //   pressed and disabled.
  // Success criteria: a dark lane in a black line, a blue handle between two
  // black
  //   lines and blue buttons with the arrow of AfterStep's title bars, as
  //   measured; the mouse changes nothing; a pressed button is brown; with
  //   nothing to
  //   scroll there are neither buttons nor a handle.
  // Why it matters: the handle shows which part of the document one sees.
  const auto bar = [](layout::Orientation orientation, ControlStateFlags flags,
                      ControlStateFlags button_flags = {},
                      bool pressed_button = false) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          // NewGUI keeps a pixel for the bar's line on every side
          look.draw_scroll_bar_button(
              context, {1, 1, 15, 15}, {}, {}, button_flags,
              upright ? look::ArrowDirection::up : look::ArrowDirection::left,
              orientation, pressed_button);
          look.draw_scroll_bar_button(
              context,
              upright ? gfx::Rect{1, 85, 15, 99} : gfx::Rect{85, 1, 99, 15}, {},
              {}, button_flags,
              upright ? look::ArrowDirection::down
                      : look::ArrowDirection::right,
              orientation, pressed_button);
          if (flags.has(ControlState::disabled)) {
            return;
          }
          gfx::Rect thumb =
              upright ? gfx::Rect{1, 30, 15, 60} : gfx::Rect{30, 1, 60, 15};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const auto upright = layout::Orientation::vertical;
  const auto across = layout::Orientation::horizontal;
  const test::Image level = bar(across, {});
  EXPECT_EQ(picture(level, {0, 7, 100, 8}),
            "#ooooTTTTToooo#vvvvvvvvvvvvvvv#oooooooooooooooooooooooooooo#"
            "vvvvvvvvvvvvvvvvvvvvvvvvv#ooooTTTTToooo#\n");
  EXPECT_TRUE(is_near(level.at(20, 7), rgb(0x2E2D33)));
  // the arrow, as measured in the title bar of AfterStep
  EXPECT_EQ(pattern(level, {5, 3, 10, 12}, bright),
            "....#\n"
            "...##\n"
            "..###\n"
            ".####\n"
            "#####\n"
            ".####\n"
            "..###\n"
            "...##\n"
            "....#\n");
  EXPECT_EQ(pattern(level, {90, 3, 95, 12}, bright),
            "#....\n"
            "##...\n"
            "###..\n"
            "####.\n"
            "#####\n"
            "####.\n"
            "###..\n"
            "##...\n"
            "#....\n");
  const test::Image tall = bar(upright, {});
  EXPECT_EQ(picture(tall, {7, 0, 8, 16}),
            "#\no\no\no\no\nT\nT\nT\nT\nT\no\no\no\no\n#\nv\n");
  EXPECT_EQ(picture(tall, {0, 29, 2, 32}), "#v\n##\n#o\n");
  EXPECT_EQ(picture(tall, {0, 58, 2, 61}), "#o\n##\n#v\n");
  for (const auto orientation : {across, upright}) {
    const gfx::Rect whole = orientation == across ? gfx::Rect{0, 0, 100, 16}
                                                  : gfx::Rect{0, 0, 16, 100};
    const std::string rest = picture(bar(orientation, {}), whole);
    EXPECT_EQ(picture(bar(orientation, ControlState::hover), whole), rest);
    EXPECT_EQ(picture(bar(orientation, ControlState::clicked), whole), rest);
    // nothing but the lane and its line
    const std::string empty = picture(
        bar(orientation, ControlState::disabled, ControlState::disabled),
        whole);
    EXPECT_EQ(std::ranges::count(empty, 'v'), 98 * 14);
  }
  const test::Image pressed = bar(across, {}, {}, true);
  EXPECT_EQ(picture(pressed, {0, 0, 4, 4}), "####\n#bbb\n#bbb\n#bbb\n");
  EXPECT_EQ(count(pattern(pressed, {1, 1, 15, 15}, active_text)), 25);
  EXPECT_TRUE(aftersteplook::create_afterstep_look()->has_scroll_bar_arrows());
}

// A pixel of the original's menu, from the left upper corner of an item on.
struct Dot {
  std::int32_t x = 0;
  std::int32_t y = 0;
  std::uint32_t expected = 0;
};

// An item of 227 x 24 without a label, as measured
const std::vector<Dot> item_dots{{.x = 0, .y = 0, .expected = 0x7E9AB6},
                                 {.x = 1, .y = 0, .expected = 0x698198},
                                 {.x = 2, .y = 0, .expected = 0x698198},
                                 {.x = 10, .y = 0, .expected = 0x698198},
                                 {.x = 80, .y = 0, .expected = 0x698198},
                                 {.x = 140, .y = 0, .expected = 0x698198},
                                 {.x = 170, .y = 0, .expected = 0x698198},
                                 {.x = 200, .y = 0, .expected = 0x698198},
                                 {.x = 212, .y = 0, .expected = 0x698198},
                                 {.x = 223, .y = 0, .expected = 0x698198},
                                 {.x = 224, .y = 0, .expected = 0x698198},
                                 {.x = 225, .y = 0, .expected = 0x698198},
                                 {.x = 226, .y = 0, .expected = 0x7792AC},
                                 {.x = 0, .y = 1, .expected = 0x698198},
                                 {.x = 1, .y = 1, .expected = 0x7D99B5},
                                 {.x = 2, .y = 1, .expected = 0x688097},
                                 {.x = 10, .y = 1, .expected = 0x688097},
                                 {.x = 80, .y = 1, .expected = 0x688097},
                                 {.x = 140, .y = 1, .expected = 0x688097},
                                 {.x = 170, .y = 1, .expected = 0x688097},
                                 {.x = 200, .y = 1, .expected = 0x688097},
                                 {.x = 212, .y = 1, .expected = 0x688097},
                                 {.x = 223, .y = 1, .expected = 0x688097},
                                 {.x = 224, .y = 1, .expected = 0x688097},
                                 {.x = 225, .y = 1, .expected = 0x688097},
                                 {.x = 226, .y = 1, .expected = 0x7691AB},
                                 {.x = 0, .y = 2, .expected = 0x698198},
                                 {.x = 1, .y = 2, .expected = 0x4E5F71},
                                 {.x = 2, .y = 2, .expected = 0x34404D},
                                 {.x = 10, .y = 2, .expected = 0x374450},
                                 {.x = 80, .y = 2, .expected = 0x4D5E70},
                                 {.x = 140, .y = 2, .expected = 0x60768C},
                                 {.x = 170, .y = 2, .expected = 0x698199},
                                 {.x = 200, .y = 2, .expected = 0x738DA7},
                                 {.x = 212, .y = 2, .expected = 0x7691AC},
                                 {.x = 223, .y = 2, .expected = 0x7A95B1},
                                 {.x = 224, .y = 2, .expected = 0x7089A3},
                                 {.x = 225, .y = 2, .expected = 0x667D95},
                                 {.x = 226, .y = 2, .expected = 0x2C363F},
                                 {.x = 0, .y = 3, .expected = 0x698198},
                                 {.x = 1, .y = 3, .expected = 0x4E5F71},
                                 {.x = 2, .y = 3, .expected = 0x34404C},
                                 {.x = 10, .y = 3, .expected = 0x374450},
                                 {.x = 80, .y = 3, .expected = 0x4D5E70},
                                 {.x = 140, .y = 3, .expected = 0x5F768B},
                                 {.x = 170, .y = 3, .expected = 0x698199},
                                 {.x = 200, .y = 3, .expected = 0x728DA6},
                                 {.x = 212, .y = 3, .expected = 0x7691AC},
                                 {.x = 223, .y = 3, .expected = 0x7995B1},
                                 {.x = 224, .y = 3, .expected = 0x7089A2},
                                 {.x = 225, .y = 3, .expected = 0x667D95},
                                 {.x = 226, .y = 3, .expected = 0x2C363F},
                                 {.x = 0, .y = 4, .expected = 0x698198},
                                 {.x = 1, .y = 4, .expected = 0x4E5F71},
                                 {.x = 2, .y = 4, .expected = 0x34404C},
                                 {.x = 10, .y = 4, .expected = 0x374350},
                                 {.x = 80, .y = 4, .expected = 0x4D5E70},
                                 {.x = 140, .y = 4, .expected = 0x5F758B},
                                 {.x = 170, .y = 4, .expected = 0x698199},
                                 {.x = 200, .y = 4, .expected = 0x728CA6},
                                 {.x = 212, .y = 4, .expected = 0x7691AC},
                                 {.x = 223, .y = 4, .expected = 0x7995B1},
                                 {.x = 224, .y = 4, .expected = 0x7088A2},
                                 {.x = 225, .y = 4, .expected = 0x667D95},
                                 {.x = 226, .y = 4, .expected = 0x2C363F},
                                 {.x = 0, .y = 5, .expected = 0x698198},
                                 {.x = 1, .y = 5, .expected = 0x4E5F71},
                                 {.x = 2, .y = 5, .expected = 0x34404D},
                                 {.x = 10, .y = 5, .expected = 0x374450},
                                 {.x = 80, .y = 5, .expected = 0x4D5E70},
                                 {.x = 140, .y = 5, .expected = 0x60768C},
                                 {.x = 170, .y = 5, .expected = 0x698199},
                                 {.x = 200, .y = 5, .expected = 0x738DA7},
                                 {.x = 212, .y = 5, .expected = 0x7691AC},
                                 {.x = 223, .y = 5, .expected = 0x7A95B1},
                                 {.x = 224, .y = 5, .expected = 0x7089A3},
                                 {.x = 225, .y = 5, .expected = 0x667D95},
                                 {.x = 226, .y = 5, .expected = 0x2C363F},
                                 {.x = 0, .y = 6, .expected = 0x698198},
                                 {.x = 1, .y = 6, .expected = 0x4E5F71},
                                 {.x = 2, .y = 6, .expected = 0x34404C},
                                 {.x = 10, .y = 6, .expected = 0x374450},
                                 {.x = 80, .y = 6, .expected = 0x4D5E70},
                                 {.x = 140, .y = 6, .expected = 0x5F768B},
                                 {.x = 170, .y = 6, .expected = 0x698199},
                                 {.x = 200, .y = 6, .expected = 0x728DA6},
                                 {.x = 212, .y = 6, .expected = 0x7691AC},
                                 {.x = 223, .y = 6, .expected = 0x7995B1},
                                 {.x = 224, .y = 6, .expected = 0x7089A2},
                                 {.x = 225, .y = 6, .expected = 0x667D95},
                                 {.x = 226, .y = 6, .expected = 0x2C363F},
                                 {.x = 0, .y = 7, .expected = 0x698198},
                                 {.x = 1, .y = 7, .expected = 0x4E5F71},
                                 {.x = 2, .y = 7, .expected = 0x34404C},
                                 {.x = 10, .y = 7, .expected = 0x374350},
                                 {.x = 80, .y = 7, .expected = 0x4D5E70},
                                 {.x = 140, .y = 7, .expected = 0x5F758B},
                                 {.x = 170, .y = 7, .expected = 0x698199},
                                 {.x = 200, .y = 7, .expected = 0x728CA6},
                                 {.x = 212, .y = 7, .expected = 0x7691AC},
                                 {.x = 223, .y = 7, .expected = 0x7995B1},
                                 {.x = 224, .y = 7, .expected = 0x7088A2},
                                 {.x = 225, .y = 7, .expected = 0x667D95},
                                 {.x = 226, .y = 7, .expected = 0x2C363F},
                                 {.x = 0, .y = 8, .expected = 0x698198},
                                 {.x = 1, .y = 8, .expected = 0x4E5F71},
                                 {.x = 2, .y = 8, .expected = 0x34404D},
                                 {.x = 10, .y = 8, .expected = 0x374450},
                                 {.x = 80, .y = 8, .expected = 0x4D5E70},
                                 {.x = 140, .y = 8, .expected = 0x60768C},
                                 {.x = 170, .y = 8, .expected = 0x698199},
                                 {.x = 200, .y = 8, .expected = 0x738DA7},
                                 {.x = 212, .y = 8, .expected = 0x7691AC},
                                 {.x = 223, .y = 8, .expected = 0x7A95B1},
                                 {.x = 224, .y = 8, .expected = 0x7089A3},
                                 {.x = 225, .y = 8, .expected = 0x667D95},
                                 {.x = 226, .y = 8, .expected = 0x2C363F},
                                 {.x = 0, .y = 9, .expected = 0x698198},
                                 {.x = 1, .y = 9, .expected = 0x4E5F71},
                                 {.x = 2, .y = 9, .expected = 0x34404C},
                                 {.x = 10, .y = 9, .expected = 0x374450},
                                 {.x = 80, .y = 9, .expected = 0x4D5E70},
                                 {.x = 140, .y = 9, .expected = 0x5F768B},
                                 {.x = 170, .y = 9, .expected = 0x698199},
                                 {.x = 200, .y = 9, .expected = 0x728DA6},
                                 {.x = 212, .y = 9, .expected = 0x7691AC},
                                 {.x = 223, .y = 9, .expected = 0x7995B1},
                                 {.x = 224, .y = 9, .expected = 0x7089A2},
                                 {.x = 225, .y = 9, .expected = 0x667D95},
                                 {.x = 226, .y = 9, .expected = 0x2C363F},
                                 {.x = 0, .y = 10, .expected = 0x698198},
                                 {.x = 1, .y = 10, .expected = 0x4E5F71},
                                 {.x = 2, .y = 10, .expected = 0x34404C},
                                 {.x = 10, .y = 10, .expected = 0x374350},
                                 {.x = 80, .y = 10, .expected = 0x4D5E70},
                                 {.x = 140, .y = 10, .expected = 0x5F758B},
                                 {.x = 170, .y = 10, .expected = 0x698199},
                                 {.x = 200, .y = 10, .expected = 0x728CA6},
                                 {.x = 212, .y = 10, .expected = 0x7691AC},
                                 {.x = 223, .y = 10, .expected = 0x7995B1},
                                 {.x = 224, .y = 10, .expected = 0x7088A2},
                                 {.x = 225, .y = 10, .expected = 0x667D95},
                                 {.x = 226, .y = 10, .expected = 0x2C363F},
                                 {.x = 0, .y = 11, .expected = 0x698198},
                                 {.x = 1, .y = 11, .expected = 0x4E5F71},
                                 {.x = 2, .y = 11, .expected = 0x34404D},
                                 {.x = 10, .y = 11, .expected = 0x374450},
                                 {.x = 80, .y = 11, .expected = 0x4D5E70},
                                 {.x = 140, .y = 11, .expected = 0x60768C},
                                 {.x = 170, .y = 11, .expected = 0x698199},
                                 {.x = 200, .y = 11, .expected = 0x738DA7},
                                 {.x = 212, .y = 11, .expected = 0x7691AC},
                                 {.x = 223, .y = 11, .expected = 0x7A95B1},
                                 {.x = 224, .y = 11, .expected = 0x7089A3},
                                 {.x = 225, .y = 11, .expected = 0x667D95},
                                 {.x = 226, .y = 11, .expected = 0x2C363F},
                                 {.x = 0, .y = 12, .expected = 0x698198},
                                 {.x = 1, .y = 12, .expected = 0x4E5F71},
                                 {.x = 2, .y = 12, .expected = 0x34404C},
                                 {.x = 10, .y = 12, .expected = 0x374450},
                                 {.x = 80, .y = 12, .expected = 0x4D5E70},
                                 {.x = 140, .y = 12, .expected = 0x5F768B},
                                 {.x = 170, .y = 12, .expected = 0x698199},
                                 {.x = 200, .y = 12, .expected = 0x728DA6},
                                 {.x = 212, .y = 12, .expected = 0x7691AC},
                                 {.x = 223, .y = 12, .expected = 0x7995B1},
                                 {.x = 224, .y = 12, .expected = 0x7089A2},
                                 {.x = 225, .y = 12, .expected = 0x667D95},
                                 {.x = 226, .y = 12, .expected = 0x2C363F},
                                 {.x = 0, .y = 13, .expected = 0x698198},
                                 {.x = 1, .y = 13, .expected = 0x4E5F71},
                                 {.x = 2, .y = 13, .expected = 0x34404C},
                                 {.x = 10, .y = 13, .expected = 0x374350},
                                 {.x = 80, .y = 13, .expected = 0x4D5E70},
                                 {.x = 140, .y = 13, .expected = 0x5F758B},
                                 {.x = 170, .y = 13, .expected = 0x698199},
                                 {.x = 200, .y = 13, .expected = 0x728CA6},
                                 {.x = 212, .y = 13, .expected = 0x7691AC},
                                 {.x = 223, .y = 13, .expected = 0x7995B1},
                                 {.x = 224, .y = 13, .expected = 0x7088A2},
                                 {.x = 225, .y = 13, .expected = 0x667D95},
                                 {.x = 226, .y = 13, .expected = 0x2C363F},
                                 {.x = 0, .y = 14, .expected = 0x698198},
                                 {.x = 1, .y = 14, .expected = 0x4E5F71},
                                 {.x = 2, .y = 14, .expected = 0x34404D},
                                 {.x = 10, .y = 14, .expected = 0x374450},
                                 {.x = 80, .y = 14, .expected = 0x4D5E70},
                                 {.x = 140, .y = 14, .expected = 0x60768C},
                                 {.x = 170, .y = 14, .expected = 0x698199},
                                 {.x = 200, .y = 14, .expected = 0x738DA7},
                                 {.x = 212, .y = 14, .expected = 0x7691AC},
                                 {.x = 223, .y = 14, .expected = 0x7A95B1},
                                 {.x = 224, .y = 14, .expected = 0x7089A3},
                                 {.x = 225, .y = 14, .expected = 0x667D95},
                                 {.x = 226, .y = 14, .expected = 0x2C363F},
                                 {.x = 0, .y = 15, .expected = 0x698198},
                                 {.x = 1, .y = 15, .expected = 0x4E5F71},
                                 {.x = 2, .y = 15, .expected = 0x34404C},
                                 {.x = 10, .y = 15, .expected = 0x374450},
                                 {.x = 80, .y = 15, .expected = 0x4D5E70},
                                 {.x = 140, .y = 15, .expected = 0x5F768B},
                                 {.x = 170, .y = 15, .expected = 0x698199},
                                 {.x = 200, .y = 15, .expected = 0x728DA6},
                                 {.x = 212, .y = 15, .expected = 0x7691AC},
                                 {.x = 223, .y = 15, .expected = 0x7995B1},
                                 {.x = 224, .y = 15, .expected = 0x7089A2},
                                 {.x = 225, .y = 15, .expected = 0x667D95},
                                 {.x = 226, .y = 15, .expected = 0x2C363F},
                                 {.x = 0, .y = 16, .expected = 0x698198},
                                 {.x = 1, .y = 16, .expected = 0x4E5F71},
                                 {.x = 2, .y = 16, .expected = 0x34404C},
                                 {.x = 10, .y = 16, .expected = 0x374350},
                                 {.x = 80, .y = 16, .expected = 0x4D5E70},
                                 {.x = 140, .y = 16, .expected = 0x5F758B},
                                 {.x = 170, .y = 16, .expected = 0x698199},
                                 {.x = 200, .y = 16, .expected = 0x728CA6},
                                 {.x = 212, .y = 16, .expected = 0x7691AC},
                                 {.x = 223, .y = 16, .expected = 0x7995B1},
                                 {.x = 224, .y = 16, .expected = 0x7088A2},
                                 {.x = 225, .y = 16, .expected = 0x667D95},
                                 {.x = 226, .y = 16, .expected = 0x2C363F},
                                 {.x = 0, .y = 17, .expected = 0x698198},
                                 {.x = 1, .y = 17, .expected = 0x4E5F71},
                                 {.x = 2, .y = 17, .expected = 0x34404D},
                                 {.x = 10, .y = 17, .expected = 0x374450},
                                 {.x = 80, .y = 17, .expected = 0x4D5E70},
                                 {.x = 140, .y = 17, .expected = 0x60768C},
                                 {.x = 170, .y = 17, .expected = 0x698199},
                                 {.x = 200, .y = 17, .expected = 0x738DA7},
                                 {.x = 212, .y = 17, .expected = 0x7691AC},
                                 {.x = 223, .y = 17, .expected = 0x7A95B1},
                                 {.x = 224, .y = 17, .expected = 0x7089A3},
                                 {.x = 225, .y = 17, .expected = 0x667D95},
                                 {.x = 226, .y = 17, .expected = 0x2C363F},
                                 {.x = 0, .y = 18, .expected = 0x698198},
                                 {.x = 1, .y = 18, .expected = 0x4E5F71},
                                 {.x = 2, .y = 18, .expected = 0x34404C},
                                 {.x = 10, .y = 18, .expected = 0x374450},
                                 {.x = 80, .y = 18, .expected = 0x4D5E70},
                                 {.x = 140, .y = 18, .expected = 0x5F768B},
                                 {.x = 170, .y = 18, .expected = 0x698199},
                                 {.x = 200, .y = 18, .expected = 0x728DA6},
                                 {.x = 212, .y = 18, .expected = 0x7691AC},
                                 {.x = 223, .y = 18, .expected = 0x7995B1},
                                 {.x = 224, .y = 18, .expected = 0x7089A2},
                                 {.x = 225, .y = 18, .expected = 0x667D95},
                                 {.x = 226, .y = 18, .expected = 0x2C363F},
                                 {.x = 0, .y = 19, .expected = 0x698198},
                                 {.x = 1, .y = 19, .expected = 0x4E5F71},
                                 {.x = 2, .y = 19, .expected = 0x34404C},
                                 {.x = 10, .y = 19, .expected = 0x374350},
                                 {.x = 80, .y = 19, .expected = 0x4D5E70},
                                 {.x = 140, .y = 19, .expected = 0x5F758B},
                                 {.x = 170, .y = 19, .expected = 0x698199},
                                 {.x = 200, .y = 19, .expected = 0x728CA6},
                                 {.x = 212, .y = 19, .expected = 0x7691AC},
                                 {.x = 223, .y = 19, .expected = 0x7995B1},
                                 {.x = 224, .y = 19, .expected = 0x7088A2},
                                 {.x = 225, .y = 19, .expected = 0x667D95},
                                 {.x = 226, .y = 19, .expected = 0x2C363F},
                                 {.x = 0, .y = 20, .expected = 0x698198},
                                 {.x = 1, .y = 20, .expected = 0x333F4B},
                                 {.x = 2, .y = 20, .expected = 0x333F4C},
                                 {.x = 10, .y = 20, .expected = 0x36434F},
                                 {.x = 80, .y = 20, .expected = 0x4C5D6F},
                                 {.x = 140, .y = 20, .expected = 0x5F758B},
                                 {.x = 170, .y = 20, .expected = 0x688098},
                                 {.x = 200, .y = 20, .expected = 0x728CA6},
                                 {.x = 212, .y = 20, .expected = 0x7590AB},
                                 {.x = 223, .y = 20, .expected = 0x7994B0},
                                 {.x = 224, .y = 20, .expected = 0x7089A3},
                                 {.x = 225, .y = 20, .expected = 0x667D95},
                                 {.x = 226, .y = 20, .expected = 0x2C363F},
                                 {.x = 0, .y = 21, .expected = 0x698198},
                                 {.x = 1, .y = 21, .expected = 0x3B4957},
                                 {.x = 2, .y = 21, .expected = 0x323E4A},
                                 {.x = 10, .y = 21, .expected = 0x35424D},
                                 {.x = 80, .y = 21, .expected = 0x485869},
                                 {.x = 140, .y = 21, .expected = 0x586D81},
                                 {.x = 170, .y = 21, .expected = 0x61778D},
                                 {.x = 200, .y = 21, .expected = 0x698198},
                                 {.x = 212, .y = 21, .expected = 0x6C859E},
                                 {.x = 223, .y = 21, .expected = 0x6C859E},
                                 {.x = 224, .y = 21, .expected = 0x7089A2},
                                 {.x = 225, .y = 21, .expected = 0x667D95},
                                 {.x = 226, .y = 21, .expected = 0x2C363F},
                                 {.x = 0, .y = 22, .expected = 0x698198},
                                 {.x = 1, .y = 22, .expected = 0x445363},
                                 {.x = 2, .y = 22, .expected = 0x313D48},
                                 {.x = 10, .y = 22, .expected = 0x343F4B},
                                 {.x = 80, .y = 22, .expected = 0x445363},
                                 {.x = 140, .y = 22, .expected = 0x526577},
                                 {.x = 170, .y = 22, .expected = 0x596E82},
                                 {.x = 200, .y = 22, .expected = 0x60768C},
                                 {.x = 212, .y = 22, .expected = 0x637A90},
                                 {.x = 223, .y = 22, .expected = 0x657D94},
                                 {.x = 224, .y = 22, .expected = 0x60768C},
                                 {.x = 225, .y = 22, .expected = 0x667D95},
                                 {.x = 226, .y = 22, .expected = 0x2C363F},
                                 {.x = 0, .y = 23, .expected = 0x698198},
                                 {.x = 1, .y = 23, .expected = 0x7792AC},
                                 {.x = 2, .y = 23, .expected = 0x2C363F},
                                 {.x = 10, .y = 23, .expected = 0x2C363F},
                                 {.x = 80, .y = 23, .expected = 0x2C363F},
                                 {.x = 140, .y = 23, .expected = 0x2C363F},
                                 {.x = 170, .y = 23, .expected = 0x2C363F},
                                 {.x = 200, .y = 23, .expected = 0x2C363F},
                                 {.x = 212, .y = 23, .expected = 0x2C363F},
                                 {.x = 223, .y = 23, .expected = 0x2C363F},
                                 {.x = 224, .y = 23, .expected = 0x2C363F},
                                 {.x = 225, .y = 23, .expected = 0x161B1F},
                                 {.x = 226, .y = 23, .expected = 0x2C363F}};
// The chosen one, where its label is not, and without the three pixels of its
// edges that are slightly brown instead of gray
const std::vector<Dot> chosen_dots{{.x = 0, .y = 0, .expected = 0x494949},
                                   {.x = 1, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 2, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 10, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 140, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 170, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 200, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 223, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 224, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 225, .y = 0, .expected = 0x3D3D3D},
                                   {.x = 0, .y = 1, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 1, .expected = 0x484848},
                                   {.x = 2, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 10, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 140, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 170, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 200, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 223, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 224, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 225, .y = 1, .expected = 0x3C3C3C},
                                   {.x = 0, .y = 2, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 2, .expected = 0x504840},
                                   {.x = 2, .y = 2, .expected = 0x655545},
                                   {.x = 10, .y = 2, .expected = 0x615243},
                                   {.x = 140, .y = 2, .expected = 0x27211B},
                                   {.x = 170, .y = 2, .expected = 0x191611},
                                   {.x = 200, .y = 2, .expected = 0x0C0A08},
                                   {.x = 223, .y = 2, .expected = 0x020201},
                                   {.x = 224, .y = 2, .expected = 0x030302},
                                   {.x = 225, .y = 2, .expected = 0x060504},
                                   {.x = 226, .y = 2, .expected = 0x191511},
                                   {.x = 0, .y = 3, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 3, .expected = 0x504840},
                                   {.x = 2, .y = 3, .expected = 0x655545},
                                   {.x = 10, .y = 3, .expected = 0x615243},
                                   {.x = 140, .y = 3, .expected = 0x27211B},
                                   {.x = 170, .y = 3, .expected = 0x191611},
                                   {.x = 200, .y = 3, .expected = 0x0C0A08},
                                   {.x = 223, .y = 3, .expected = 0x020201},
                                   {.x = 224, .y = 3, .expected = 0x030302},
                                   {.x = 225, .y = 3, .expected = 0x060504},
                                   {.x = 226, .y = 3, .expected = 0x191511},
                                   {.x = 0, .y = 4, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 4, .expected = 0x504840},
                                   {.x = 2, .y = 4, .expected = 0x655545},
                                   {.x = 10, .y = 4, .expected = 0x615243},
                                   {.x = 140, .y = 4, .expected = 0x27211B},
                                   {.x = 170, .y = 4, .expected = 0x191611},
                                   {.x = 200, .y = 4, .expected = 0x0C0A08},
                                   {.x = 223, .y = 4, .expected = 0x020201},
                                   {.x = 224, .y = 4, .expected = 0x030302},
                                   {.x = 225, .y = 4, .expected = 0x060504},
                                   {.x = 226, .y = 4, .expected = 0x191511},
                                   {.x = 0, .y = 5, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 5, .expected = 0x504840},
                                   {.x = 2, .y = 5, .expected = 0x655545},
                                   {.x = 10, .y = 5, .expected = 0x615243},
                                   {.x = 140, .y = 5, .expected = 0x27211B},
                                   {.x = 170, .y = 5, .expected = 0x191611},
                                   {.x = 200, .y = 5, .expected = 0x0C0A08},
                                   {.x = 223, .y = 5, .expected = 0x020201},
                                   {.x = 224, .y = 5, .expected = 0x030302},
                                   {.x = 225, .y = 5, .expected = 0x060504},
                                   {.x = 226, .y = 5, .expected = 0x191511},
                                   {.x = 0, .y = 6, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 6, .expected = 0x504840},
                                   {.x = 2, .y = 6, .expected = 0x655545},
                                   {.x = 10, .y = 6, .expected = 0x615243},
                                   {.x = 140, .y = 6, .expected = 0x27211B},
                                   {.x = 170, .y = 6, .expected = 0x191611},
                                   {.x = 200, .y = 6, .expected = 0x0C0A08},
                                   {.x = 223, .y = 6, .expected = 0x020201},
                                   {.x = 224, .y = 6, .expected = 0x030302},
                                   {.x = 225, .y = 6, .expected = 0x060504},
                                   {.x = 226, .y = 6, .expected = 0x191511},
                                   {.x = 0, .y = 7, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 7, .expected = 0x504840},
                                   {.x = 2, .y = 7, .expected = 0x655545},
                                   {.x = 10, .y = 7, .expected = 0x615243},
                                   {.x = 140, .y = 7, .expected = 0x27211B},
                                   {.x = 170, .y = 7, .expected = 0x191611},
                                   {.x = 200, .y = 7, .expected = 0x0C0A08},
                                   {.x = 223, .y = 7, .expected = 0x020201},
                                   {.x = 224, .y = 7, .expected = 0x030302},
                                   {.x = 225, .y = 7, .expected = 0x060504},
                                   {.x = 226, .y = 7, .expected = 0x191511},
                                   {.x = 0, .y = 8, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 8, .expected = 0x504840},
                                   {.x = 2, .y = 8, .expected = 0x655545},
                                   {.x = 10, .y = 8, .expected = 0x615243},
                                   {.x = 140, .y = 8, .expected = 0x27211B},
                                   {.x = 170, .y = 8, .expected = 0x191611},
                                   {.x = 200, .y = 8, .expected = 0x0C0A08},
                                   {.x = 223, .y = 8, .expected = 0x020201},
                                   {.x = 224, .y = 8, .expected = 0x030302},
                                   {.x = 225, .y = 8, .expected = 0x060504},
                                   {.x = 226, .y = 8, .expected = 0x191511},
                                   {.x = 0, .y = 9, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 9, .expected = 0x504840},
                                   {.x = 2, .y = 9, .expected = 0x655545},
                                   {.x = 10, .y = 9, .expected = 0x615243},
                                   {.x = 140, .y = 9, .expected = 0x27211B},
                                   {.x = 170, .y = 9, .expected = 0x191611},
                                   {.x = 200, .y = 9, .expected = 0x0C0A08},
                                   {.x = 223, .y = 9, .expected = 0x020201},
                                   {.x = 224, .y = 9, .expected = 0x030302},
                                   {.x = 225, .y = 9, .expected = 0x060504},
                                   {.x = 226, .y = 9, .expected = 0x191511},
                                   {.x = 0, .y = 10, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 10, .expected = 0x504840},
                                   {.x = 2, .y = 10, .expected = 0x655545},
                                   {.x = 10, .y = 10, .expected = 0x615243},
                                   {.x = 140, .y = 10, .expected = 0x27211B},
                                   {.x = 170, .y = 10, .expected = 0x191611},
                                   {.x = 200, .y = 10, .expected = 0x0C0A08},
                                   {.x = 223, .y = 10, .expected = 0x020201},
                                   {.x = 224, .y = 10, .expected = 0x030302},
                                   {.x = 225, .y = 10, .expected = 0x060504},
                                   {.x = 226, .y = 10, .expected = 0x191511},
                                   {.x = 0, .y = 11, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 11, .expected = 0x504840},
                                   {.x = 2, .y = 11, .expected = 0x655545},
                                   {.x = 10, .y = 11, .expected = 0x615243},
                                   {.x = 140, .y = 11, .expected = 0x27211B},
                                   {.x = 170, .y = 11, .expected = 0x191611},
                                   {.x = 200, .y = 11, .expected = 0x0C0A08},
                                   {.x = 223, .y = 11, .expected = 0x020201},
                                   {.x = 224, .y = 11, .expected = 0x030302},
                                   {.x = 225, .y = 11, .expected = 0x060504},
                                   {.x = 226, .y = 11, .expected = 0x191511},
                                   {.x = 0, .y = 12, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 12, .expected = 0x504840},
                                   {.x = 2, .y = 12, .expected = 0x655545},
                                   {.x = 10, .y = 12, .expected = 0x615243},
                                   {.x = 140, .y = 12, .expected = 0x27211B},
                                   {.x = 170, .y = 12, .expected = 0x191611},
                                   {.x = 200, .y = 12, .expected = 0x0C0A08},
                                   {.x = 223, .y = 12, .expected = 0x020201},
                                   {.x = 224, .y = 12, .expected = 0x030302},
                                   {.x = 225, .y = 12, .expected = 0x060504},
                                   {.x = 226, .y = 12, .expected = 0x191511},
                                   {.x = 0, .y = 13, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 13, .expected = 0x504840},
                                   {.x = 2, .y = 13, .expected = 0x655545},
                                   {.x = 10, .y = 13, .expected = 0x615243},
                                   {.x = 140, .y = 13, .expected = 0x27211B},
                                   {.x = 170, .y = 13, .expected = 0x191611},
                                   {.x = 200, .y = 13, .expected = 0x0C0A08},
                                   {.x = 223, .y = 13, .expected = 0x020201},
                                   {.x = 224, .y = 13, .expected = 0x030302},
                                   {.x = 225, .y = 13, .expected = 0x060504},
                                   {.x = 226, .y = 13, .expected = 0x191511},
                                   {.x = 0, .y = 14, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 14, .expected = 0x504840},
                                   {.x = 2, .y = 14, .expected = 0x655545},
                                   {.x = 10, .y = 14, .expected = 0x615243},
                                   {.x = 140, .y = 14, .expected = 0x27211B},
                                   {.x = 170, .y = 14, .expected = 0x191611},
                                   {.x = 200, .y = 14, .expected = 0x0C0A08},
                                   {.x = 223, .y = 14, .expected = 0x020201},
                                   {.x = 224, .y = 14, .expected = 0x030302},
                                   {.x = 225, .y = 14, .expected = 0x060504},
                                   {.x = 226, .y = 14, .expected = 0x191511},
                                   {.x = 0, .y = 15, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 15, .expected = 0x504840},
                                   {.x = 2, .y = 15, .expected = 0x655545},
                                   {.x = 10, .y = 15, .expected = 0x615243},
                                   {.x = 140, .y = 15, .expected = 0x27211B},
                                   {.x = 170, .y = 15, .expected = 0x191611},
                                   {.x = 200, .y = 15, .expected = 0x0C0A08},
                                   {.x = 223, .y = 15, .expected = 0x020201},
                                   {.x = 224, .y = 15, .expected = 0x030302},
                                   {.x = 225, .y = 15, .expected = 0x060504},
                                   {.x = 226, .y = 15, .expected = 0x191511},
                                   {.x = 0, .y = 16, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 16, .expected = 0x504840},
                                   {.x = 2, .y = 16, .expected = 0x655545},
                                   {.x = 10, .y = 16, .expected = 0x615243},
                                   {.x = 140, .y = 16, .expected = 0x27211B},
                                   {.x = 170, .y = 16, .expected = 0x191611},
                                   {.x = 200, .y = 16, .expected = 0x0C0A08},
                                   {.x = 223, .y = 16, .expected = 0x020201},
                                   {.x = 224, .y = 16, .expected = 0x030302},
                                   {.x = 225, .y = 16, .expected = 0x060504},
                                   {.x = 226, .y = 16, .expected = 0x191511},
                                   {.x = 0, .y = 17, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 17, .expected = 0x504840},
                                   {.x = 2, .y = 17, .expected = 0x655545},
                                   {.x = 10, .y = 17, .expected = 0x615243},
                                   {.x = 140, .y = 17, .expected = 0x27211B},
                                   {.x = 170, .y = 17, .expected = 0x191611},
                                   {.x = 200, .y = 17, .expected = 0x0C0A08},
                                   {.x = 223, .y = 17, .expected = 0x020201},
                                   {.x = 224, .y = 17, .expected = 0x030302},
                                   {.x = 225, .y = 17, .expected = 0x060504},
                                   {.x = 226, .y = 17, .expected = 0x191511},
                                   {.x = 0, .y = 18, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 18, .expected = 0x504840},
                                   {.x = 2, .y = 18, .expected = 0x655545},
                                   {.x = 10, .y = 18, .expected = 0x615243},
                                   {.x = 140, .y = 18, .expected = 0x27211B},
                                   {.x = 170, .y = 18, .expected = 0x191611},
                                   {.x = 200, .y = 18, .expected = 0x0C0A08},
                                   {.x = 223, .y = 18, .expected = 0x020201},
                                   {.x = 224, .y = 18, .expected = 0x030302},
                                   {.x = 225, .y = 18, .expected = 0x060504},
                                   {.x = 226, .y = 18, .expected = 0x191511},
                                   {.x = 0, .y = 19, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 19, .expected = 0x504840},
                                   {.x = 2, .y = 19, .expected = 0x655545},
                                   {.x = 10, .y = 19, .expected = 0x615243},
                                   {.x = 140, .y = 19, .expected = 0x27211B},
                                   {.x = 170, .y = 19, .expected = 0x191611},
                                   {.x = 200, .y = 19, .expected = 0x0C0A08},
                                   {.x = 223, .y = 19, .expected = 0x020201},
                                   {.x = 224, .y = 19, .expected = 0x030302},
                                   {.x = 225, .y = 19, .expected = 0x060504},
                                   {.x = 226, .y = 19, .expected = 0x191511},
                                   {.x = 0, .y = 20, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 20, .expected = 0x645444},
                                   {.x = 2, .y = 20, .expected = 0x645444},
                                   {.x = 10, .y = 20, .expected = 0x605142},
                                   {.x = 140, .y = 20, .expected = 0x26201A},
                                   {.x = 170, .y = 20, .expected = 0x181510},
                                   {.x = 200, .y = 20, .expected = 0x0B0907},
                                   {.x = 223, .y = 20, .expected = 0x010100},
                                   {.x = 224, .y = 20, .expected = 0x030302},
                                   {.x = 225, .y = 20, .expected = 0x060504},
                                   {.x = 226, .y = 20, .expected = 0x191511},
                                   {.x = 0, .y = 21, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 21, .expected = 0x605243},
                                   {.x = 2, .y = 21, .expected = 0x5B4C3E},
                                   {.x = 10, .y = 21, .expected = 0x574A3C},
                                   {.x = 140, .y = 21, .expected = 0x251F19},
                                   {.x = 170, .y = 21, .expected = 0x181510},
                                   {.x = 200, .y = 21, .expected = 0x0D0B09},
                                   {.x = 223, .y = 21, .expected = 0x030201},
                                   {.x = 224, .y = 21, .expected = 0x030302},
                                   {.x = 225, .y = 21, .expected = 0x060504},
                                   {.x = 226, .y = 21, .expected = 0x191511},
                                   {.x = 0, .y = 22, .expected = 0x3D3D3D},
                                   {.x = 1, .y = 22, .expected = 0x5C4F43},
                                   {.x = 2, .y = 22, .expected = 0x514437},
                                   {.x = 10, .y = 22, .expected = 0x4E4236},
                                   {.x = 140, .y = 22, .expected = 0x231D18},
                                   {.x = 170, .y = 22, .expected = 0x181510},
                                   {.x = 200, .y = 22, .expected = 0x0F0C0A},
                                   {.x = 223, .y = 22, .expected = 0x070604},
                                   {.x = 224, .y = 22, .expected = 0x030302},
                                   {.x = 225, .y = 22, .expected = 0x060504},
                                   {.x = 226, .y = 22, .expected = 0x191511},
                                   {.x = 0, .y = 23, .expected = 0x3D3D3D},
                                   {.x = 2, .y = 23, .expected = 0x191511},
                                   {.x = 10, .y = 23, .expected = 0x191511},
                                   {.x = 140, .y = 23, .expected = 0x191511},
                                   {.x = 170, .y = 23, .expected = 0x191511},
                                   {.x = 200, .y = 23, .expected = 0x191511},
                                   {.x = 223, .y = 23, .expected = 0x191511},
                                   {.x = 224, .y = 23, .expected = 0x191511},
                                   {.x = 225, .y = 23, .expected = 0x0C0A08},
                                   {.x = 226, .y = 23, .expected = 0x191511}};

TEST(AfterstepLookTest, DrawsMenusAsMeasured) {
  // What is tested: the background of a menu as large as one item of the
  //   original, and a chosen item of this size, against its pixels.
  // Success criteria: the measured colors: blue, lighter to the right, and
  //   brown that gets black to the right, both with a bright edge above and at
  //   the left and a dark one on the other sides.
  // Why it matters: AfterStep is known by its menus, and buttons, drop-downs
  //   and column titles are made of the same surface.
  const test::Image menu =
      drawn(227, 24,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_background(context, rect, {}, {});
              EXPECT_EQ(rect, (gfx::Rect{0, 0, 227, 24}));
            });
  const test::Image chosen =
      drawn(227, 24,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_item_background(context, rect, {},
                                             ControlState::activated);
            });
  constexpr int dithered = 6;
  for (const Dot& dot : item_dots) {
    EXPECT_TRUE(is_near(menu.at(dot.x, dot.y), rgb(dot.expected), dithered))
        << dot.x << ", " << dot.y;
  }
  for (const Dot& dot : chosen_dots) {
    EXPECT_TRUE(is_near(chosen.at(dot.x, dot.y), rgb(dot.expected), dithered))
        << "chosen, " << dot.x << ", " << dot.y;
  }
}

TEST(AfterstepLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; the marks of an
  //   item at rest, chosen and disabled, and the sign of a submenu; the room
  //   for a shadow; the color of an open title's text; the margins of an item.
  // Success criteria: the open title is brown; the mark is a square of 8 x 8 in
  //   the color of the label; the sign has the measured pixels, two white dots
  //   with a black edge; no shadow; three pixels above and below the text.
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
  EXPECT_EQ(picture(bar, {1, 10, 9, 11}), "oo??bbbb\n");
  EXPECT_EQ(picture(bar, {38, 22, 40, 25}), "oo\noo\n##\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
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
  EXPECT_EQ(count(pattern(menu, {0, 8, 18, 24}, bright)), 64);
  EXPECT_EQ(count(pattern(menu, {0, 32, 18, 48}, active_text)), 64);
  EXPECT_EQ(count(pattern(menu, {0, 48, 18, 64}, night)), 64);
  EXPECT_EQ(picture(menu, {90, 14, 100, 18}),
            "oooooooooo\n"
            "o##Wo##Woo\n"
            "o#WWo#WWoo\n"
            "oooooooooo\n");
  const auto look = aftersteplook::create_afterstep_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(
        look->menu_bar_item_text_color(aftersteplook::afterstep_palette(dark)),
        color(0xF5F8FA));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
  const look::Insets margins =
      look->menu_item_margins(text::TextSystem::get_default());
  EXPECT_EQ(margins.top, 3);
  EXPECT_EQ(margins.bottom, 3);
}

TEST(AfterstepLookTest, DropDownsHaveAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 110 x 24 at rest,
  //   under the mouse, pressed, with the focus and disabled; a button of the
  //   same size with a menu, at rest and on.
  // Success criteria: a button with an arrow behind a line, the same under the
  //   mouse, dark when disabled; pressed only the part with the arrow is brown,
  //   as with the other looks; the line of the focus where NewGUI leaves it
  //   visible; a button that is on has a white arrow.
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
  EXPECT_EQ(picture(rest, {90, 0, 110, 16}),
            "####################\n"
            "ooooooooooooooooooo#\n"
            "ooooooooooooooooooo#\n"
            "oo#oooooooooooooooo#\n"
            "oo#oooooooooooooooo#\n"
            "oo#oooooooooooooooo#\n"
            "oo#oooooooooooooooo#\n"
            "oo#oooooooooooooooo#\n"
            "oo#oooooooooooooooo#\n"
            "oo#oooTTTTTTTTToooo#\n"
            "oo#ooooTTTTTTTooooo#\n"
            "oo#oooooTTTTToooooo#\n"
            "oo#ooooooTTTooooooo#\n"
            "oo#oooooooToooooooo#\n"
            "oo#oooooooooooooooo#\n"
            "oo#oooooooooooooooo#\n");
  EXPECT_EQ(picture(rest, {0, 21, 4, 24}), "#ooo\n#ooo\n####\n");
  EXPECT_EQ(picture(field(ControlState::hover), whole), picture(rest, whole));
  const test::Image pressed = field(ControlState::clicked);
  EXPECT_EQ(picture(pressed, {88, 4, 98, 5}), "oooo#bbbbb\n");
  EXPECT_EQ(picture(pressed, {0, 0, 80, 24}), picture(rest, {0, 0, 80, 24}));
  EXPECT_EQ(picture(field(ControlState::focused), {0, 0, 4, 4}),
            "####\n#TTT\n#Too\n#Too\n");
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {93, 4, 107, 20}, bright)), 0);
  EXPECT_EQ(count(pattern(disabled, {93, 4, 107, 20}, night)), 25);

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
  EXPECT_EQ(count(pattern(with_menu({}), {94, 4, 106, 20}, bright)), 25);
  EXPECT_EQ(count(pattern(with_menu(ControlState::activated), {94, 4, 106, 20},
                          active_text)),
            25);
}

TEST(AfterstepLookTest, ArrowsCanBeReadOnWhatTheyStandOn) {
  // What is tested: the arrow an application draws on a button and on a window,
  //   at rest and disabled, and that of a color well.
  // Success criteria: on a button light, dark when disabled; on the window
  //   black, gray when disabled.
  // Why it matters: buttons are dark in light windows; a black arrow could
  //   hardly be seen on them.
  struct Case {
    ColorRole below = ColorRole::panel_background;
    ControlStateFlags flags;
    Rgba8 expected{};
  };
  for (const Case& check : {Case{.below = ColorRole::control_background,
                                 .flags = {},
                                 .expected = bright},
                            Case{.below = ColorRole::control_background,
                                 .flags = ControlState::disabled,
                                 .expected = night},
                            Case{.below = ColorRole::panel_background,
                                 .flags = {},
                                 .expected = black},
                            Case{.below = ColorRole::panel_background,
                                 .flags = ControlState::disabled,
                                 .expected = gray}}) {
    const test::Image image = drawn(
        13, 13,
        [&check](const look::ControlLook& look, look::DrawContext& context,
                 gfx::Rect& rect) {
          look.draw_arrow_shape(context, rect, context.palette.get(check.below),
                                look::ArrowDirection::down, check.flags, 1);
        });
    EXPECT_TRUE(is_near(image.at(6, 6), check.expected));
  }
  // a color well, of which the last 24 pixels are a button with an arrow
  const test::Image well = drawn(
      60, 24,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        look.draw_color_well(
            context, rect, context.palette.get(ColorRole::panel_background),
            color(0xE08010), look::ColorWellStyle::expanded, {});
      });
  EXPECT_GT(count(pattern(well, {38, 2, 58, 22}, bright)), 10);
  EXPECT_EQ(count(pattern(well, {42, 6, 54, 18}, black)), 0);
}

TEST(AfterstepLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; a button each, brown while held; the arrow is
  //   dark when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(aftersteplook::create_afterstep_look()->has_stepper());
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
  EXPECT_EQ(picture(button_of({}, up), whole),
            "#############\n"
            "#ooooooooooo#\n"
            "#ooooooooooo#\n"
            "#oooooTooooo#\n"
            "#ooooTTToooo#\n"
            "#oooTTTTTooo#\n"
            "#ooTTTTTTToo#\n"
            "#oTTTTTTTTTo#\n"
            "#ooooooooooo#\n"
            "#ooooooooooo#\n"
            "#############\n");
  EXPECT_EQ(picture(button_of(ControlState::activated, down), whole),
            "#############\n"
            "#bbbbbbbbbbb#\n"
            "#bbbbbbbbbbb#\n"
            "#bAAAAAAAAAb#\n"
            "#bbAAAAAAAbb#\n"
            "#bbbAAAAAbbb#\n"
            "#bbbbAAAbbbb#\n"
            "#bbbbbAbbbbb#\n"
            "#bbbbbbbbbbb#\n"
            "#bbbbbbbbbbb#\n"
            "#############\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), whole),
            picture(button_of({}, up), whole));
  const test::Image disabled = button_of(ControlState::disabled, down);
  EXPECT_EQ(count(pattern(disabled, {2, 2, 11, 9}, night)), 25);
}

TEST(AfterstepLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a white box in a black line; with the focus a brown line
  //   inside that, a red one when invalid; the background named is the one
  //   drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = aftersteplook::create_afterstep_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string corner;
  };
  const std::string rest = "####\n#WWW\n#WWW\n#WWW\n";
  const look::Palette light = aftersteplook::afterstep_palette(false);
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
    const look::Palette palette = aftersteplook::afterstep_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(AfterstepLookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a gray line around a group, with room within; a black one
  //   around a list, which is brown when it has the focus.
  // Why it matters: NewGUI marks the chosen row alike with and without the
  //   focus; without the brown one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_EQ(picture(group, {0, 0, 3, 3}), "ddd\ndpp\ndpp\n");
  EXPECT_EQ(picture(group, {57, 37, 60, 40}), "ppd\nppd\nddd\n");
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
  EXPECT_EQ(picture(list({}), {0, 0, 3, 3}), "###\n#pp\n#pp\n");
  EXPECT_EQ(picture(list(ControlState::focused), {57, 37, 60, 40}),
            "ppb\nppb\nbbb\n");
}

TEST(AfterstepLookTest, SplittersLookLikeTheBarBelowAWindow) {
  // What is tested: the splitter of a split view beside each other, 6 x 60,
  //   and of one above each other, 60 x 6.
  // Success criteria: the violet of the bar below a window without the focus,
  //   with its bright edge, between two black lines; beside each other the
  //   lines are at the left and the right.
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
  EXPECT_EQ(picture(level, {30, 0, 31, 6}), "#\nv\nv\nv\nv\n#\n");
  EXPECT_TRUE(is_near(level.at(30, 1), rgb(0x6E6D7A)));
  EXPECT_TRUE(is_near(level.at(30, 4), rgb(0x2E2D33)));
  EXPECT_EQ(picture(splitter(6, 60), {0, 0, 6, 1}), "#vvvv#\n");
  EXPECT_EQ(picture(splitter(6, 60), {0, 59, 6, 60}), "#vvvv#\n");
}

TEST(AfterstepLookTest, WritesAllLabelsPlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain; the titles have the color of the text on
  //   buttons; the look wants the desktop's font.
  // Why it matters: AfterStep uses other fonts for menus and title bars, but
  //   NewGUI's applications have one, and a title in the color of the window's
  //   text could not be read on blue.
  const auto look = aftersteplook::create_afterstep_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    const look::Palette palette = aftersteplook::afterstep_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::control_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(AfterstepLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: the brown of a chosen item of a menu, which gets black to
  //   the right, from edge to edge with white text; the mouse marks nothing;
  //   column titles are blue surfaces with a black line at the right and below,
  //   lighter at the left while held; the arrows are those of AfterStep's title
  //   bars.
  // Why it matters: the selection is what the next command acts on.
  const auto look = aftersteplook::create_afterstep_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = aftersteplook::afterstep_palette(dark);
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
      EXPECT_TRUE(is_near(row(selected).at(0, 0), brown));
      EXPECT_TRUE(is_near(row(selected).at(99, 20), black));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0xF5F8FA));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xE6E6E6 : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x171C21 : 0xFFFFFF));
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
    EXPECT_GT(title(flags).at(70, 9).g, title(flags).at(5, 9).g + 40);
  }
  const test::Image held = title(ControlState::clicked);
  EXPECT_LT(held.at(70, 9).g, held.at(5, 9).g - 40);
  const auto latch = [](bool open) {
    return drawn(11, 11,
                 [open](const look::ControlLook& given,
                        look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_list_latch(context, rect, {}, open, {},
                                         look::ListKind::outline);
                 });
  };
  EXPECT_EQ(pattern(latch(true), {1, 3, 10, 8}, black),
            "#########\n"
            ".#######.\n"
            "..#####..\n"
            "...###...\n"
            "....#....\n");
  EXPECT_EQ(pattern(latch(false), {3, 1, 8, 10}, black),
            "#....\n"
            "##...\n"
            "###..\n"
            "####.\n"
            "#####\n"
            "####.\n"
            "###..\n"
            "##...\n"
            "#....\n");
}

TEST(AfterstepLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons and
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   14 and 36 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = aftersteplook::create_afterstep_look();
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
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(14 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(36 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 1);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(AfterstepLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = aftersteplook::create_afterstep_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = aftersteplook::afterstep_palette(false);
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
