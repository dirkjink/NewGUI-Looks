// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libsawfishlook/sawfish_look.hpp>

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
  const look::Palette palette = sawfishlook::sawfish_palette(dark);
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
  draw(*sawfishlook::create_sawfish_look(), context, rect);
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

// The colors measured with Sawfish in Debian 3.1, and those of windows
// (docs/sawfish-look.md, "Colors").
constexpr Rgba8 paper = rgb(0xDADADA);
constexpr Rgba8 line = rgb(0x333333);
constexpr Rgba8 gray = rgb(0x707070);
constexpr Rgba8 rule = rgb(0x9D9D9D);
constexpr Rgba8 blue = rgb(0x4E71AD);
constexpr Rgba8 pale = rgb(0xD9D9D9);
constexpr Rgba8 yellow = rgb(0xDCBE40);
constexpr Rgba8 pit = rgb(0x4A4A4A);

// The name of a color: 'T' for black and 'W' for white, '#' for lines, 'Y' for
// the yellow signs and 'D' for what they are on; 'o' for silver, which is also
// the color of windows, 'v' for the darker gray and 'b' for blue, whatever
// pixel of a surface it is; '?' for any other color.
char name_of(const Rgba8& there) {
  constexpr std::array<std::pair<char, Rgba8>, 5> names{
      {{'T', black}, {'W', white}, {'#', line}, {'Y', yellow}, {'D', pit}}};
  const auto* const name =
      std::ranges::find_if(names, [&there](const auto& each) {
        return static_cast<bool>(is_near(there, each.second));
      });
  if (name != names.end()) {
    return name->first;
  }
  constexpr int colored = 40;
  constexpr int silver = 0x9B;
  constexpr int darkest = 0x60;
  if (there.b > there.r + colored) {
    return 'b';
  }
  if (there.r != there.g || there.g != there.b || there.r < darkest) {
    return '?';
  }
  return there.r < silver ? 'v' : 'o';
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

TEST(SawfishLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_sawfish_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "sawfish", the name
  //   "Sawfish" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(sawfishlook::register_sawfish_look(registry).has_value());
  const auto again = sawfishlook::register_sawfish_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(sawfishlook::sawfish_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "sawfish");
  EXPECT_EQ(info.display_name, "Sawfish");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(SawfishLookTest, HasItsMeasuredColors) {
  // What is tested: sawfish_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors in the light variant; in both, text
  //   can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows a look by.
  using enum ColorRole;
  const look::Palette light = sawfishlook::sawfish_palette(false);
  struct Role {
    ColorRole role = ColorRole::panel_background;
    Rgba8 expected{};
  };
  for (const Role& check :
       {Role{.role = panel_background, .expected = paper},
        Role{.role = menu_background, .expected = rgb(0xEAEAEA)},
        Role{.role = menu_item_text, .expected = black},
        Role{.role = panel_text, .expected = black},
        Role{.role = list_background, .expected = white},
        Role{.role = document_background, .expected = white},
        Role{.role = list_selected_background, .expected = blue},
        Role{.role = list_selected_item_text, .expected = white},
        Role{.role = menu_selected_background, .expected = blue},
        Role{.role = menu_selected_item_text, .expected = white},
        Role{.role = window_tab, .expected = blue},
        Role{.role = window_text, .expected = white},
        Role{.role = window_inactive_text, .expected = pale},
        Role{.role = window_border, .expected = line},
        Role{.role = status_bar, .expected = blue},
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
    const look::Palette palette = sawfishlook::sawfish_palette(dark);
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
                0.3F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }
    const auto supplied =
        sawfishlook::create_sawfish_look()->colors(dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(SawfishLookTest, FollowsTheAccent) {
  // What is tested: sawfish_palette() with a green, a yellow and an invalid
  //   accent.
  // Success criteria: what is chosen and progress bars have the accent, title
  //   bars have the accent, windows, menus and buttons keep their colors; text
  //   on yellow is black; the invalid color (a NaN) gives the look's own.
  // Why it matters: white on yellow cannot be read, and a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x4E9A06);
  const look::Palette palette = sawfishlook::sawfish_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::list_selected_background,
        ColorRole::menu_selected_background, ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::window_tab), accent);
  EXPECT_EQ(palette.get(ColorRole::panel_background), color(0xDADADA));
  EXPECT_EQ(palette.get(ColorRole::menu_background), color(0xEAEAEA));
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  EXPECT_EQ(sawfishlook::sawfish_palette(false, color(0xFFE000))
                .get(ColorRole::window_text),
            color(0x000000));
  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  const look::Palette own = sawfishlook::sawfish_palette(false, broken);
  EXPECT_EQ(own.get(ColorRole::window_tab), color(0x4E71AD));
  EXPECT_EQ(own.get(ColorRole::status_bar), color(0x4E71AD));
}

TEST(SawfishLookTest, DrawsButtonsOfSilver) {
  // What is tested: the upper left and the lower right corner of a button of
  //   80 x 24 in every state, and pixels of its surface and its edges.
  // Success criteria: a line around the silver of a title bar, with its light
  //   line above and at the left, the same under the mouse and disabled;
  //   pressed it gets lighter downwards; on it is the blue behind the title of
  //   the active window, gray when disabled; a second line in the default
  //   button.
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
        Case{.name = "on", .flags = ControlState::activated, .surface = 'b'}}) {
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

  // the rows of the title bar, whose surface is 15 high: its first, its second
  // color and its last one, and the light line
  const test::Image rest = button({});
  EXPECT_TRUE(is_near(rest.at(40, 1), rgb(0xF4F4F4)));
  EXPECT_TRUE(is_near(rest.at(1, 12), rgb(0xF4F4F4)));
  EXPECT_TRUE(is_near(rest.at(40, 2), rgb(0xEAEAEA)));
  EXPECT_TRUE(is_near(rest.at(40, 22), rgb(0x9D9D9D)));
  EXPECT_LT(rest.at(40, 15).r, rest.at(40, 6).r - 20);
  const test::Image on = button(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(40, 1), rgb(0x94ABD7)));
  EXPECT_TRUE(is_near(on.at(40, 2), rgb(0x6382C6)));
  EXPECT_TRUE(is_near(on.at(40, 22), rgb(0x376094)));
  const test::Image off = button(ControlStateFlags(ControlState::activated) |
                                 ControlState::disabled);
  EXPECT_TRUE(is_near(off.at(40, 2), rgb(0x949494)));
  EXPECT_TRUE(is_near(off.at(40, 22), rgb(0x6B6B6B)));
  // pressed, both the other way round
  const test::Image pressed = button(ControlState::clicked);
  EXPECT_TRUE(is_near(pressed.at(40, 2), rgb(0x9D9D9D)));
  EXPECT_TRUE(is_near(pressed.at(40, 22), rgb(0xEAEAEA)));
  EXPECT_LT(pressed.at(40, 1).r, pressed.at(40, 2).r);
  const test::Image both = button(ControlStateFlags(ControlState::activated) |
                                  ControlState::clicked);
  EXPECT_TRUE(is_near(both.at(40, 2), rgb(0x376094)));
  EXPECT_TRUE(is_near(both.at(40, 22), rgb(0x6382C6)));
}

TEST(SawfishLookTest, LinesTheFocus) {
  // What is tested: the upper left corner of a button with the focus, at rest,
  //   on and pressed, of one in dark windows and of a disabled one.
  // Success criteria: a line inside the other one, blue on silver and white on
  //   blue; lighter in dark windows; none when disabled.
  // Why it matters: whoever works with the keyboard sees only by it which
  //   button the space bar presses.
  const ControlStateFlags focused = ControlState::focused;
  const gfx::Rect corner{0, 0, 4, 4};
  EXPECT_EQ(picture(button(focused), corner), "####\n#bbb\n#boo\n#boo\n");
  EXPECT_TRUE(is_near(button(focused).at(40, 1), blue));
  EXPECT_EQ(picture(button(focused | ControlState::clicked), {0, 0, 4, 2}),
            "####\n#bbb\n");
  EXPECT_TRUE(is_near(button(focused, true).at(40, 1), rgb(0x94ABD7)));
  EXPECT_EQ(picture(button(focused | ControlState::activated), corner),
            "####\n#WWW\n#Wbb\n#Wbb\n");
  EXPECT_EQ(picture(button(focused | ControlState::disabled), corner),
            "####\n#ooo\n#ooo\n#ooo\n");
}

TEST(SawfishLookTest, FlatButtonsRiseUnderTheMouse) {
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
            "###\n#vv\n#vo\n");
  EXPECT_EQ(picture(button(flat | ControlState::activated), {0, 0, 3, 3}),
            "###\n#bb\n#bb\n");
}

