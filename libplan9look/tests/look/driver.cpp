// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libplan9look/plan9_look.hpp>

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/display_list.hpp>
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

#include <algorithm>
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
  const look::Palette palette = plan9look::plan9_palette(dark);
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
  draw(*plan9look::create_plan9_look(), context, rect);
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
// what is pressed, in both variants
constexpr Rgba8 pressed_gray = rgb(0x777777);

// The colors measured in 9front: with its own scheme and with rio -b, and those
// the look derives for the dark one (docs/plan9-look.md, "Colors").
struct Variant {
  bool dark = false;
  Rgba8 paper{};
  Rgba8 ink{};
  Rgba8 gray{};
  Rgba8 accent{};
  Rgba8 on{};
  Rgba8 page{};
  Rgba8 chosen{};
  Rgba8 trough{};
  Rgba8 tag{};
};
const std::vector<Variant> variants{{.dark = false,
                                     .paper = white,
                                     .ink = black,
                                     .gray = rgb(0x999999),
                                     .accent = rgb(0x55AAAA),
                                     .on = rgb(0xFFFF00),
                                     .page = rgb(0xFFFFEA),
                                     .chosen = rgb(0xEEEE9E),
                                     .trough = rgb(0x99994C),
                                     .tag = rgb(0xEAFFFF)},
                                    {.dark = true,
                                     .paper = black,
                                     .ink = white,
                                     .gray = rgb(0x666666),
                                     .accent = rgb(0x8888CC),
                                     .on = rgb(0x8888CC),
                                     .page = black,
                                     .chosen = rgb(0x8888CC),
                                     .trough = rgb(0x666666),
                                     .tag = rgb(0x222222)}};

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 22,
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

TEST(Plan9LookTest, RegistersOnceUnderItsId) {
  // What is tested: register_plan9_look() twice in one registry, and find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "plan9", the name
  //   "Plan 9" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(plan9look::register_plan9_look(registry).has_value());
  const auto again = plan9look::register_plan9_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(plan9look::plan9_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "plan9");
  EXPECT_EQ(info.display_name, "Plan 9");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(Plan9LookTest, HasTheColorsOfItsPrograms) {
  // What is tested: plan9_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: the measured colors of windows, lists, menus and frames;
  //   text can be read on what it stands on; the look supplies the same.
  // Why it matters: the colors are most of what one knows Plan 9 by; NewGUI
  //   writes menu bars and drop-downs in the color of the menus' items, which
  //   on a dark window must not be black.
  using enum ColorRole;
  const auto seen = [](const gfx::Color& given) {
    return (0.3F * given.r) + (0.59F * given.g) + (0.11F * given.b);
  };
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    const look::Palette palette = plan9look::plan9_palette(variant.dark);
    const auto expect = [&](ColorRole role, const Rgba8& expected) {
      EXPECT_TRUE(is_near(pixel(palette.get(role)), expected, 0))
          << static_cast<int>(role);
    };
    expect(panel_background, variant.paper);
    expect(panel_text, variant.ink);
    expect(document_background, variant.page);
    expect(list_background, variant.page);
    expect(list_selected_background, variant.chosen);
    expect(window_tab, variant.tag);
    expect(window_border, variant.accent);
    expect(window_inactive_border, rgb(variant.dark ? 0x222222 : 0x9EEEEE));
    expect(window_inactive_text, rgb(variant.dark ? 0x999999 : 0x666666));
    expect(menu_selected_background, rgb(0x448844));
    expect(menu_selected_item_text, rgb(0xEAFFEA));
    if (!variant.dark) {
      expect(menu_background, rgb(0xEAFFEA));
    }
    struct Pair {
      ColorRole text;
      ColorRole below;
    };
    for (const Pair& pair :
         {Pair{.text = panel_text, .below = panel_background},
          Pair{.text = menu_item_text, .below = menu_background},
          Pair{.text = menu_item_text, .below = window_tab},
          Pair{.text = menu_item_text, .below = panel_background},
          Pair{.text = menu_selected_item_text,
               .below = menu_selected_background},
          Pair{.text = list_item_text, .below = list_background},
          Pair{.text = list_selected_item_text,
               .below = list_selected_background},
          Pair{.text = window_inactive_text, .below = window_inactive_tab},
          Pair{.text = tool_tip_text, .below = tool_tip_background}}) {
      EXPECT_GT(std::fabs(seen(palette.get(pair.text)) -
                          seen(palette.get(pair.below))),
                0.4F)
          << static_cast<int>(pair.text) << " on "
          << static_cast<int>(pair.below);
    }

    const auto supplied =
        plan9look::create_plan9_look()->colors(variant.dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(Plan9LookTest, FramesWindowsInTheAccent) {
  // What is tested: plan9_palette() with a green accent and with an invalid
  //   one.
  // Success criteria: the frame of the active window, the focus and progress
  //   bars are the green, that of the others is another color; lists and menus
  //   keep theirs; the invalid color (a NaN) gives the look's own.
  // Why it matters: with one color for both frames nothing would tell the
  //   active window; a NaN would draw nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette own = plan9look::plan9_palette(false);
  const look::Palette palette = plan9look::plan9_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::window_border, ColorRole::keyboard_navigation,
        ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_NE(palette.get(ColorRole::window_inactive_border), accent);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_selected_background,
        ColorRole::list_selected_background}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }
  EXPECT_EQ(own.get(ColorRole::status_bar), color(0x777777));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      plan9look::plan9_palette(false, broken).get(ColorRole::window_border),
      color(0x55AAAA));
}

