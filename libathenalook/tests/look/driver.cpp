// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libathenalook/athena_look.hpp>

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
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/look_calls.hpp>
#include <libngui/test/render.hpp>
#include <libngui/text/text_system.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <limits>
#include <memory>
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
  const look::Palette palette = athenalook::athena_palette(dark);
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
  draw(*athenalook::create_athena_look(), context, rect);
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

// The colors of a variant: of the paper and of what is on it.
struct Variant {
  bool dark = false;
  Rgba8 paper{};
  Rgba8 ink{};
  Rgba8 tint{};
};
const std::vector<Variant> variants{{.dark = false,
                                     .paper = rgb(0xFFFFFF),
                                     .ink = rgb(0x000000),
                                     .tint = rgb(0xBFBFBF)},
                                    {.dark = true,
                                     .paper = rgb(0x000000),
                                     .ink = rgb(0xFFFFFF),
                                     .tint = rgb(0x404040)}};
// ink and paper in turns, the same in both variants
constexpr Rgba8 gray = rgb(0x808080);
constexpr Rgba8 white = rgb(0xFFFFFF);
constexpr Rgba8 black = rgb(0x000000);

test::Image button(ControlStateFlags flags, bool dark = false) {
  return drawn(
      80, 28,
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

TEST(AthenaLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_athena_look() twice in one registry, and find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "athena", the name
  //   "Athena" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(athenalook::register_athena_look(registry).has_value());
  const auto again = athenalook::register_athena_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(athenalook::athena_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "athena");
  EXPECT_EQ(info.display_name, "Athena");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(AthenaLookTest, LendsItsControlsToAnotherLook) {
  // What is tested: create_athena_variant() with an id, a name, a palette and a
  //   window frame of another look.
  // Success criteria: the look has all four, and its buttons are as high
  //   as Athena's.
  // Why it matters: the looks of systems whose programs use the Athena widgets
  //   are made with it; one of the four taken from Athena would show the wrong
  //   frame or register under the wrong id.
  const athenalook::AthenaVariant variant{
      .id = "other",
      .display_name = "Another",
      .palette =
          [](bool dark, const std::optional<gfx::Color>& accent) {
            look::Palette palette = athenalook::athena_palette(dark, accent);
            palette.set(ColorRole::window_tab, color(0x123456));
            return palette;
          },
      .create_window_decorator =
          [](const text::TextSystem& /*text*/) {
            return std::unique_ptr<look::WindowDecorator>{};
          }};
  const auto look = athenalook::create_athena_variant(variant);
  EXPECT_EQ(look->info().id, "other");
  EXPECT_EQ(look->info().display_name, "Another");
  const auto palette = look->colors(true, std::nullopt);
  if (!palette.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  EXPECT_EQ(palette->get(ColorRole::window_tab), color(0x123456));
  EXPECT_EQ(palette->get(ColorRole::panel_background), color(0x000000));
  EXPECT_EQ(look->create_window_decorator(text::TextSystem::get_default()),
            nullptr);
  const text::TextSystem& system = text::TextSystem::get_default();
  EXPECT_EQ(look->control_height(look::ControlKind::button, system),
            athenalook::create_athena_look()->control_height(
                look::ControlKind::button, system));
}

TEST(AthenaLookTest, ExchangesItsColorsInTheDark) {
  // What is tested: athena_palette() in both variants, and
  //   ControlLook::colors() against it.
  // Success criteria: black on white and white on black for windows, fields,
  //   menus, lists and tool tips, exchanged for what is selected; the title bar
  //   and the frame of twm in both; the look supplies the same.
  // Why it matters: X exchanges exactly the two with its option -rv; a role
  //   left out would be black on black.
  using enum ColorRole;
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    const look::Palette palette = athenalook::athena_palette(variant.dark);
    for (const ColorRole role :
         {panel_background, document_background, control_background,
          menu_background, menu_selected_item_text, list_background,
          list_selected_item_text, tool_tip_background}) {
      EXPECT_TRUE(is_near(pixel(palette.get(role)), variant.paper, 0))
          << static_cast<int>(role);
    }
    for (const ColorRole role :
         {panel_text, document_text, control_text, control_border,
          menu_item_text, menu_selected_background, list_item_text,
          list_selected_background, tool_tip_text, link_text}) {
      EXPECT_TRUE(is_near(pixel(palette.get(role)), variant.ink, 0))
          << static_cast<int>(role);
    }
    EXPECT_EQ(palette.get(window_tab), color(0x22AA99));
    EXPECT_EQ(palette.get(window_inactive_tab), color(0x22AA99));
    EXPECT_EQ(palette.get(window_text), color(0xD9D9D9));
    EXPECT_EQ(palette.get(window_border), color(0x708090));

    const auto supplied =
        athenalook::create_athena_look()->colors(variant.dark, std::nullopt);
    if (!supplied.has_value()) {
      FAIL() << "the look supplies no palette";
    }
    for (int i = 0; i <= static_cast<int>(failure); i++) {
      const auto role = static_cast<ColorRole>(i);
      EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
    }
  }
}

TEST(AthenaLookTest, ColorsTheTitleBarInTheAccent) {
  // What is tested: athena_palette() with a dark green accent, with a yellow
  //   one and with an invalid one.
  // Success criteria: the title bars are the green, windows, menus and
  //   selections stay black and white; the title on the yellow is black; the
  //   invalid color (a NaN) gives the look's own.
  // Why it matters: twm's light gray on yellow could not be read, a NaN would
  //   draw nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette own = athenalook::athena_palette(false);
  const look::Palette palette = athenalook::athena_palette(false, accent);
  EXPECT_EQ(palette.get(ColorRole::window_tab), accent);
  EXPECT_EQ(palette.get(ColorRole::window_inactive_tab), accent);
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xD9D9D9));
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background,
        ColorRole::menu_selected_background, ColorRole::keyboard_navigation,
        ColorRole::list_selected_background}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }
  EXPECT_EQ(athenalook::athena_palette(false, color(0xF9E440))
                .get(ColorRole::window_text),
            color(0x000000));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(
      athenalook::athena_palette(false, broken).get(ColorRole::window_tab),
      color(0x22AA99));
}