TEST(SawfishLookTest, WritesLabelsInTheColorOfTheState) {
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
    const look::Palette palette = sawfishlook::sawfish_palette(false);
    const gfx::Rect area{0, 0, 80, 32};
    gfx::Canvas canvas(area);
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text,
                              .scale = 1};
    const gfx::Color given = palette.get(ColorRole::control_text);
    sawfishlook::create_sawfish_look()->draw_label(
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

TEST(SawfishLookTest, MarksWhatIsChecked) {
  // What is tested: a check box and a radio button of 14 x 14 off, on, under
  //   the mouse, pressed and disabled, and a check box in between; and in dark
  //   windows.
  // Success criteria: a white field in a line; on it is dark with a yellow
  // cross,
  //   as the button that closes a window, a radio button with a yellow dot; in
  //   between a bar; the mouse changes nothing, pressed the field is grayer;
  //   disabled the mark is gray on the window's color.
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
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDYYYDDYYYDD#\n"
            "#DDYYYDDYYYDD#\n"
            "#DDYYYYYYYYDD#\n"
            "#DDDDYYYYDDDD#\n"
            "#DDDDYYYYDDDD#\n"
            "#DDYYYYYYYYDD#\n"
            "#DDYYYDDYYYDD#\n"
            "#DDYYYDDYYYDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "##############\n");
  EXPECT_EQ(picture(mark(false, ControlState::partially_activated), whole),
            "##############\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDYYYYYYYYDD#\n"
            "#DDYYYYYYYYDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "#DDDDDDDDDDDD#\n"
            "##############\n");
  EXPECT_EQ(picture(mark(true, {}), whole),
            "oooo######oooo\n"
            "oo##WWWWWW##oo\n"
            "o#WWWWWWWWWW#o\n"
            "o#WWWWWWWWWW#o\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "#WWWWWWWWWWWW#\n"
            "o#WWWWWWWWWW#o\n"
            "o#WWWWWWWWWW#o\n"
            "oo##WWWWWW##oo\n"
            "oooo######oooo\n");
  EXPECT_EQ(picture(mark(true, on), whole),
            "oooo######oooo\n"
            "oo##DDDDDD##oo\n"
            "o#DDDDDDDDDD#o\n"
            "o#DDDDDDDDDD#o\n"
            "#DDDDYYYYDDDD#\n"
            "#DDDYYYYYYDDD#\n"
            "#DDDYYYYYYDDD#\n"
            "#DDDYYYYYYDDD#\n"
            "#DDDYYYYYYDDD#\n"
            "#DDDDYYYYDDDD#\n"
            "o#DDDDDDDDDD#o\n"
            "o#DDDDDDDDDD#o\n"
            "oo##DDDDDD##oo\n"
            "oooo######oooo\n");
  for (const bool radio : {false, true}) {
    EXPECT_TRUE(is_near(mark(radio, on).at(7, 7), yellow));
    EXPECT_EQ(picture(mark(radio, ControlState::hover), whole),
              picture(mark(radio, {}), whole));
    EXPECT_TRUE(
        is_near(mark(radio, ControlState::clicked).at(7, 7), rgb(0xD3D3D3)));
    EXPECT_TRUE(is_near(mark(radio, on | disabled).at(7, 7), gray));
    EXPECT_TRUE(is_near(mark(radio, disabled).at(7, 7), paper));
    EXPECT_TRUE(is_near(mark(radio, on, true).at(7, 7), yellow));
    EXPECT_TRUE(is_near(mark(radio, {}, true).at(7, 7), rgb(0x1C1C1C)));
  }
}

TEST(SawfishLookTest, MarksTheFocusOfCheckBoxes) {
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

TEST(SawfishLookTest, DrawsTheIconOfAToolButton) {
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

TEST(SawfishLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 36 x 16, off, on, and on but disabled.
  // Success criteria: off, a silver handle is in the left half and the rest is
  //   gray; on, it is in the right half and the rest is blue; gray when
  //   disabled.
  // Why it matters: NewGUI has this control and Sawfish has not; it must be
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

TEST(SawfishLookTest, FillsProgressBarsInTheAccent) {
  // What is tested: a progress bar of 140 x 14 filled up to 56 in the palette's
  //   color and in a color of the application, one that has not begun and one
  //   that is done.
  // Success criteria: a white field in a line, filled with the blue surface of
  // a
  //   title up to a line; the application's color takes the place of the blue
  //   and gets darker downwards too.
  // Why it matters: a bar's only message is where the color ends.
  const auto progress = [](float position, std::uint32_t bar) {
    return drawn(140, 14,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(bar),
                                        position);
                 });
  };
  const test::Image image = progress(56, 0x4E71AD);
  EXPECT_EQ(picture(image, {0, 0, 4, 3}), "####\n#bbb\n#bbb\n");
  EXPECT_EQ(picture(image, {52, 11, 62, 14}),
            "bbbb#WWWWW\nbbbb#WWWWW\n##########\n");
  EXPECT_GT(image.at(30, 2).g, image.at(30, 12).g + 25);
  const test::Image green = progress(56, 0x4E9A06);
  EXPECT_GT(green.at(30, 2).g, green.at(30, 12).g + 25);
  EXPECT_GT(green.at(30, 7).g, green.at(30, 7).r + 40);
  EXPECT_EQ(count(pattern(progress(0, 0x4E71AD), {1, 1, 139, 13}, white)),
            138 * 12);
  EXPECT_EQ(picture(progress(139, 0x4E71AD), {136, 6, 140, 7}), "bbb#\n");
}

TEST(SawfishLookTest, DrawsSliders) {
  // What is tested: a slider's bar that NewGUI makes 7 thick in a view of
  //   100 x 30, with one color and with two at 40 percent, in both directions;
  //   the size of the thumb, and the thumb at rest, under the mouse, held, with
  //   the focus and disabled, in both directions.
  // Success criteria: a groove of 6 whatever NewGUI gives, gray as behind the
  //   title of a window without the focus, filled up to the thumb if the
  //   application gives a second color, from below when upright; a silver thumb
  //   of 11 x 18 at a font of 12, lit from below while held.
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
            "####\n#ooo\n#ovv\n#ovv\n#ovv\n####\n");
  // its light line and its last color, as measured
  EXPECT_TRUE(is_near(one.at(50, 13), rgb(0xB6B6B6)));
  EXPECT_TRUE(is_near(one.at(50, 16), rgb(0x6B6B6B)));
  const auto is_green = [](const Rgba8& there) {
    return there.g > 0xD0 && there.r < 0x60 && there.b < 0x60;
  };
  EXPECT_TRUE(is_green(slider(across, true).at(20, 14)));
  EXPECT_FALSE(is_green(slider(across, true).at(60, 14)));
  EXPECT_TRUE(is_green(slider(upright, true).at(14, 62)));
  EXPECT_FALSE(is_green(slider(upright, true).at(14, 40)));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto look = sawfishlook::create_sawfish_look();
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
            "###\n#vv\n#vo\n");
  EXPECT_EQ(picture(thumb(ControlState::focused, across), corner),
            "###\n#bb\n#bo\n");
}