TEST(Plan9LookTest, DrawsButtonsAsLibpanel) {
  // What is tested: a button of 80 x 22 in every state and both variants: the
  //   four outermost rows and the middle.
  // Success criteria: a line of a pixel, which the mouse does not change; the
  //   gray of a pressed button inside it, yellow when on; two pixels of the
  //   accent within the line with the focus, one more of ink for a default
  //   button.
  // Why it matters: the filling is all that answers a click; the focus and the
  //   default button have no model and must not look alike.
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    const Rgba8 ink = variant.ink;
    const Rgba8 paper = variant.paper;
    struct Case {
      const char* name;
      ControlStateFlags flags;
      std::vector<Rgba8> rows;
      Rgba8 middle{};
    };
    const std::vector<Case> cases{
        {.name = "rest",
         .flags = {},
         .rows = {ink, paper, paper, paper},
         .middle = paper},
        {.name = "hover",
         .flags = ControlState::hover,
         .rows = {ink, paper, paper, paper},
         .middle = paper},
        {.name = "focus",
         .flags = ControlState::focused,
         .rows = {ink, variant.accent, variant.accent, paper},
         .middle = paper},
        {.name = "disabled",
         .flags = ControlState::disabled,
         .rows = {variant.gray, paper, paper, paper},
         .middle = paper},
        {.name = "pressed",
         .flags = ControlState::clicked,
         .rows = {ink, pressed_gray, pressed_gray, pressed_gray},
         .middle = pressed_gray},
        {.name = "on",
         .flags = ControlState::activated,
         .rows = {ink, variant.on, variant.on, variant.on},
         .middle = variant.on},
        {.name = "on, disabled",
         .flags = ControlStateFlags(ControlState::activated) |
                  ControlState::disabled,
         .rows = {variant.gray, paper, paper, paper},
         .middle = paper},
        {.name = "default",
         .flags = ControlState::default_button,
         .rows = {ink, ink, paper, paper},
         .middle = paper}};
    for (const Case& check : cases) {
      SCOPED_TRACE(check.name);
      const test::Image image = button(check.flags, variant.dark);
      for (std::int32_t i = 0; std::cmp_less(i, check.rows.size()); i++) {
        SCOPED_TRACE(i);
        const Rgba8& row = check.rows.at(static_cast<std::size_t>(i));
        EXPECT_TRUE(is_near(image.at(40, i), row));
        EXPECT_TRUE(is_near(image.at(40, 21 - i), row));
        EXPECT_TRUE(is_near(image.at(i, 11), row));
        EXPECT_TRUE(is_near(image.at(79 - i, 11), row));
      }
      EXPECT_TRUE(is_near(image.at(40, 11), check.middle));
    }
  }
}