TEST(AthenaLookTest, DrawsButtonsAsAthena) {
  // What is tested: a button of 80 x 28 in every state and both variants: the
  //   four outermost rows and the middle.
  // Success criteria: the measured border: one pixel at rest, three under the
  //   mouse and with the focus, gray when disabled; all ink when pressed; ink
  //   when on, with two pixels of paper within the border under the mouse; a
  //   second line for the default button.
  // Why it matters: with two colors the width of the border is all that shows
  //   where the mouse is, and the filling whether the button is down.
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
    const ControlStateFlags on = ControlState::activated;
    const std::vector<Case> cases{
        {.name = "rest",
         .flags = {},
         .rows = {ink, paper, paper, paper},
         .middle = paper},
        {.name = "hover",
         .flags = ControlState::hover,
         .rows = {ink, ink, ink, paper},
         .middle = paper},
        {.name = "focus",
         .flags = ControlState::focused,
         .rows = {ink, ink, ink, paper},
         .middle = paper},
        {.name = "disabled",
         .flags = ControlState::disabled,
         .rows = {gray, paper, paper, paper},
         .middle = paper},
        {.name = "disabled under the mouse",
         .flags = ControlState::disabled | ControlState::hover,
         .rows = {gray, paper, paper, paper},
         .middle = paper},
        {.name = "pressed",
         .flags = ControlState::clicked,
         .rows = {ink, ink, ink, ink},
         .middle = ink},
        {.name = "on",
         .flags = on,
         .rows = {ink, ink, ink, ink},
         .middle = ink},
        {.name = "on, hover",
         .flags = on | ControlState::hover,
         .rows = {ink, paper, paper, ink},
         .middle = ink},
        {.name = "on, disabled",
         .flags = on | ControlState::disabled,
         .rows = {gray, gray, gray, gray},
         .middle = gray},
        {.name = "default",
         .flags = ControlState::default_button,
         .rows = {ink, paper, ink, paper},
         .middle = paper}};
    for (const Case& check : cases) {
      SCOPED_TRACE(check.name);
      const test::Image image = button(check.flags, variant.dark);
      for (std::int32_t i = 0; std::cmp_less(i, check.rows.size()); i++) {
        SCOPED_TRACE(i);
        const Rgba8& row = check.rows.at(static_cast<std::size_t>(i));
        EXPECT_TRUE(is_near(image.at(40, i), row));
        EXPECT_TRUE(is_near(image.at(40, 27 - i), row));
        EXPECT_TRUE(is_near(image.at(i, 14), row));
        EXPECT_TRUE(is_near(image.at(79 - i, 14), row));
      }
      EXPECT_TRUE(is_near(image.at(40, 14), check.middle));
    }
  }
}