TEST(SawfishLookTest, TabsStandInARow) {
  // What is tested: the first and the second tab of 60 x 22 above their page
  //   and of 40 x 40 at the other sides, chosen, with the focus and not chosen,
  //   in the bar the look draws.
  // Success criteria: surfaces in lines, blue when chosen and silver otherwise,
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
  const gfx::Rect upper{0, 0, 3, 3};
  const gfx::Rect lower{57, 19, 60, 22};
  const auto above = look::Border::top;
  EXPECT_EQ(picture(tab(above, true, 0), upper), "###\n#bb\n#bb\n");
  EXPECT_EQ(picture(tab(above, true, 0), lower), "bb#\nbb#\n###\n");
  EXPECT_EQ(picture(tab(above, true, 0, ControlState::focused), upper),
            "###\n#WW\n#Wb\n");
  // the lines on both sides and silver between them
  for (const std::int32_t index : {0, 1}) {
    const test::Image other = tab(above, false, index);
    EXPECT_EQ(pattern(other, upper, line), "###\n#..\n#..\n");
    EXPECT_EQ(pattern(other, lower, line), "..#\n..#\n###\n");
    EXPECT_TRUE(is_near(other.at(30, 2), rgb(0xEAEAEA)));
    EXPECT_TRUE(is_near(other.at(30, 20), rgb(0x9D9D9D)));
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

TEST(SawfishLookTest, FramesThePageOfTabs) {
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

TEST(SawfishLookTest, DrawsTheScrollBar) {
  // What is tested: a scroll bar of 100 x 16 and one of 16 x 100 at rest, under
  //   the mouse, held and with nothing to scroll, with its buttons at rest,
  //   pressed and disabled.
  // Success criteria: a gray lane in a line, a silver handle between two lines
  //   and silver buttons with black arrows, all darker towards their lower or
  //   right side; the mouse changes nothing; a pressed button is lit from
  //   there; with nothing to scroll there are neither buttons nor a handle.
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
  EXPECT_TRUE(is_near(level.at(20, 1), rgb(0x949494)));
  EXPECT_TRUE(is_near(level.at(20, 14), rgb(0x6B6B6B)));
  EXPECT_EQ(pattern(level, {5, 3, 10, 12}, black),
            "....#\n"
            "...##\n"
            "..###\n"
            ".####\n"
            "#####\n"
            ".####\n"
            "..###\n"
            "...##\n"
            "....#\n");
  EXPECT_EQ(pattern(level, {90, 3, 95, 12}, black),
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
  EXPECT_TRUE(is_near(pressed.at(3, 2), rgb(0x9D9D9D)));
  EXPECT_TRUE(is_near(pressed.at(3, 14), rgb(0xEAEAEA)));
  EXPECT_EQ(count(pattern(pressed, {1, 1, 15, 15}, black)), 25);
  EXPECT_TRUE(sawfishlook::create_sawfish_look()->has_scroll_bar_arrows());
}

TEST(SawfishLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 25 with an open title; the marks of an
  //   item at rest, chosen and disabled, and the sign of a submenu; the room
  //   for a shadow; the color of an open title's text; the margins of an item.
  // Success criteria: the bar is silver with a line below, the open title and
  // the
  //   chosen item have the blue behind a title; the mark is a cross of 8 x 8 in
  //   the color of the label; an arrow leads to a submenu; no shadow; three
  //   pixels above and below the text.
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
  EXPECT_EQ(picture(bar, {1, 10, 9, 11}), "oobbbbbb\n");
  EXPECT_EQ(picture(bar, {38, 22, 40, 25}), "oo\noo\n##\n");

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      106, 96,
      [=](const look::ControlLook& look, look::DrawContext& context,
          gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect chosen{0, 32, 106, 48};
        look.draw_menu_item_background(context, chosen, {},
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
  EXPECT_TRUE(is_near(menu.at(50, 4), rgb(0xEAEAEA)));
  EXPECT_TRUE(is_near(menu.at(50, 32), rgb(0x94ABD7)));
  EXPECT_TRUE(is_near(menu.at(50, 33), rgb(0x6382C6)));
  EXPECT_TRUE(is_near(menu.at(50, 47), rgb(0x376094)));
  const std::string cross = pattern(menu, {5, 12, 13, 20}, black);
  EXPECT_GT(count(cross), 40);
  EXPECT_EQ(pattern(menu, {5, 36, 13, 44}, white), cross);
  EXPECT_EQ(pattern(menu, {5, 52, 13, 60}, gray), cross);
  EXPECT_EQ(count(pattern(menu, {90, 8, 100, 24}, black)), 25);
  const auto look = sawfishlook::create_sawfish_look();
  for (const bool dark : {false, true}) {
    EXPECT_EQ(
        look->menu_bar_item_text_color(sawfishlook::sawfish_palette(dark)),
        color(0xFFFFFF));
  }
  EXPECT_EQ(look->menu_shadow_insets(), look::Insets{});
  const look::Insets margins =
      look->menu_item_margins(text::TextSystem::get_default());
  EXPECT_EQ(margins.top, 3);
  EXPECT_EQ(margins.bottom, 3);
}

TEST(SawfishLookTest, DropDownsHaveAnArrow) {
  // What is tested: a drop-down of widgets::MenuField of 110 x 24 at rest,
  //   under the mouse, pressed, with the focus and disabled; a button of the
  //   same size with a menu, at rest and on.
  // Success criteria: a button with an arrow behind a line, the same under the
  //   mouse, gray when disabled; pressed only the part with the arrow is
  //   lit from below, as with the other looks; the line of the focus where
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
  EXPECT_GT(pressed.at(100, 20).r, pressed.at(100, 4).r + 40);
  EXPECT_LT(pressed.at(80, 20).r, pressed.at(80, 4).r - 40);
  EXPECT_EQ(picture(pressed, {0, 0, 80, 24}), picture(rest, {0, 0, 80, 24}));
  EXPECT_EQ(picture(field(ControlState::focused), {0, 0, 4, 4}),
            "####\n#bbb\n#boo\n#boo\n");
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(pattern(disabled, {93, 4, 107, 20}, black)), 0);
  EXPECT_EQ(count(pattern(disabled, {93, 4, 107, 20}, gray)), 25);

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
  EXPECT_EQ(count(pattern(with_menu({}), {94, 4, 106, 20}, black)), 25);
  EXPECT_EQ(count(pattern(with_menu(ControlState::activated), {94, 4, 106, 20},
                          white)),
            25);
}

TEST(SawfishLookTest, SpinnersHaveAButtonAboveTheOther) {
  // What is tested: whether the look has a stepper; both buttons at rest, under
  //   the mouse, held as NewGUI's spinner says it (activated) and disabled.
  // Success criteria: it has; a button each, lit from below while held; the
  // arrow is
  //   gray when disabled.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  EXPECT_TRUE(sawfishlook::create_sawfish_look()->has_stepper());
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
  const test::Image held = button_of(ControlState::activated, down);
  EXPECT_LT(held.at(1, 2).r, held.at(2, 9).r - 40);
  EXPECT_EQ(pattern(held, {2, 3, 11, 8}, black),
            "#########\n"
            ".#######.\n"
            "..#####..\n"
            "...###...\n"
            "....#....\n");
  EXPECT_EQ(picture(button_of(ControlState::hover, up), whole),
            picture(button_of({}, up), whole));
  const test::Image disabled = button_of(ControlState::disabled, down);
  EXPECT_EQ(count(pattern(disabled, {2, 2, 11, 9}, gray)), 25);
}

TEST(SawfishLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 80 x 23 in its states and
  //   both variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a white box in a line; with the focus a blue line
  //   inside that, a red one when invalid; the background named is the one
  //   drawn; text can be read on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text.
  const auto look = sawfishlook::create_sawfish_look();
  struct Case {
    const char* name = "";
    ControlStateFlags flags;
    std::string corner;
  };
  const std::string rest = "####\n#WWW\n#WWW\n#WWW\n";
  const look::Palette light = sawfishlook::sawfish_palette(false);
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
    const look::Palette palette = sawfishlook::sawfish_palette(dark);
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_GT(std::fabs(seen(*selection) -
                        seen(palette.get(ColorRole::document_text))),
              0.4F);
  }
}

TEST(SawfishLookTest, FramesGroupsAndLists) {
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

TEST(SawfishLookTest, SplittersLookLikeTheEdgeOfAWindow) {
  // What is tested: the splitter of a split view beside each other, 6 x 60,
  //   and of one above each other, 60 x 6.
  // Success criteria: silver between two lines, darker downwards, or to the
  //   right when they are beside each other, as the edge of a window.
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
  EXPECT_EQ(picture(level, {30, 0, 31, 6}), "#\no\no\no\no\n#\n");
  EXPECT_GT(level.at(30, 1).r, level.at(30, 4).r + 40);
  EXPECT_GT(splitter(6, 60).at(1, 30).r, splitter(6, 60).at(4, 30).r + 40);
  EXPECT_EQ(picture(splitter(6, 60), {0, 0, 6, 1}), "#oooo#\n");
  EXPECT_EQ(picture(splitter(6, 60), {0, 59, 6, 60}), "#oooo#\n");
}

TEST(SawfishLookTest, WritesAllLabelsPlain) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: all are plain; the titles have the color of the text on
  //   buttons; the look wants the desktop's font.
  // Why it matters: labels in several fonts would be another look's.
  const auto look = sawfishlook::create_sawfish_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  for (const bool dark : {false, true}) {
    const look::Palette palette = sawfishlook::sawfish_palette(dark);
    EXPECT_EQ(look->column_title_text_color(palette),
              palette.get(ColorRole::control_text));
  }
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(SawfishLookTest, FillsTheChosenRow) {
  // What is tested: a row of 100 x 21 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest, under the mouse and pressed; the
  //   arrow of a closed and an open row.
  // Success criteria: the blue behind the title of a window, from edge to edge
  //   with white text; the mouse marks nothing; column titles are silver with a
  //   line at the right and below, lit from below while held; the arrows are
  //   steps of one pixel.
  // Why it matters: the selection is what the next command acts on.
  const auto look = sawfishlook::create_sawfish_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const bool dark : {false, true}) {
    const look::Palette palette = sawfishlook::sawfish_palette(dark);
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
      EXPECT_TRUE(is_near(row(selected).at(0, 0), rgb(0x6382C6)));
      EXPECT_TRUE(is_near(row(selected).at(99, 20), rgb(0x376094)));
      EXPECT_EQ(row(ControlState::hover).at(50, 10), row({}).at(50, 10));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0xFFFFFF));
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind),
                color(dark ? 0xEAEAEA : 0x000000));
      EXPECT_EQ(look->list_background(palette, kind),
                color(dark ? 0x1C1C1C : 0xFFFFFF));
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
    EXPECT_GT(title(flags).at(40, 2).g, title(flags).at(40, 17).g + 40);
  }
  const test::Image held = title(ControlState::clicked);
  EXPECT_LT(held.at(40, 2).g, held.at(40, 17).g - 40);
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

TEST(SawfishLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 8 pixels for buttons and
  //   drop-downs and at least 8 for text fields; the marks and the switch are
  //   14 and 36 x 16 times the font's size over 12, rounded.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = sawfishlook::create_sawfish_look();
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

TEST(SawfishLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = sawfishlook::create_sawfish_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = sawfishlook::sawfish_palette(false);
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