TEST(Plan9LookTest, WritesBlackOnWhatIsOn) {
  // What is tested: the color a label is written in, the application's being
  //   the text's: of a button at rest, pressed, on and disabled, and of a check
  //   box that is on, which gives no color.
  // Success criteria: ink at rest, pressed and beside the check box; black on a
  //   button that is on in both variants, gray when disabled.
  // Why it matters: in the dark the color of what is on is a light one, on
  //   which white could not be read.
  const OneGlyphText text;
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    const auto label = [&](ControlStateFlags flags, bool gives_color) {
      const look::Palette palette = plan9look::plan9_palette(variant.dark);
      const gfx::Rect area{0, 0, 80, 32};
      gfx::Canvas canvas(area);
      const gfx::extension::Caps caps;
      look::DrawContext context{.canvas = canvas,
                                .caps = caps,
                                .palette = palette,
                                .text = text,
                                .scale = 1};
      const gfx::Color given = palette.get(ColorRole::control_text);
      plan9look::create_plan9_look()->draw_label(
          context, "Look", area, {}, flags | ControlState::is_control,
          layout::Alignment{.horizontal = layout::HorizontalAlignment::center,
                            .vertical = layout::VerticalAlignment::middle},
          gives_color ? &given : nullptr);
      const gfx::DisplayListRef list = canvas.finish();
      std::optional<Rgba8> written;
      for (const gfx::Op operation : list->ops()) {
        if (operation.code() == gfx::OpCode::draw_glyph_run) {
          written = pixel(operation.as<gfx::GlyphRunRecord>().color);
        }
      }
      return written.value_or(rgb(0xFF00FF));
    };
    EXPECT_TRUE(is_near(label({}, true), variant.ink));
    EXPECT_TRUE(is_near(label(ControlState::clicked, true), variant.ink));
    EXPECT_TRUE(is_near(label(ControlState::activated, true), black));
    EXPECT_TRUE(is_near(label(ControlState::disabled, true), variant.gray));
    EXPECT_TRUE(is_near(label(ControlState::activated, false), variant.ink));
  }
}

TEST(Plan9LookTest, FlatButtonsShowWhenPressed) {
  // What is tested: a flat button at rest, under the mouse, pressed, on and
  //   with the focus.
  // Success criteria: nothing in the first two cases, a button's surface and
  //   border in the others.
  // Why it matters: tool bars are made of them; Plan 9 answers to a click and
  //   not to the mouse above a button.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), white));
  EXPECT_TRUE(is_near(button(flat | ControlState::hover).at(40, 0), white));
  EXPECT_TRUE(is_near(button(flat | ControlState::clicked).at(40, 0), black));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 11), pressed_gray));
  EXPECT_TRUE(is_near(button(flat | ControlState::activated).at(40, 11),
                      rgb(0xFFFF00)));
  EXPECT_TRUE(is_near(button(flat | ControlState::focused).at(40, 0), black));
}

TEST(Plan9LookTest, MarksCheckBoxesWithACrossAndRadioButtonsWithASquare) {
  // What is tested: both controls in a square of 16, off, on, pressed, between
  //   on and off, and disabled, in both variants.
  // Success criteria: the same box when off; a cross whose arms end 4 from the
  //   edge, and a square of 8 in the middle; gray while pressed, when disabled
  //   and between on and off.
  // Why it matters: the mark is the control's value, and all that tells the two
  //   kinds apart.
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    const auto mark = [&](bool radio, ControlStateFlags flags) {
      return drawn(
          16, 16,
          [=](const look::ControlLook& look, look::DrawContext& context,
              gfx::Rect& rect) {
            if (radio) {
              look.draw_radio_button(context, rect, {}, flags);
            } else {
              look.draw_check_box(context, rect, {}, flags);
            }
          },
          variant.dark);
    };
    const ControlStateFlags on = ControlState::activated;
    for (const bool radio : {false, true}) {
      SCOPED_TRACE(radio);
      EXPECT_TRUE(is_near(mark(radio, {}).at(8, 0), variant.ink));
      EXPECT_TRUE(is_near(mark(radio, {}).at(8, 1), variant.paper));
      EXPECT_TRUE(is_near(mark(radio, {}).at(8, 8), variant.paper));
      EXPECT_TRUE(is_near(mark(radio, on).at(8, 8), variant.ink));
      EXPECT_TRUE(is_near(mark(radio, on).at(2, 2), variant.paper));
      EXPECT_TRUE(
          is_near(mark(radio, ControlState::clicked).at(8, 8), pressed_gray));
      EXPECT_TRUE(is_near(mark(radio, on | ControlState::disabled).at(8, 8),
                          variant.gray));
      EXPECT_TRUE(
          is_near(mark(radio, ControlState::focused).at(8, 2), variant.accent));
    }
    // between the arms of the cross, inside the square
    EXPECT_TRUE(is_near(mark(false, on).at(8, 4), variant.paper));
    EXPECT_TRUE(is_near(mark(true, on).at(8, 4), variant.ink));
    EXPECT_TRUE(is_near(mark(true, on).at(8, 3), variant.paper));
    EXPECT_TRUE(is_near(mark(true, on).at(4, 11), variant.ink));
    EXPECT_TRUE(is_near(mark(true, on).at(8, 12), variant.paper));
    EXPECT_TRUE(is_near(mark(false, ControlState::partially_activated).at(8, 8),
                        variant.gray));
  }
}