TEST(AthenaLookTest, WritesInPaperOnFilledButtons) {
  // What is tested: the color a label is written in, the application's being
  //   the text's: of a button at rest, pressed, on and disabled, and of a check
  //   box that is on, which gives no color.
  // Success criteria: ink at rest and beside the check box, paper on the
  // pressed
  //   button and on the one that is on, gray when disabled; in both variants.
  // Why it matters: a pressed button is filled with the color of its label; in
  //   the same color the label would vanish.
  const OneGlyphText text;
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    const auto label = [&](ControlStateFlags flags, bool gives_color) {
      const look::Palette palette = athenalook::athena_palette(variant.dark);
      const gfx::Rect area{0, 0, 80, 32};
      gfx::Canvas canvas(area);
      const gfx::extension::Caps caps;
      look::DrawContext context{.canvas = canvas,
                                .caps = caps,
                                .palette = palette,
                                .text = text,
                                .scale = 1};
      const gfx::Color given = palette.get(ColorRole::control_text);
      athenalook::create_athena_look()->draw_label(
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
    EXPECT_TRUE(is_near(label(ControlState::clicked, true), variant.paper));
    EXPECT_TRUE(is_near(label(ControlState::activated, true), variant.paper));
    EXPECT_TRUE(is_near(label(ControlState::disabled, true), gray));
    EXPECT_TRUE(is_near(label(ControlState::activated, false), variant.ink));
  }
}

TEST(AthenaLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, the wide border under the
  //   mouse, all ink when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  EXPECT_TRUE(is_near(button(flat).at(40, 0), white));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 0),
      white));
  EXPECT_TRUE(is_near(button(flat | ControlState::hover).at(40, 2), black));
  EXPECT_TRUE(is_near(button(flat | ControlState::hover).at(40, 14), white));
  EXPECT_TRUE(is_near(button(flat | ControlState::clicked).at(40, 14), black));
}

TEST(AthenaLookTest, FillsCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 14, off, on, between on and
  //   off, and on under the mouse, in both variants.
  // Success criteria: paper in the middle when off, ink when on, gray between;
  //   the border is ink; on and under the mouse there is paper within it.
  // Why it matters: the filling is the control's value.
  for (const Variant& variant : variants) {
    for (const bool radio : {false, true}) {
      SCOPED_TRACE(testing::Message() << variant.dark << ", radio " << radio);
      const auto mark = [&](ControlStateFlags flags) {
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
            variant.dark);
      };
      const ControlStateFlags on = ControlState::activated;
      EXPECT_TRUE(is_near(mark({}).at(7, 7), variant.paper));
      EXPECT_TRUE(is_near(mark({}).at(7, 0), variant.ink, 60));
      EXPECT_TRUE(is_near(mark({}).at(7, 2), variant.paper, 30));
      EXPECT_TRUE(is_near(mark(on).at(7, 7), variant.ink));
      EXPECT_TRUE(is_near(mark(on).at(7, 2), variant.ink));
      const test::Image marked = mark(on | ControlState::hover);
      EXPECT_TRUE(is_near(marked.at(7, 7), variant.ink));
      EXPECT_TRUE(is_near(marked.at(7, 1), variant.paper, 60));
      EXPECT_TRUE(
          is_near(mark(ControlState::focused).at(7, 2), variant.ink, 60));
      if (!radio) {
        EXPECT_TRUE(
            is_near(mark(ControlState::partially_activated).at(7, 7), gray));
      }
    }
  }
}