TEST(Plan9LookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), white));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(Plan9LookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 34 x 16, off, on, and on but disabled.
  // Success criteria: off, a black thumb fills the left half; on, the right
  //   one, and the rest is yellow; gray and white when disabled.
  // Why it matters: NewGUI has this control and Plan 9 has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(34, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(25, 0), black));
  EXPECT_TRUE(is_near(off.at(8, 8), black));
  EXPECT_TRUE(is_near(off.at(25, 8), white));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(8, 8), rgb(0xFFFF00)));
  EXPECT_TRUE(is_near(on.at(25, 8), black));
  const test::Image disabled = toggle(
      ControlStateFlags(ControlState::activated) | ControlState::disabled);
  EXPECT_TRUE(is_near(disabled.at(8, 8), white));
  EXPECT_TRUE(is_near(disabled.at(25, 8), rgb(0x999999)));
}

TEST(Plan9LookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 16 filled to 40; a slider's bar
  // that
  //   NewGUI makes 7 thick in a view of 100 x 30, with one color and with two
  //   at 40 percent, horizontal and vertical.
  // Success criteria: a border of ink, the given color before the position and
  //   paper after it; the slider's groove is 16 thick whatever NewGUI gives,
  //   has one color unless the application gives two, and fills from below when
  //   vertical.
  // Why it matters: a bar's only message is where the color ends; a groove
  //   thinner than its thumb would look like another control.
  const test::Image progress =
      drawn(100, 16,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x777777), 40);
            });
  EXPECT_TRUE(is_near(progress.at(20, 0), black));
  EXPECT_TRUE(is_near(progress.at(20, 1), pressed_gray));
  EXPECT_TRUE(is_near(progress.at(39, 8), pressed_gray));
  EXPECT_TRUE(is_near(progress.at(40, 8), white));
  EXPECT_TRUE(is_near(progress.at(60, 15), black));

  const text::TextSystem& system = text::TextSystem::get_default();
  const float thickness =
      std::round(16 * system.font_size(text::FontRole::plain) / 12);
  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool horizontal = orientation == layout::Orientation::horizontal;
    return drawn(horizontal ? 100 : 30, horizontal ? 30 : 100,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& /*rect*/) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   look.draw_slider_bar(context,
                                        horizontal ? gfx::Rect{0, 12, 100, 19}
                                                   : gfx::Rect{12, 0, 19, 100},
                                        {}, filled ? color(0x00FF00) : bar, bar,
                                        0.4F, {}, orientation);
                 });
  };
  const Rgba8 fill = rgb(0x00FF00);
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  const test::Image one = slider(across, false);
  int lines = 0;
  std::int32_t first = 30;
  std::int32_t last = 0;
  for (std::int32_t y = 0; y < 30; y++) {
    if (is_near(one.at(50, y), black)) {
      lines++;
      first = std::min(first, y);
      last = std::max(last, y);
    }
  }
  EXPECT_EQ(lines, 2);
  EXPECT_EQ(static_cast<float>(last - first + 1), thickness);
  EXPECT_TRUE(is_near(one.at(20, 15), white));
  EXPECT_TRUE(is_near(slider(across, true).at(20, 15), fill));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 15), white));
  EXPECT_TRUE(is_near(slider(upright, true).at(15, 80), fill));
  EXPECT_TRUE(is_near(slider(upright, true).at(15, 40), white));
}

TEST(Plan9LookTest, SliderThumbsAreBlackSquares) {
  // What is tested: the size of a slider's thumb in both directions, and the
  //   thumb drawn at rest and disabled.
  // Success criteria: as long as it is high; ink from edge to edge, gray when
  //   disabled.
  // Why it matters: the thumb is what one takes.
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto look = plan9look::create_plan9_look();
  for (const auto orientation :
       {layout::Orientation::horizontal, layout::Orientation::vertical}) {
    const auto size = look->slider_thumb_size(system, orientation);
    if (!size.has_value()) {
      FAIL() << "the look names no size";
    }
    EXPECT_EQ(size->w, size->h);
  }
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(16, 16,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           layout::Orientation::horizontal);
                 });
  };
  EXPECT_TRUE(is_near(thumb({}).at(0, 0), black));
  EXPECT_TRUE(is_near(thumb({}).at(8, 8), black));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(8, 8), rgb(0x999999)));
}

TEST(Plan9LookTest, TabsAreARowOfButtons) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: a button of its own, 2 from the ends of its area and from
  //   the bar's outer edge; the selected one is yellow without a border, the
  //   other white with one; no line separates the bar from the page.
  // Why it matters: tabs can be at any side of their page; the yellow is all
  //   that tells which page is shown.
  for (const look::Border side : {look::Border::top, look::Border::bottom,
                                  look::Border::left, look::Border::right}) {
    SCOPED_TRACE(static_cast<int>(side));
    const auto tab = [side](bool selected) {
      return drawn(40, 40,
                   [=](const look::ControlLook& look,
                       look::DrawContext& context, gfx::Rect& rect) {
                     gfx::Rect bar = rect;
                     look.draw_tab_frame(context, bar, {}, {},
                                         look::all_borders, BorderStyle::fancy,
                                         side);
                     if (selected) {
                       look.draw_active_tab(context, rect, {}, {},
                                            look::all_borders, side);
                     } else {
                       look.draw_inactive_tab(context, rect, {}, {},
                                              look::all_borders, side);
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
    for (const bool selected : {true, false}) {
      SCOPED_TRACE(selected);
      const test::Image image = tab(selected);
      const Rgba8 yellow = rgb(0xFFFF00);
      EXPECT_TRUE(is_near(at_depth(image, 1, 20), white));
      EXPECT_TRUE(is_near(at_depth(image, 2, 20), selected ? yellow : black));
      EXPECT_TRUE(is_near(at_depth(image, 20, 1), white));
      EXPECT_TRUE(is_near(at_depth(image, 20, 2), selected ? yellow : black));
      EXPECT_TRUE(is_near(at_depth(image, 20, 20), selected ? yellow : white));
      EXPECT_TRUE(is_near(at_depth(image, 38, 20), selected ? yellow : black));
      EXPECT_TRUE(is_near(at_depth(image, 39, 20), white));
    }
  }
}

TEST(Plan9LookTest, DrawsTheScrollBarWithoutArrows) {
  // What is tested: a scroll bar of 12 x 100 and one of 100 x 12 with a thumb
  //   from 20 to 60, at rest and with nothing to scroll; whether the look has
  //   buttons at the ends; such a button, for applications that draw one.
  // Success criteria: Acme's dark yellow, and a thumb in the color of the page
  //   with a line beside it; with nothing to scroll the bar has the color of
  //   the page; no buttons.
  // Why it matters: it is the light part that shows what one sees of the text,
  //   the opposite of most systems.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 12 : 100, upright ? 100 : 12,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{0, 20, 12, 60} : gfx::Rect{20, 0, 60, 12};
          look.draw_scroll_bar_thumb(context, thumb, {}, flags, orientation,
                                     look::KnobStyle::none);
        });
  };
  const test::Image upright = bar(layout::Orientation::vertical, {});
  const test::Image across = bar(layout::Orientation::horizontal, {});
  // \a depth across the bar, \a along it
  const auto expect_at = [&](std::int32_t depth, std::int32_t along,
                             const Rgba8& expected) {
    SCOPED_TRACE(testing::Message() << depth << ", " << along);
    EXPECT_TRUE(is_near(upright.at(depth, along), expected));
    EXPECT_TRUE(is_near(across.at(along, depth), expected));
  };
  const Rgba8 trough = rgb(0x99994C);
  const Rgba8 page = rgb(0xFFFFEA);
  expect_at(0, 10, trough);
  expect_at(6, 10, trough);
  expect_at(11, 10, trough);
  expect_at(0, 40, trough);
  expect_at(1, 40, page);
  expect_at(11, 40, page);
  expect_at(6, 19, trough);
  expect_at(6, 20, page);
  expect_at(6, 59, page);
  expect_at(6, 60, trough);
  const test::Image idle =
      bar(layout::Orientation::vertical, ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(6, 10), page));
  EXPECT_FALSE(plan9look::create_plan9_look()->has_scroll_bar_arrows());

  const auto end = [](bool down) {
    return drawn(15, 15,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_scroll_bar_button(
                       context, rect, {}, {}, {}, look::ArrowDirection::up,
                       layout::Orientation::vertical, down);
                 });
  };
  EXPECT_TRUE(is_near(end(false).at(2, 2), white));
  EXPECT_TRUE(is_near(end(false).at(7, 8), black));
  EXPECT_TRUE(is_near(end(true).at(2, 2), pressed_gray));
  EXPECT_TRUE(is_near(end(true).at(7, 8), black));
}