TEST(AthenaLookTest, DrawsTheIconOfAToolButton) {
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

TEST(AthenaLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 34 x 16, off and on.
  // Success criteria: off, a gray thumb is in the left half on paper; on, a
  //   thumb of paper is in the right half on ink.
  // Why it matters: NewGUI has this control and Athena has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(34, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(17, 0), black));
  EXPECT_TRUE(is_near(off.at(10, 8), gray));
  EXPECT_TRUE(is_near(off.at(25, 8), white));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(10, 8), black));
  EXPECT_TRUE(is_near(on.at(25, 8), white));
  EXPECT_TRUE(is_near(on.at(32, 8), black));
}

TEST(AthenaLookTest, FillsBarsUpToTheirPosition) {
  // What is tested: a progress bar of 100 x 16 filled to 40; a slider's bar of
  //   100 x 15 with one color, and with two at 40 percent, horizontal and
  //   vertical.
  // Success criteria: a border of ink with a pixel of paper within; the
  // progress
  //   bar has the given color before the position and paper after it; the
  //   slider's groove has one color unless the application gives two, and fills
  //   from below when vertical.
  // Why it matters: a bar's only message is where the color ends.
  const test::Image progress =
      drawn(100, 16,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_status_bar(context, rect, {}, color(0x808080), 40);
            });
  EXPECT_TRUE(is_near(progress.at(20, 0), black));
  EXPECT_TRUE(is_near(progress.at(20, 1), white));
  EXPECT_TRUE(is_near(progress.at(20, 2), gray));
  EXPECT_TRUE(is_near(progress.at(39, 8), gray));
  EXPECT_TRUE(is_near(progress.at(40, 8), white));
  EXPECT_TRUE(is_near(progress.at(60, 15), black));

  const auto slider = [](layout::Orientation orientation, bool filled) {
    const bool horizontal = orientation == layout::Orientation::horizontal;
    return drawn(horizontal ? 100 : 15, horizontal ? 15 : 100,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   const gfx::Color bar =
                       look.slider_bar_color(context.palette, {});
                   look.draw_slider_bar(context, rect, {},
                                        filled ? color(0x00FF00) : bar, bar,
                                        0.4F, {}, orientation);
                 });
  };
  const Rgba8 fill = rgb(0x00FF00);
  const auto across = layout::Orientation::horizontal;
  const auto upright = layout::Orientation::vertical;
  EXPECT_TRUE(is_near(slider(across, false).at(0, 7), black));
  EXPECT_TRUE(is_near(slider(across, false).at(20, 7), white));
  EXPECT_TRUE(is_near(slider(across, false).at(60, 7), white));
  EXPECT_TRUE(is_near(slider(across, true).at(20, 7), fill));
  EXPECT_TRUE(is_near(slider(across, true).at(60, 7), white));
  EXPECT_TRUE(is_near(slider(upright, true).at(7, 80), fill));
  EXPECT_TRUE(is_near(slider(upright, true).at(7, 40), white));
}

TEST(AthenaLookTest, SliderThumbsStandAcrossTheBar) {
  // What is tested: the size of a slider's thumb, horizontal and vertical, and
  //   the thumb drawn at rest, with the focus and disabled.
  // Success criteria: longer across the bar than along it; gray with a border
  //   of a pixel, of three with the focus; lighter when disabled.
  // Why it matters: the thumb is what one takes; the focus tells whether the
  //   arrow keys will move it.
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto look = athenalook::create_athena_look();
  for (const auto orientation :
       {layout::Orientation::horizontal, layout::Orientation::vertical}) {
    const auto size = look->slider_thumb_size(system, orientation);
    if (!size.has_value()) {
      FAIL() << "the look names no size";
    }
    EXPECT_EQ(size->w < size->h,
              orientation == layout::Orientation::horizontal);
  }
  const auto thumb = [](ControlStateFlags flags) {
    return drawn(12, 20,
                 [flags](const look::ControlLook& given,
                         look::DrawContext& context, gfx::Rect& rect) {
                   given.draw_slider_thumb(context, rect, {}, flags,
                                           layout::Orientation::horizontal);
                 });
  };
  EXPECT_TRUE(is_near(thumb({}).at(0, 10), black));
  EXPECT_TRUE(is_near(thumb({}).at(1, 10), gray));
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(2, 10), black));
  EXPECT_TRUE(is_near(thumb(ControlState::focused).at(6, 10), gray));
  EXPECT_TRUE(is_near(thumb(ControlState::disabled).at(6, 10), rgb(0xBFBFBF)));
}

TEST(AthenaLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: boxes with a border of a pixel, 2 from the ends of their
  //   area; the selected one reaches the bar's outer edge, the other begins 2
  //   lower; the page's border goes on below the other tab and not below the
  //   selected one.
  // Why it matters: tabs can be at any side of their page; a line at the wrong
  //   side would close the selected tab.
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
      EXPECT_TRUE(is_near(at_depth(image, 0, 20), selected ? black : white));
      EXPECT_TRUE(is_near(at_depth(image, 2, 20), selected ? white : black));
      EXPECT_TRUE(is_near(at_depth(image, 20, 0), white));
      EXPECT_TRUE(is_near(at_depth(image, 20, 2), black));
      EXPECT_TRUE(is_near(at_depth(image, 20, 20), white));
      EXPECT_TRUE(is_near(at_depth(image, 20, 37), black));
      EXPECT_TRUE(is_near(at_depth(image, 20, 39), white));
      EXPECT_TRUE(is_near(at_depth(image, 39, 0), black));
      EXPECT_TRUE(is_near(at_depth(image, 39, 20), selected ? white : black));
    }
  }
}