TEST(Plan9LookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu bar of 60 x 22 with an open title; a menu of 66 x 70
  //   with a selected item of 18, the mark of an item and the arrow of one with
  //   a submenu; the room for a shadow; the color of an open title's text.
  // Success criteria: the bar is a tag of Acme with a line of two pixels below
  //   it; the menu has rio's greens and a border of two pixels; the mark and
  //   the arrow have the color of the text they stand beside; no shadow.
  // Why it matters: the selected item is what a click chooses; an arrow in the
  //   color of the item would vanish.
  const test::Image bar =
      drawn(60, 22,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_menu_bar_background(context, rect, {}, {});
              gfx::Rect title{4, 1, 40, 19};
              look.draw_menu_bar_item_background(context, title, {},
                                                 ControlState::activated);
            });
  EXPECT_TRUE(is_near(bar.at(50, 0), rgb(0xEAFFFF)));
  EXPECT_TRUE(is_near(bar.at(50, 19), rgb(0xEAFFFF)));
  EXPECT_TRUE(is_near(bar.at(50, 20), black));
  EXPECT_TRUE(is_near(bar.at(50, 21), black));
  EXPECT_TRUE(is_near(bar.at(4, 1), rgb(0x9EEEEE)));

  constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
  const test::Image menu = drawn(
      66, 70,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        const gfx::Color text = context.palette.get(ColorRole::menu_item_text);
        const gfx::Color selected =
            context.palette.get(ColorRole::menu_selected_item_text);
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{2, 2, 64, 20};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        gfx::Rect arrow{44, 2, 60, 20};
        look.draw_arrow_shape(context, arrow, selected,
                              look::ArrowDirection::right, {}, menu_tint);
        look.draw_menu_item_mark(context, {2, 40, 22, 58}, text, {});
      });
  const Rgba8 pale_green = rgb(0xEAFFEA);
  const Rgba8 dark_green = rgb(0x448844);
  EXPECT_TRUE(is_near(menu.at(0, 35), rgb(0x88CC88)));
  EXPECT_TRUE(is_near(menu.at(1, 35), rgb(0x88CC88)));
  EXPECT_TRUE(is_near(menu.at(2, 35), pale_green));
  EXPECT_TRUE(is_near(menu.at(65, 35), rgb(0x88CC88)));
  EXPECT_TRUE(is_near(menu.at(2, 2), dark_green));
  EXPECT_TRUE(is_near(menu.at(30, 19), dark_green));
  EXPECT_TRUE(is_near(menu.at(51, 11), pale_green, 10));
  int marked = 0;
  for (std::int32_t y = 40; y < 58; y++) {
    for (std::int32_t x = 2; x < 22; x++) {
      marked += is_near(menu.at(x, y), black, 90) ? 1 : 0;
    }
  }
  EXPECT_GT(marked, 12);
  EXPECT_LT(marked, 50);
  for (const bool dark : {false, true}) {
    EXPECT_EQ(plan9look::create_plan9_look()->menu_bar_item_text_color(
                  plan9look::plan9_palette(dark)),
              color(0x000000));
  }
  EXPECT_EQ(plan9look::create_plan9_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(Plan9LookTest, DropDownsAreBoxesWithATriangle) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 22 at rest, under
  //   the mouse, pressed and disabled: border, surface and the sign at its
  //   right.
  // Success criteria: a button's border; the surface stays paper when pressed;
  //   the triangle is ink, gray when disabled.
  // Why it matters: NewGUI writes its text in the menus' color, which could not
  //   be read on a filled button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 22,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   const gfx::Color base{};
                   look.draw_menu_field_frame(context, rect, base, base, flags);
                   look.draw_menu_field_background(context, rect, base, true,
                                                   flags);
                 });
  };
  const auto count = [](const test::Image& image, const Rgba8& wanted) {
    int found = 0;
    for (std::int32_t y = 4; y < 18; y++) {
      for (std::int32_t x = 50; x < 76; x++) {
        found += is_near(image.at(x, y), wanted, 10) ? 1 : 0;
      }
    }
    return found;
  };
  const test::Image rest = field({});
  EXPECT_TRUE(is_near(rest.at(40, 0), black));
  EXPECT_TRUE(is_near(rest.at(40, 1), white));
  EXPECT_GT(count(rest, black), 10);
  EXPECT_TRUE(is_near(field(ControlState::hover).at(40, 1), white));
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(20, 11), white));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(disabled, black), 0);
  EXPECT_GT(count(disabled, rgb(0x999999)), 10);
}