TEST(AthenaLookTest, DrawsTheScrollBarWithoutArrows) {
  // What is tested: a scroll bar of 15 x 100 and one of 100 x 15 with a thumb
  //   from 20 to 60, at rest and with nothing to scroll; whether the look has
  //   buttons at the ends; such a button, for applications that draw one.
  // Success criteria: a border of ink, a gray thumb a pixel of paper away from
  //   it; no thumb with nothing to scroll; no buttons; a pressed one is filled.
  // Why it matters: a thumb over a bar that does nothing would mislead.
  const auto bar = [](layout::Orientation orientation,
                      ControlStateFlags flags) {
    const bool upright = orientation == layout::Orientation::vertical;
    return drawn(
        upright ? 15 : 100, upright ? 100 : 15,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{0, 20, 15, 60} : gfx::Rect{20, 0, 60, 15};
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
  expect_at(0, 10, black);
  expect_at(7, 10, white);
  expect_at(14, 10, black);
  expect_at(0, 40, black);
  expect_at(1, 40, white);
  expect_at(2, 40, gray);
  expect_at(12, 40, gray);
  expect_at(13, 40, white);
  expect_at(7, 19, white);
  expect_at(7, 20, gray);
  expect_at(7, 59, gray);
  expect_at(7, 60, white);
  const test::Image idle =
      bar(layout::Orientation::vertical, ControlState::disabled);
  EXPECT_TRUE(is_near(idle.at(7, 40), white));
  EXPECT_TRUE(is_near(idle.at(0, 40), gray));
  EXPECT_FALSE(athenalook::create_athena_look()->has_scroll_bar_arrows());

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
  EXPECT_TRUE(is_near(end(true).at(2, 2), black));
  EXPECT_TRUE(is_near(end(true).at(7, 8), white));
}

TEST(AthenaLookTest, InvertsSelectedMenuItems) {
  // What is tested: a menu bar of 60 x 28 with an open title; a menu of 66 x 70
  //   with a selected item of 26, the mark of an item and the arrows of one
  //   with a submenu, selected and not; the room for a shadow; both variants.
  // Success criteria: a line below the bar and one around the menu; the title
  //   and the item are filled with ink from edge to edge; mark and arrow have
  //   the color of the text they stand beside; there is no shadow.
  // Why it matters: the selected item is what a click chooses; an arrow in the
  //   color of the item would vanish.
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    const Rgba8 ink = variant.ink;
    const Rgba8 paper = variant.paper;
    const test::Image bar = drawn(
        60, 28,
        [](const look::ControlLook& look, look::DrawContext& context,
           gfx::Rect& rect) {
          look.draw_menu_bar_background(context, rect, {}, {});
          gfx::Rect title{4, 2, 40, 26};
          look.draw_menu_bar_item_background(context, title, {},
                                             ControlState::activated);
        },
        variant.dark);
    EXPECT_TRUE(is_near(bar.at(50, 0), paper));
    EXPECT_TRUE(is_near(bar.at(50, 27), ink));
    EXPECT_TRUE(is_near(bar.at(4, 2), ink));

    constexpr float menu_tint = 0.75F;  // of widgets::MenuItem
    const test::Image menu = drawn(
        66, 70,
        [](const look::ControlLook& look, look::DrawContext& context,
           gfx::Rect& rect) {
          const gfx::Color text =
              context.palette.get(ColorRole::menu_item_text);
          const gfx::Color selected =
              context.palette.get(ColorRole::menu_selected_item_text);
          look.draw_menu_background(context, rect, {}, {});
          gfx::Rect item{1, 1, 65, 27};
          look.draw_menu_item_background(context, item, {},
                                         ControlState::activated);
          gfx::Rect arrow{44, 1, 60, 27};
          look.draw_arrow_shape(context, arrow, selected,
                                look::ArrowDirection::right, {}, menu_tint);
          look.draw_menu_item_mark(context, {1, 40, 21, 66}, text, {});
          arrow = {44, 40, 60, 66};
          look.draw_arrow_shape(context, arrow, text,
                                look::ArrowDirection::right, {}, menu_tint);
        },
        variant.dark);
    EXPECT_TRUE(is_near(menu.at(0, 35), ink));
    EXPECT_TRUE(is_near(menu.at(65, 35), ink));
    EXPECT_TRUE(is_near(menu.at(33, 35), paper));
    EXPECT_TRUE(is_near(menu.at(1, 1), ink));
    EXPECT_TRUE(is_near(menu.at(33, 26), ink));
    EXPECT_TRUE(is_near(menu.at(51, 14), paper));
    EXPECT_TRUE(is_near(menu.at(51, 53), ink));
    int marked = 0;
    for (std::int32_t y = 40; y < 66; y++) {
      for (std::int32_t x = 2; x < 20; x++) {
        marked += is_near(menu.at(x, y), ink, 60) ? 1 : 0;
      }
    }
    EXPECT_GT(marked, 6);
    EXPECT_LT(marked, 80);
  }
  EXPECT_EQ(athenalook::create_athena_look()->menu_bar_item_text_color(
                athenalook::athena_palette(false)),
            color(0xFFFFFF));
  EXPECT_EQ(athenalook::create_athena_look()->menu_shadow_insets(),
            look::Insets{});
}

TEST(AthenaLookTest, DropDownsAreBoxesWithATriangle) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 30 at rest, under
  //   the mouse, pressed and disabled: border, surface and the sign at its
  //   right.
  // Success criteria: a button's border; the surface stays paper when pressed;
  //   the triangle is ink, gray when disabled.
  // Why it matters: NewGUI writes its text in the menus' color, which could not
  //   be read on a filled button.
  const auto field = [](ControlStateFlags flags) {
    return drawn(80, 30,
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
    for (std::int32_t y = 5; y < 25; y++) {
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
  EXPECT_TRUE(is_near(field(ControlState::hover).at(40, 2), black));
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(20, 15), white));
  const test::Image disabled = field(ControlState::disabled);
  EXPECT_EQ(count(disabled, black), 0);
  EXPECT_GT(count(disabled, gray), 10);
}

TEST(AthenaLookTest, SpinnerButtonsLieBesideTheField) {
  // What is tested: a spinner's button of 20 x 28 at rest, pressed as NewGUI's
  //   spinner says it (activated) and as other controls do (clicked), and
  //   disabled.
  // Success criteria: paper behind a line of ink; both ways of pressing give
  // the
  //   same light gray, on which the sign's ink can be seen; the sign's area is
  //   what is right of the line.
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
  const Rgba8 pressed = rgb(0xBFBFBF);
  const test::Image rest = spinner({});
  EXPECT_TRUE(is_near(rest.at(0, 14), black));
  EXPECT_TRUE(is_near(rest.at(10, 14), white));
  EXPECT_EQ(sign, (gfx::Rect{1, 0, 20, 28}));
  EXPECT_TRUE(is_near(spinner(ControlState::activated).at(10, 14), pressed));
  EXPECT_TRUE(is_near(spinner(ControlState::clicked).at(10, 14), pressed));
  EXPECT_TRUE(is_near(spinner(ControlState::disabled).at(0, 14), gray));
  EXPECT_TRUE(is_near(spinner(ControlState::disabled).at(10, 14), white));
}

TEST(AthenaLookTest, FramesTextFields) {
  // What is tested: the frame of a text field of 100 x 34 in its states and
  // both
  //   variants, and the backgrounds the look names for its text and for
  //   selected text.
  // Success criteria: a border of a pixel, which the mouse does not change; of
  //   three with the focus, and red when invalid; paper inside, which is also
  //   the text's background; the selection is neither paper nor ink.
  // Why it matters: the text view paints its own background over the frame's;
  //   NewGUI keeps the color of selected text, which would vanish on ink.
  const auto look = athenalook::create_athena_look();
  for (const Variant& variant : variants) {
    SCOPED_TRACE(variant.dark);
    struct Case {
      const char* name;
      ControlStateFlags flags;
      Rgba8 border{};
      bool wide = false;
    };
    const Rgba8 red = rgb(variant.dark ? 0xFF6060 : 0xA00000);
    const std::vector<Case> cases{
        {.name = "rest", .flags = {}, .border = variant.ink, .wide = false},
        {.name = "hover",
         .flags = ControlState::hover,
         .border = variant.ink,
         .wide = false},
        {.name = "focus",
         .flags = ControlState::focused,
         .border = variant.ink,
         .wide = true},
        {.name = "disabled",
         .flags = ControlState::disabled,
         .border = gray,
         .wide = false},
        {.name = "invalid",
         .flags = ControlState::invalid,
         .border = red,
         .wide = true}};
    const look::Palette palette = athenalook::athena_palette(variant.dark);
    const gfx::Color panel = palette.get(ColorRole::panel_background);
    for (const Case& check : cases) {
      SCOPED_TRACE(check.name);
      const test::Image image = drawn(
          100, 34,
          [&](const look::ControlLook& given, look::DrawContext& context,
              gfx::Rect& rect) {
            given.draw_text_control_border(context, rect, panel, check.flags);
          },
          variant.dark);
      const Rgba8 second = check.wide ? check.border : variant.paper;
      EXPECT_TRUE(is_near(image.at(50, 0), check.border));
      EXPECT_TRUE(is_near(image.at(50, 1), second));
      EXPECT_TRUE(is_near(image.at(2, 17), second));
      EXPECT_TRUE(is_near(image.at(50, 33), check.border));
      EXPECT_TRUE(is_near(image.at(50, 17), variant.paper));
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
    EXPECT_TRUE(is_near(pixel(*selection), variant.tint));
  }
}

TEST(AthenaLookTest, FramesGroupsAndLists) {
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
  EXPECT_TRUE(is_near(list(ControlState::focused).at(30, 0), rgb(0x22AA99)));
}

TEST(AthenaLookTest, SplittersHaveAGrip) {
  // What is tested: the splitter of a split view beside each other, 9 x 100,
  // and
  //   of one above each other, 100 x 9.
  // Success criteria: a line of ink from end to end, and a black square of 8,
  // 10
  //   from the lower or the right end.
  // Why it matters: the square is what one pulls in Athena; the line alone
  // looks
  //   like a separator that cannot be moved.
  const auto splitter = [](bool beside) {
    return drawn(beside ? 9 : 100, beside ? 100 : 9,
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
    EXPECT_TRUE(is_near(upright.at(4, along), black));
    EXPECT_TRUE(is_near(across.at(along, 4), black));
    const Rgba8 beside = along >= 82 && along < 90 ? black : white;
    EXPECT_TRUE(is_near(upright.at(2, along), beside));
    EXPECT_TRUE(is_near(across.at(along, 2), beside));
  }
}

TEST(AthenaLookTest, LabelsHaveOneWeightAndTheSystemsFont) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: no label is bold, the titles have the color of the ink;
  // the look wants
  //   the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = athenalook::create_athena_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(look->column_title_text_color(athenalook::athena_palette(false)),
            color(0x000000));
  EXPECT_EQ(look->column_title_text_color(athenalook::athena_palette(true)),
            color(0xFFFFFF));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(AthenaLookTest, InvertsSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected and under
  //   the mouse, the color of its text, and the background of the list, in both
  //   variants.
  // Success criteria: a selected row is ink from edge to edge with text in the
  //   color of the paper; the mouse marks nothing; every list is paper, the
  //   sidebars too.
  // Why it matters: the selection is what the next command acts on; text in the
  //   color of the row could not be read.
  const auto look = athenalook::create_athena_look();
  const ControlStateFlags selected = ControlState::activated;
  for (const Variant& variant : variants) {
    const look::Palette palette = athenalook::athena_palette(variant.dark);
    const gfx::Color paper = palette.get(ColorRole::panel_background);
    const gfx::Color ink = palette.get(ColorRole::panel_text);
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
      EXPECT_TRUE(is_near(row(selected).at(0, 0), variant.ink));
      EXPECT_TRUE(is_near(row(selected).at(99, 21), variant.ink));
      EXPECT_TRUE(is_near(row(ControlState::hover).at(50, 10), variant.paper));
      EXPECT_EQ(look->list_item_text_color(palette, selected, kind), paper);
      EXPECT_EQ(look->list_item_text_color(palette, {}, kind), ink);
      EXPECT_EQ(look->list_background(palette, kind), paper);
    }
  }
}

TEST(AthenaLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: a line of the font and 6, 8 and 12 pixels for buttons,
  //   drop-downs and tabs; 14 and 34 x 16 times the font's size over 10 pt,
  //   rounded, for the signs; a text field has room for its line inside the
  //   wide border.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = athenalook::create_athena_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float line = std::ceil(font.ascent + font.descent + font.leading);
  const float factor =
      system.font_size(text::FontRole::plain) / (10.0F * 96 / 72);
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), line + 6);
  EXPECT_EQ(height(look::ControlKind::menu_field), line + 8);
  EXPECT_EQ(height(look::ControlKind::tab_bar), line + 12);
  EXPECT_EQ(height(look::ControlKind::check_box), std::round(14 * factor));
  EXPECT_EQ(look->switch_size(system),
            (gfx::Size{std::round(34 * factor), std::round(16 * factor)}));

  const look::Insets insets = look->text_control_insets(system);
  EXPECT_GE(insets.top, 3);
  EXPECT_GE(
      height(look::ControlKind::text_control) - insets.top - insets.bottom,
      std::ceil(font.ascent + font.descent));
}

TEST(AthenaLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = athenalook::create_athena_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = athenalook::athena_palette(false);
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