TEST(Plan9LookTest, SpinnerButtonsLieBesideTheField) {
  // What is tested: a spinner's button of 20 x 28 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled.
  // Success criteria: paper behind a line of ink; both ways of pressing give
  // the
  //   same gray of a pressed button, on which the sign's ink can be seen; the
  //   sign's area is what is right of the line.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  gfx::Rect sign{};
  const auto spinner = [&sign](ControlStateFlags flags) {
    return drawn(20, 28,
                 [flags, &sign](const look::ControlLook& look,
                                look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_spinner_button(context, rect, {}, flags,
                                            look::Border::top |
                                                look::Border::bottom |
                                                look::Border::right);
                   sign = rect;
                 });
  };
  const test::Image rest = spinner({});
  EXPECT_TRUE(is_near(rest.at(0, 14), black));
  EXPECT_TRUE(is_near(rest.at(10, 14), white));
  EXPECT_EQ(sign, (gfx::Rect{1, 0, 20, 28}));
  EXPECT_TRUE(
      is_near(spinner(ControlState::activated).at(10, 14), pressed_gray));
  EXPECT_TRUE(is_near(spinner(ControlState::clicked).at(10, 14), pressed_gray));
  EXPECT_TRUE(
      is_near(spinner(ControlState::disabled).at(0, 14), rgb(0x999999)));
  EXPECT_TRUE(is_near(spinner(ControlState::disabled).at(10, 14), white));
}

TEST(Plan9LookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 22 in its states and
  // both
  //   variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a border of a pixel, which neither the mouse nor the
  //   focus changes; of two and red when invalid; white inside, unlike the
  //   pages of lists, which is also the text's background; the text can be read
  //   on the selection.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text, which would vanish on ink.
  const auto look = plan9look::create_plan9_look();
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    struct Case {
      const char* name;
      ControlStateFlags flags;
      Rgba8 border{};
      bool wide = false;
    };
    const Rgba8 red = rgb(variant.dark ? 0xFF6060 : 0xC00000);
    const std::vector<Case> cases{
        {.name = "rest", .flags = {}, .border = variant.ink, .wide = false},
        {.name = "hover",
         .flags = ControlState::hover,
         .border = variant.ink,
         .wide = false},
        {.name = "focus",
         .flags = ControlState::focused,
         .border = variant.ink,
         .wide = false},
        {.name = "disabled",
         .flags = ControlState::disabled,
         .border = variant.gray,
         .wide = false},
        {.name = "invalid",
         .flags = ControlState::invalid,
         .border = red,
         .wide = true}};
    const look::Palette palette = plan9look::plan9_palette(variant.dark);
    const gfx::Color panel = palette.get(ColorRole::panel_background);
    for (const Case& check : cases) {
      SCOPED_TRACE(check.name);
      const test::Image image = drawn(
          100, 22,
          [&](const look::ControlLook& given, look::DrawContext& context,
              gfx::Rect& rect) {
            given.draw_text_control_border(context, rect, panel, check.flags);
          },
          variant.dark);
      const Rgba8 second = check.wide ? check.border : variant.paper;
      EXPECT_TRUE(is_near(image.at(50, 0), check.border));
      EXPECT_TRUE(is_near(image.at(50, 1), second));
      EXPECT_TRUE(is_near(image.at(1, 11), second));
      EXPECT_TRUE(is_near(image.at(50, 21), check.border));
      EXPECT_TRUE(is_near(image.at(50, 11), variant.paper));
      const auto background =
          look->text_control_background(palette, panel, check.flags);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), variant.paper));
    }
    const auto selection = look->text_selection_background(palette, {});
    if (!selection.has_value()) {
      FAIL() << "the look names no background of selected text";
    }
    EXPECT_TRUE(
        is_near(pixel(*selection), rgb(variant.dark ? 0x52527A : 0xEEEE9E)));
  }
}

TEST(Plan9LookTest, FramesGroupsAndLists) {
  // What is tested: the frame of a group of 60 x 40 and its inside; that of a
  //   scroll view at rest and with the focus.
  // Success criteria: a line of ink at every side of both, and paper within;
  //   the group's content begins inside it; with the focus the line of the
  //   scroll view has the accent.
  // Why it matters: NewGUI leaves a list a single pixel for its frame; without
  //   the accent one could not see where the arrow keys go.
  gfx::Rect inside{};
  const test::Image group =
      drawn(60, 40,
            [&inside](const look::ControlLook& look, look::DrawContext& context,
                      gfx::Rect& rect) {
              look.draw_group_frame(context, rect, {});
              inside = rect;
            });
  EXPECT_TRUE(is_near(group.at(30, 0), black));
  EXPECT_TRUE(is_near(group.at(30, 1), white));
  EXPECT_TRUE(is_near(group.at(59, 20), black));
  EXPECT_GE(inside.x0, 1);
  EXPECT_LE(inside.y1, 39);

  const auto list = [](ControlStateFlags flags) {
    return drawn(60, 40,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_scroll_view_frame(context, rect, {}, {}, {},
                                               BorderStyle::fancy, flags);
                 });
  };
  EXPECT_TRUE(is_near(list({}).at(30, 0), black));
  EXPECT_TRUE(is_near(list({}).at(30, 1), white));
  EXPECT_TRUE(is_near(list(ControlState::focused).at(30, 0), rgb(0x55AAAA)));
}

TEST(Plan9LookTest, SplittersAreTheLineBetweenAcmesColumns) {
  // What is tested: the splitter of a split view beside each other, 10 x 100,
  //   and of one above each other, 100 x 10.
  // Success criteria: a line of two pixels from end to end, and a box of 16 in
  //   Acme's purple at the upper or left end.
  // Why it matters: the box is what one pulls in Acme; the line alone looks
  //   like a separator that cannot be moved.
  const auto splitter = [](bool beside) {
    return drawn(beside ? 10 : 100, beside ? 100 : 10,
                 [beside](const look::ControlLook& look,
                          look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_splitter(
                       context, rect,
                       context.palette.get(ColorRole::panel_background),
                       beside ? layout::Orientation::horizontal
                              : layout::Orientation::vertical);
                 });
  };
  const test::Image upright = splitter(true);
  const test::Image across = splitter(false);
  for (std::int32_t along = 0; along < 100; along++) {
    SCOPED_TRACE(along);
    const bool box = along < 16;
    for (std::int32_t depth = 0; depth < 10; depth++) {
      const Rgba8 line = depth == 4 || depth == 5 ? black : white;
      const Rgba8 expected = box ? rgb(0x8888CC) : line;
      EXPECT_TRUE(is_near(upright.at(depth, along), expected));
      EXPECT_TRUE(is_near(across.at(along, depth), expected));
    }
  }
}

TEST(Plan9LookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  // the look wants
  //   the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = plan9look::create_plan9_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(plan9look::plan9_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(plan9look::plan9_palette(true)),
            color(0xFFFFFF));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(Plan9LookTest, ListsArePagesOfAcme) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants; the title of a column at rest and pressed.
  // Success criteria: every list is Acme's pale yellow, the sidebars too; a
  //   selected row is darker from edge to edge, with black text; the mouse
  //   marks nothing; titles have the color of a tag.
  // Why it matters: the selection is what the next command acts on.
  const auto look = plan9look::create_plan9_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const Variant& variant : variants) {
    const look::Palette palette = plan9look::plan9_palette(variant.dark);
    for (const look::ListKind kind :
         {look::ListKind::list, look::ListKind::outline,
          look::ListKind::columns, look::ListKind::sidebar_list,
          look::ListKind::sidebar_outline}) {
      SCOPED_TRACE(testing::Message()
                   << variant.dark << ", " << static_cast<int>(kind));
      const auto row = [&](ControlStateFlags flags) {
        return drawn(
            100, 22,
            [kind, flags](const look::ControlLook& given,
                          look::DrawContext& context, gfx::Rect& rect) {
              given.draw_list_row(context, rect, {}, flags, kind);
            },
            variant.dark);
      };
      EXPECT_TRUE(is_near(row(selected).at(0, 0), variant.chosen));
      EXPECT_TRUE(is_near(row(selected).at(99, 21), variant.chosen));
      EXPECT_TRUE(is_near(row(ControlState::hover).at(50, 10), variant.paper));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind),
                color(0x000000));
      EXPECT_TRUE(is_near(pixel(look->list_item_text_color(palette, {}, kind)),
                          variant.ink));
      const auto background = look->list_background(palette, kind);
      if (!background.has_value()) {
        FAIL() << "the look names no background";
      }
      EXPECT_TRUE(is_near(pixel(*background), variant.page));
    }
    const auto title = [&](ControlStateFlags flags) {
      return drawn(
          60, 20,
          [flags](const look::ControlLook& given, look::DrawContext& context,
                  gfx::Rect& rect) {
            given.draw_column_title_background(context, rect, {}, flags);
          },
          variant.dark);
    };
    EXPECT_TRUE(is_near(title({}).at(30, 10), variant.tag));
    EXPECT_FALSE(
        is_near(title(ControlState::clicked).at(30, 10), variant.tag, 20));
  }
}

TEST(Plan9LookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 6 pixels for buttons and
  //   drop-downs, as measured, and 9 for tabs; 16 and 34 x 16 times the font's
  //   size over 12, rounded, for the signs; a text field has room for its line.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = plan9look::create_plan9_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor = system.font_size(text::FontRole::plain) / 12;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), line + 6);
  EXPECT_EQ(height(look::ControlKind::menu_field), line + 6);
  EXPECT_EQ(height(look::ControlKind::tab_bar), line + 9);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(16 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(34 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 2);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(Plan9LookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = plan9look::create_plan9_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = plan9look::plan9_palette(false);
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
