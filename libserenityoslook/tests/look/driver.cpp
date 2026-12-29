// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libserenityoslook/serenityos_look.hpp>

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
  const look::Palette palette = serenityoslook::serenityos_palette(false);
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
  draw(*serenityoslook::create_serenityos_look(), context, rect);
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
  return drawn(80, 22,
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

TEST(SerenityOsLookTest, RegistersOnceUnderItsId) {
  // What is tested: register_serenityos_look() twice in one registry, and
  // find()
  //   for a backend with the core profile only.
  // Success criteria: the first call succeeds, the second is refused with
  //   already_exists, and the look found has the id "serenityos",
  //   the name "SerenityOS" and conformance level C1.
  // Why it matters: applications name the look by its id; at a higher level
  //   the registry would refuse it on a simple backend and fall back to
  //   another look without a word.
  look::LookRegistry registry;
  ASSERT_TRUE(serenityoslook::register_serenityos_look(registry).has_value());
  const auto again = serenityoslook::register_serenityos_look(registry);
  if (again.has_value()) {
    FAIL() << "registered twice";
  }
  EXPECT_EQ(again.error().code, ErrorCode::already_exists);

  const auto found =
      registry.find(serenityoslook::serenityos_look_id, gfx::extension::Caps{});
  if (!found.has_value()) {
    FAIL() << found.error().message;
  }
  const look::LookInfo info = (*found)->info();
  EXPECT_EQ(info.id, "serenityos");
  EXPECT_EQ(info.display_name, "SerenityOS");
  EXPECT_EQ(info.required, look::ConformanceLevel::c1);
}

TEST(SerenityOsLookTest, SuppliesTheColorsOfTheSchemes) {
  // What is tested: serenityos_palette() without an accent, light and
  //   dark, and
  //   ControlLook::colors().
  // Success criteria: the measured colors of windows, fields, menus, lists,
  //   selections, title bars and tool tips; the look supplies the same palette.
  // Why it matters: what applications draw themselves takes these colors.
  const look::Palette palette = serenityoslook::serenityos_palette(false);
  struct Expected {
    ColorRole role;
    std::uint32_t color;
  };
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0xD4D0C8},
        Expected{.role = ColorRole::panel_text, .color = 0x000000},
        Expected{.role = ColorRole::document_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x84351A},
        Expected{.role = ColorRole::list_selected_item_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_background, .color = 0xFFFFFF},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0xD2C0B6},
        Expected{.role = ColorRole::status_bar, .color = 0x6E2209},
        Expected{.role = ColorRole::window_tab, .color = 0x6E2209},
        Expected{.role = ColorRole::window_text, .color = 0xFFFFFF},
        Expected{.role = ColorRole::window_inactive_tab, .color = 0x808080},
        Expected{.role = ColorRole::window_inactive_text, .color = 0xD5D0C7},
        Expected{.role = ColorRole::tool_tip_background, .color = 0xFFFFE1}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(palette.get(check.role)), rgb(check.color)));
  }
  const look::Palette dark = serenityoslook::serenityos_palette(true);
  for (const Expected& check :
       {Expected{.role = ColorRole::panel_background, .color = 0x323232},
        Expected{.role = ColorRole::control_background, .color = 0x555555},
        Expected{.role = ColorRole::document_background, .color = 0x424242},
        Expected{.role = ColorRole::menu_background, .color = 0x444444},
        Expected{.role = ColorRole::menu_selected_background,
                 .color = 0x666666},
        Expected{.role = ColorRole::list_selected_background,
                 .color = 0x14141A},
        Expected{.role = ColorRole::window_tab, .color = 0x3D3D4F},
        Expected{.role = ColorRole::link_text, .color = 0x8888CC}}) {
    SCOPED_TRACE(static_cast<int>(check.role));
    EXPECT_TRUE(is_near(pixel(dark.get(check.role)), rgb(check.color)));
  }
  const auto supplied =
      serenityoslook::create_serenityos_look()->colors(false, std::nullopt);
  if (!supplied.has_value()) {
    FAIL() << "the look supplies no palette";
  }
  for (int i = 0; i <= static_cast<int>(ColorRole::failure); i++) {
    const auto role = static_cast<ColorRole>(i);
    EXPECT_EQ(supplied->get(role), palette.get(role)) << i;
  }
}

TEST(SerenityOsLookTest, HasReadableDarkColors) {
  // What is tested: every text of the dark palette on what it stands on.
  // // Success criteria: lighter text with a contrast of 4.5 : 1, which the
  //   accessibility guidelines (WCAG 2) ask of text; 3 : 1 for links, errors
  //   and the titles of inactive windows, as in SerenityOS.
  // Why it matters: two colors that are fine alone can be unreadable together.
  const look::Palette palette = serenityoslook::serenityos_palette(true);
  const auto luminance = [&palette](ColorRole role) {
    const auto linear = [](float value) {
      return value <= 0.04045F ? value / 12.92F
                               : std::pow((value + 0.055F) / 1.055F, 2.4F);
    };
    const gfx::Color given = palette.get(role);
    return (0.2126F * linear(given.r)) + (0.7152F * linear(given.g)) +
           (0.0722F * linear(given.b));
  };
  struct Pair {
    ColorRole text = ColorRole::panel_text;
    ColorRole below = ColorRole::panel_background;
    float contrast = 4.5F;
  };
  for (const auto& [text, below, contrast] :
       {Pair{.text = ColorRole::panel_text,
             .below = ColorRole::panel_background},
        Pair{.text = ColorRole::control_text,
             .below = ColorRole::control_background},
        Pair{.text = ColorRole::document_text,
             .below = ColorRole::document_background},
        Pair{.text = ColorRole::list_item_text,
             .below = ColorRole::list_background},
        Pair{.text = ColorRole::menu_item_text,
             .below = ColorRole::menu_background},
        Pair{.text = ColorRole::menu_selected_item_text,
             .below = ColorRole::menu_selected_background},
        Pair{.text = ColorRole::list_selected_item_text,
             .below = ColorRole::list_selected_background},
        Pair{.text = ColorRole::link_text,
             .below = ColorRole::document_background,
             .contrast = 3},
        Pair{.text = ColorRole::failure,
             .below = ColorRole::document_background,
             .contrast = 3},
        Pair{.text = ColorRole::window_inactive_text,
             .below = ColorRole::window_inactive_tab,
             .contrast = 3}}) {
    SCOPED_TRACE(static_cast<int>(text));
    EXPECT_GT(luminance(text), luminance(below));
    EXPECT_GE((luminance(text) + 0.05F) / (luminance(below) + 0.05F), contrast);
  }
}

TEST(SerenityOsLookTest, FollowsAnotherAccent) {
  // What is tested: serenityos_palette() with a green accent, with a
  //   yellow one and with an invalid one.
  // Success criteria: the title bar and what is selected are the green, an item
  //   of a menu a light tone of it, windows and menus stay; text on the yellow
  //   is black; the invalid color (a NaN) gives the brown of SerenityOS.
  // Why it matters: white text on yellow could not be read, a NaN would draw
  //   nothing.
  const gfx::Color accent = color(0x3A9104);
  const look::Palette own = serenityoslook::serenityos_palette(false);
  const look::Palette palette =
      serenityoslook::serenityos_palette(false, accent);
  for (const ColorRole role :
       {ColorRole::window_tab, ColorRole::list_selected_background,
        ColorRole::status_bar}) {
    EXPECT_EQ(palette.get(role), accent) << static_cast<int>(role);
  }
  EXPECT_EQ(palette.get(ColorRole::window_text), color(0xFFFFFF));
  const gfx::Color item = palette.get(ColorRole::menu_selected_background);
  EXPECT_GT(item.g, item.r);
  EXPECT_GT(item.r, 0.7F);
  for (const ColorRole role :
       {ColorRole::panel_background, ColorRole::menu_background}) {
    EXPECT_EQ(palette.get(role), own.get(role)) << static_cast<int>(role);
  }
  EXPECT_EQ(serenityoslook::serenityos_palette(false, color(0xF9E440))
                .get(ColorRole::list_selected_item_text),
            color(0x000000));

  const gfx::Color broken{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1};
  EXPECT_EQ(serenityoslook::serenityos_palette(false, broken)
                .get(ColorRole::window_tab),
            color(0x6E2209));
}

TEST(SerenityOsLookTest, DrawsButtonsAsMeasured) {
  // What is tested: a button of 80 x 22 in every state: both lines of its edge
  //   above, at the left, at the right and below, and the surface.
  // Success criteria: the measured colors: one white line above and at the
  // left,
  //   two grays at the right and below, which have the corners; the other way
  //   round when pressed; lighter under the mouse and when on; a dark line
  //   around the default button and the one with the focus.
  // Why it matters: the edges are all that tells a button from the window, and
  //   whether it is down.
  struct Case {
    const char* name;
    ControlStateFlags flags;
    bool sunken = false;
    std::uint32_t inside = 0xD4D0C8;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "hover", .flags = ControlState::hover, .inside = 0xE3DFDB},
      {.name = "disabled", .flags = ControlState::disabled},
      {.name = "disabled under the mouse",
       .flags = ControlState::disabled | ControlState::hover},
      {.name = "pressed",
       .flags = ControlState::clicked | ControlState::hover,
       .sunken = true,
       .inside = 0xE3DFDB},
      {.name = "on",
       .flags = ControlState::activated,
       .sunken = true,
       .inside = 0xEAE8E4}};
  for (const Case& check : cases) {
    SCOPED_TRACE(check.name);
    const test::Image image = button(check.flags);
    const Rgba8 upper = rgb(check.sunken ? 0x404040 : 0xFFFFFF);
    const Rgba8 lower = rgb(check.sunken ? 0xFFFFFF : 0x404040);
    EXPECT_TRUE(is_near(image.at(40, 0), upper));
    EXPECT_TRUE(is_near(image.at(0, 11), upper));
    EXPECT_TRUE(is_near(image.at(79, 11), lower));
    EXPECT_TRUE(is_near(image.at(40, 21), lower));
    EXPECT_TRUE(
        is_near(image.at(40, 1), rgb(check.sunken ? 0x808080 : check.inside)));
    EXPECT_TRUE(
        is_near(image.at(40, 20), rgb(check.sunken ? 0xD4D0C8 : 0x808080)));
    EXPECT_TRUE(is_near(image.at(40, 11), rgb(check.inside)));
    // the corners two edges share
    EXPECT_TRUE(is_near(image.at(79, 0), lower));
    EXPECT_TRUE(is_near(image.at(0, 21), lower));
  }

  for (const ControlState state :
       {ControlState::default_button, ControlState::focused}) {
    SCOPED_TRACE(static_cast<unsigned>(state));
    const test::Image lined = button(state);
    EXPECT_TRUE(is_near(lined.at(40, 0), rgb(0x404040)));
    EXPECT_TRUE(is_near(lined.at(40, 1), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(lined.at(40, 19), rgb(0x808080)));
    EXPECT_TRUE(is_near(lined.at(40, 20), rgb(0x404040)));
    EXPECT_TRUE(is_near(lined.at(40, 21), rgb(0x404040)));
  }
}

TEST(SerenityOsLookTest, DotsTheFocus) {
  // What is tested: a button with the focus, and one that is disabled too.
  // Success criteria: every other pixel four inside its sides is gray; nothing
  // on
  //   the disabled one.
  // Why it matters: who works with the keyboard sees by it alone where a key
  //   goes.
  const test::Image focused = button(ControlState::focused);
  EXPECT_TRUE(is_near(focused.at(4, 4), rgb(0x909090)));
  EXPECT_TRUE(is_near(focused.at(5, 4), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(focused.at(6, 4), rgb(0x909090)));
  EXPECT_TRUE(is_near(focused.at(4, 6), rgb(0x909090)));
  EXPECT_TRUE(is_near(focused.at(3, 3), rgb(0xD4D0C8)));
  EXPECT_TRUE(
      is_near(button(ControlState::focused | ControlState::disabled).at(4, 4),
              rgb(0xD4D0C8)));
}

TEST(SerenityOsLookTest, FlatButtonsShowUnderTheMouse) {
  // What is tested: a flat button at rest, disabled under the mouse, under the
  //   mouse and pressed.
  // Success criteria: nothing in the first two cases, one line of light above,
  //   a pixel inside, under the mouse, one in the shade when pressed.
  // Why it matters: tool bars are made of them; one that shows no answer to
  //   the mouse looks like a picture.
  const ControlStateFlags flat = ControlState::flat;
  const Rgba8 window = rgb(0xD4D0C8);
  EXPECT_TRUE(is_near(button(flat).at(40, 1), window));
  EXPECT_TRUE(is_near(
      button(flat | ControlState::hover | ControlState::disabled).at(40, 1),
      window));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::hover).at(40, 1), rgb(0xFFFFFF)));
  EXPECT_TRUE(
      is_near(button(flat | ControlState::clicked).at(40, 1), rgb(0x808080)));
}

TEST(SerenityOsLookTest, MarksCheckBoxesAndRadioButtons) {
  // What is tested: both controls in a square of 17, off, on, between on and
  //   off, pressed and disabled: their edges and their middle.
  // Success criteria: a sunken edge around white; a black sign when on, a gray
  //   one on gray between on and off and when disabled; white inside while
  //   pressed too, as in SerenityOS.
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
  // the box lies 2 inside the square; its sign crosses (7, 10)
  const test::Image off_box = mark(false, {});
  EXPECT_TRUE(is_near(off_box.at(8, 2), rgb(0x808080)));
  EXPECT_TRUE(is_near(off_box.at(8, 3), rgb(0x404040)));
  EXPECT_TRUE(is_near(off_box.at(7, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(off_box.at(8, 14), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mark(false, on).at(7, 10), rgb(0x000000)));
  EXPECT_TRUE(is_near(mark(false, on).at(4, 4), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mark(false, ControlState::partially_activated).at(7, 10),
                      rgb(0x808080)));
  EXPECT_TRUE(is_near(mark(false, ControlState::partially_activated).at(4, 4),
                      rgb(0xEAE8E4)));
  EXPECT_TRUE(is_near(mark(false, on | ControlState::disabled).at(7, 10),
                      rgb(0x808080)));
  EXPECT_TRUE(
      is_near(mark(false, ControlState::clicked).at(7, 10), rgb(0xFFFFFF)));

  EXPECT_TRUE(is_near(mark(true, {}).at(8, 8), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(mark(true, on).at(8, 8), rgb(0x000000)));
  EXPECT_TRUE(is_near(mark(true, on).at(5, 8), rgb(0xFFFFFF)));
  EXPECT_TRUE(
      is_near(mark(true, on | ControlState::disabled).at(8, 8), rgb(0x808080)));
  EXPECT_TRUE(
      is_near(mark(true, ControlState::focused).at(0, 0), rgb(0x909090)));
}

TEST(SerenityOsLookTest, EmbossesDisabledLabels) {
  // What is tested: a label drawn by each of the four ways a look has, enabled
  //   and disabled, and a disabled one with an icon.
  // Success criteria: once in the text's color when enabled; when disabled
  //   white first and then gray, a pixel to the upper left of it; with an icon
  //   gray alone.
  // Why it matters: it is how SerenityOS says that a control cannot be used; an
  //   icon drawn twice would be blurred.
  struct Written {
    Rgba8 color;
    gfx::Point origin;
  };
  const OneGlyphText text;
  const look::Palette palette = serenityoslook::serenityos_palette(false);
  const gfx::Color ink = palette.get(ColorRole::panel_text);
  const gfx::Color base = palette.get(ColorRole::panel_background);
  const layout::Alignment middle{
      .horizontal = layout::HorizontalAlignment::center,
      .vertical = layout::VerticalAlignment::middle};
  const auto look = serenityoslook::create_serenityos_look();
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
    EXPECT_TRUE(is_near(disabled[1].color, rgb(0x808080)));
    EXPECT_EQ(disabled[0].origin.x, disabled[1].origin.x + 1);
    EXPECT_EQ(disabled[0].origin.y, disabled[1].origin.y + 1);
  }
  const std::vector<Written> with_icon = written(4, ControlState::disabled);
  ASSERT_EQ(with_icon.size(), 1U);
  EXPECT_TRUE(is_near(with_icon[0].color, rgb(0x808080)));
}

TEST(SerenityOsLookTest, DrawsTheIconOfAToolButton) {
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
  EXPECT_TRUE(is_near(tool.at(1, 1), rgb(0xD4D0C8)));
  EXPECT_TRUE(images.release(*icon).has_value());
}

TEST(SerenityOsLookTest, SwitchesMoveTheirThumb) {
  // What is tested: a switch of 34 x 16, off and on.
  // Success criteria: off, the raised thumb is the left half and the field
  //   beside it white; on, the thumb is the right half and the field brown.
  // Why it matters: NewGUI has this control and SerenityOS has not; it must be
  //   understood without the original.
  const auto toggle = [](ControlStateFlags flags) {
    return drawn(34, 16,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_switch(context, rect, {}, flags);
                 });
  };
  const test::Image off = toggle({});
  EXPECT_TRUE(is_near(off.at(9, 8), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(off.at(25, 8), rgb(0xFFFFFF)));
  const test::Image on = toggle(ControlState::activated);
  EXPECT_TRUE(is_near(on.at(9, 8), rgb(0x84351A)));
  EXPECT_TRUE(is_near(on.at(25, 8), rgb(0xD4D0C8)));
}

TEST(SerenityOsLookTest, UncoversTheColorsOfAProgressBar) {
  // What is tested: a progress bar of 100 x 22 filled to 40, and one filled to
  //   its end.
  // Success criteria: a field's edge; the measured colors, which go on over the
  //   whole bar and not only over what is filled, then the field's white.
  // Why it matters: the same place has the same color however far it is; a
  //   gradient squeezed into the filled part would change while it runs.
  const auto progress = [](float position) {
    return drawn(100, 22,
                 [position](const look::ControlLook& look,
                            look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_status_bar(context, rect, {}, color(0x6E2209),
                                        position);
                 });
  };
  const test::Image part = progress(40);
  EXPECT_TRUE(is_near(part.at(20, 0), rgb(0x808080)));
  EXPECT_TRUE(is_near(part.at(20, 1), rgb(0x404040)));
  EXPECT_TRUE(is_near(part.at(20, 21), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(part.at(2, 11), rgb(0x6E2209), 3));
  EXPECT_FALSE(is_near(part.at(39, 11), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(part.at(41, 11), rgb(0xFFFFFF)));
  const test::Image full = progress(100);
  EXPECT_TRUE(is_near(full.at(97, 11), rgb(0xF4CA9E), 3));
  EXPECT_EQ(full.at(30, 11), part.at(30, 11));
}

TEST(SerenityOsLookTest, FillsSlidersOnlyWhenAsked) {
  // What is tested: a slider's bar of 100 x 21 with the look's color, and with
  //   another one before the thumb at 40 percent, horizontal and vertical.
  // Success criteria: a gray line in the middle and a white one below; the
  // color shows in it before the position, from below when
  //   vertical.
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
  EXPECT_TRUE(is_near(plain.at(20, 8), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(plain.at(20, 9), rgb(0x808080)));
  EXPECT_TRUE(is_near(plain.at(20, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(plain.at(20, 11), rgb(0xD4D0C8)));
  const test::Image across = slider(true, true);
  EXPECT_TRUE(is_near(across.at(20, 10), rgb(0x00FF00)));
  EXPECT_FALSE(is_near(across.at(60, 10), rgb(0x00FF00)));
  const test::Image upright = slider(false, true);
  EXPECT_TRUE(is_near(upright.at(10, 80), rgb(0x00FF00)));
  EXPECT_FALSE(is_near(upright.at(10, 40), rgb(0x00FF00)));
}

TEST(SerenityOsLookTest, DrawsThumbsAsSmallButtons) {
  // What is tested: a slider's thumb of 8 x 20, horizontal and vertical, at
  //   rest, under the mouse and disabled, and the size the look gives for it.
  // Success criteria: a button that is longer across the bar; lighter under the
  //   mouse, sunken when disabled.
  // Why it matters: it is what one takes hold of.
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto look = serenityoslook::create_serenityos_look();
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
      return drawn(horizontal ? 8 : 20, horizontal ? 20 : 8,
                   [=](const look::ControlLook& given,
                       look::DrawContext& context, gfx::Rect& rect) {
                     given.draw_slider_thumb(context, rect, {}, flags,
                                             orientation);
                   });
    };
    // \a along the bar, \a depth across it
    const auto at = [horizontal](const test::Image& image, std::int32_t along,
                                 std::int32_t depth) {
      return horizontal ? image.at(along, depth) : image.at(depth, along);
    };
    const test::Image thumb = draw({});
    EXPECT_TRUE(is_near(at(thumb, 4, 0), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(at(thumb, 0, 10), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(at(thumb, 4, 10), rgb(0xD4D0C8)));
    EXPECT_TRUE(is_near(at(thumb, 6, 10), rgb(0x808080)));
    EXPECT_TRUE(is_near(at(thumb, 7, 10), rgb(0x404040)));
    EXPECT_TRUE(is_near(at(thumb, 4, 19), rgb(0x404040)));
    EXPECT_TRUE(is_near(at(draw(ControlState::hover), 4, 10), rgb(0xE3DFDB)));
    EXPECT_TRUE(
        is_near(at(draw(ControlState::disabled), 0, 10), rgb(0x404040)));
  }
}

TEST(SerenityOsLookTest, OpensTheSelectedTabToItsPage) {
  // What is tested: the selected and another tab of 40 x 40 at each side of a
  //   tab view, in the bar the look draws.
  // Success criteria: light and dark lines on three sides with the outer
  // corners
  //   cut off; the outer side of the selected one in the accent; the other tab
  //   is 2 lower; the page's edge goes on below it and not below the selected
  //   one.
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
    const Rgba8 window = rgb(0xD4D0C8);
    const bool lit = side == look::Border::top || side == look::Border::left;
    const Rgba8 outer = rgb(lit ? 0xFFFFFF : 0x404040);
    const Rgba8 page = outer;
    for (const bool selected : {true, false}) {
      SCOPED_TRACE(selected);
      const test::Image image = tab(selected);
      const std::int32_t edge = selected ? 0 : 2;
      if (selected) {
        // a dark line, then two that get lighter along the tab
        EXPECT_TRUE(is_near(at_depth(image, 0, 3), rgb(0x553725)));
        EXPECT_TRUE(is_near(at_depth(image, 0, 36), rgb(0x553725)));
        EXPECT_TRUE(is_near(at_depth(image, 1, 2), rgb(0xAB6E4A), 3));
        EXPECT_TRUE(is_near(at_depth(image, 2, 37), rgb(0xFFA56F), 4));
        EXPECT_TRUE(is_near(at_depth(image, 3, 20), window));
      } else {
        EXPECT_TRUE(is_near(at_depth(image, edge, 20), outer));
        EXPECT_TRUE(is_near(at_depth(image, 0, 20), window));
      }
      EXPECT_TRUE(is_near(at_depth(image, edge, 0), window));

      EXPECT_TRUE(is_near(at_depth(image, 20, 0), rgb(0xFFFFFF)));
      EXPECT_TRUE(is_near(at_depth(image, 20, 38), rgb(0x808080)));
      EXPECT_TRUE(is_near(at_depth(image, 20, 39), rgb(0x404040)));
      EXPECT_TRUE(is_near(at_depth(image, lit ? 39 : 38, 20),
                          selected ? window : page));
    }
  }
}

TEST(SerenityOsLookTest, DrawsTheScrollBarWithItsButtons) {
  // What is tested: a scroll bar of 16 x 100 and one of 100 x 16 with a thumb
  //   from 20 to 60, at rest and with nothing to scroll, and a button at its
  //   end in every direction, at rest, pressed and disabled.
  // Success criteria: the light pattern's mean with a raised thumb over the
  //   whole width, none with nothing to scroll; black arrows of 7 x 4 where
  //   SerenityOS has them, a pixel further on a lighter sunken button when
  //   pressed, gray when disabled.
  // Why it matters: a thumb over a bar that does nothing would mislead.
  const auto bar = [](bool upright, ControlStateFlags flags) {
    return drawn(
        upright ? 16 : 100, upright ? 100 : 16,
        [=](const look::ControlLook& look, look::DrawContext& context,
            gfx::Rect& rect) {
          const auto orientation = upright ? layout::Orientation::vertical
                                           : layout::Orientation::horizontal;
          look.draw_scroll_bar_border(context, rect, {}, flags, orientation);
          gfx::Rect thumb =
              upright ? gfx::Rect{0, 20, 16, 60} : gfx::Rect{20, 0, 60, 16};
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
  expect_at(0, 10, 0xEAE8E4);
  expect_at(8, 10, 0xEAE8E4);
  expect_at(0, 40, 0xD4D0C8);
  expect_at(1, 40, 0xFFFFFF);
  expect_at(8, 40, 0xD4D0C8);
  expect_at(14, 40, 0x808080);
  expect_at(15, 40, 0x404040);
  expect_at(8, 59, 0x404040);
  EXPECT_TRUE(
      is_near(bar(true, ControlState::disabled).at(8, 40), rgb(0xEAE8E4)));

  using Direction = look::ArrowDirection;
  const auto end = [](Direction direction, ControlStateFlags flags, bool down) {
    return drawn(16, 16,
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
  for (const Tip& tip : {Tip{.direction = Direction::up, .x = 7, .y = 5},
                         Tip{.direction = Direction::down, .x = 7, .y = 9},
                         Tip{.direction = Direction::left, .x = 5, .y = 7},
                         Tip{.direction = Direction::right, .x = 9, .y = 7}}) {
    SCOPED_TRACE(static_cast<int>(tip.direction));
    const test::Image rest = end(tip.direction, {}, false);
    int count = 0;
    for (std::int32_t y = 0; y < 16; y++) {
      for (std::int32_t x = 0; x < 16; x++) {
        count += is_near(rest.at(x, y), black) ? 1 : 0;
      }
    }
    EXPECT_EQ(count, 16);  // 1, 3, 5 and 7
    EXPECT_TRUE(is_near(rest.at(tip.x, tip.y), black));
    const test::Image pressed = end(tip.direction, {}, true);
    EXPECT_TRUE(is_near(pressed.at(tip.x + 1, tip.y + 1), black));
    EXPECT_TRUE(is_near(pressed.at(8, 0), rgb(0x404040)));
    EXPECT_TRUE(is_near(pressed.at(8, 15), rgb(0xFFFFFF)));
    EXPECT_TRUE(is_near(pressed.at(2, 2), rgb(0xE3DFDB)));
    EXPECT_TRUE(is_near(
        end(tip.direction, ControlState::disabled, true).at(tip.x, tip.y),
        rgb(0x808080)));
  }
  EXPECT_TRUE(
      serenityoslook::create_serenityos_look()->has_scroll_bar_arrows());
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

TEST(SerenityOsLookTest, PointsArrowsWhereAsked) {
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

TEST(SerenityOsLookTest, MarksTheOpenTitleOfAMenuBar) {
  // What is tested: a menu bar of 60 x 20 and an open title in it.
  // Success criteria: the bar has the window's color without an edge; the open
  //   title a sunken line around it and the same color inside.
  // Why it matters: it is the only sign of which title the open menu belongs
  //   to.
  const auto bar = [](bool open) {
    return drawn(60, 20,
                 [open](const look::ControlLook& look,
                        look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_menu_bar_background(context, rect, {}, {});
                   gfx::Rect title{4, 1, 40, 19};
                   if (open) {
                     look.draw_menu_bar_item_background(
                         context, title, {}, ControlState::activated);
                   }
                 });
  };
  EXPECT_TRUE(is_near(bar(false).at(30, 0), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(bar(false).at(30, 19), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(bar(true).at(30, 1), rgb(0x808080)));
  EXPECT_TRUE(is_near(bar(true).at(30, 10), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(bar(true).at(30, 18), rgb(0xFFFFFF)));
}

TEST(SerenityOsLookTest, MarksTheSelectedMenuItem) {
  // What is tested: a menu of 86 x 60 with a selected item of 22, a marked one
  //   and the arrow of one with a submenu; the room for a shadow and the shadow
  //   in light and in dark colors.
  // Success criteria: a black line around white with a stripe in the window's
  //   color at the left; the item in a light tone of the accent with a darker
  //   line around it, over the stripe too; the mark is a check box in the
  //   stripe; the shadow lies around the light menu alone.
  // Why it matters: the selected item is what a click chooses.
  const test::Image image = drawn(
      86, 60,
      [](const look::ControlLook& look, look::DrawContext& context,
         gfx::Rect& rect) {
        look.draw_menu_background(context, rect, {}, {});
        gfx::Rect item{0, 24, 86, 46};
        look.draw_menu_item_background(context, item, {},
                                       ControlState::activated);
        look.draw_menu_item_mark(context, {0, 1, 31, 23}, color(0x000000), {});
        gfx::Rect arrow{64, 24, 80, 46};
        look.draw_arrow_shape(context, arrow, color(0x000000),
                              look::ArrowDirection::right, {}, 1);
      });
  EXPECT_TRUE(is_near(image.at(50, 0), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(50, 59), rgb(0x000000)));
  EXPECT_TRUE(is_near(image.at(50, 10), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(image.at(2, 50), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(image.at(50, 24), rgb(0x69605B)));
  EXPECT_TRUE(is_near(image.at(50, 45), rgb(0x69605B)));
  EXPECT_TRUE(is_near(image.at(50, 35), rgb(0xD2C0B6)));
  EXPECT_TRUE(is_near(image.at(4, 35), rgb(0xD2C0B6)));
  int mark = 0;
  int box = 0;
  int arrow = 0;
  for (std::int32_t y = 2; y < 46; y++) {
    for (std::int32_t x = 2; x < 80; x++) {
      const bool upper = y < 23 && x < 25;
      mark += upper && is_near(image.at(x, y), rgb(0x000000), 30) ? 1 : 0;
      box += upper && is_near(image.at(x, y), rgb(0xFFFFFF)) ? 1 : 0;
      arrow += x >= 64 && is_near(image.at(x, y), rgb(0x000000), 30) ? 1 : 0;
    }
  }
  EXPECT_GT(mark, 6);
  EXPECT_LT(mark, 60);
  EXPECT_GT(box, 40);
  EXPECT_GT(arrow, 12);

  const auto look = serenityoslook::create_serenityos_look();
  EXPECT_EQ(look->menu_shadow_insets(),
            (look::Insets{.left = 12, .top = 12, .right = 12, .bottom = 12}));
  for (const bool dark : {false, true}) {
    SCOPED_TRACE(dark);
    const look::Palette palette = serenityoslook::serenityos_palette(dark);
    gfx::Canvas canvas({0, 0, 60, 60});
    const gfx::extension::Caps caps;
    look::DrawContext context{.canvas = canvas,
                              .caps = caps,
                              .palette = palette,
                              .text = text::TextSystem::get_default(),
                              .scale = 1};
    look->draw_menu_shadow(context, {12, 12, 48, 48});
    const gfx::DisplayListRef list = canvas.finish();
    EXPECT_EQ(list->ops().begin() == list->ops().end(), dark);
  }
}

TEST(SerenityOsLookTest, DropDownsAreFieldsWithAButton) {
  // What is tested: a drop-down of widgets::MenuField of 80 x 26 at rest,
  //   pressed, disabled and with the focus.
  // Success criteria: a sunken edge around white with a raised button at the
  //   right, which is sunken when pressed; gray when disabled; gray dots in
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
  EXPECT_TRUE(is_near(rest.at(30, 1), rgb(0x404040)));
  EXPECT_TRUE(is_near(rest.at(30, 13), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(30, 25), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(70, 3), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(rest.at(70, 5), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(rest.at(70, 23), rgb(0x404040)));
  EXPECT_TRUE(is_near(field(ControlState::clicked).at(70, 2), rgb(0x404040)));
  EXPECT_TRUE(is_near(field(ControlState::disabled).at(30, 13), rgb(0xD4D0C8)));
  EXPECT_TRUE(is_near(field(ControlState::focused).at(3, 3), rgb(0x909090)));
}

TEST(SerenityOsLookTest, StacksTheButtonsOfASpinner) {
  // What is tested: the halves of a spinner's stepper of 15 x 11 at rest, under
  //   the mouse, pressed as NewGUI's spinner says it (activated) and as other
  //   controls do (clicked), and disabled.
  // Success criteria: the look has a stepper; its halves are raised at rest and
  //   disabled, sunken in both ways of pressing, lighter under the mouse; the
  //   arrows point up and down.
  // Why it matters: the button repeats while the mouse holds it; without a sign
  //   of it one sees only the number run.
  using Direction = look::ArrowDirection;
  const auto half = [](ControlStateFlags flags, Direction direction) {
    return drawn(15, 11,
                 [=](const look::ControlLook& look, look::DrawContext& context,
                     gfx::Rect& rect) {
                   look.draw_stepper_button(context, rect, {}, flags,
                                            direction);
                 });
  };
  EXPECT_TRUE(serenityoslook::create_serenityos_look()->has_stepper());
  const test::Image up = half({}, Direction::up);
  const test::Image down = half({}, Direction::down);
  EXPECT_TRUE(is_near(up.at(7, 1), rgb(0xFFFFFF)));
  EXPECT_LT(balance_of(down, 15, 9).below, balance_of(up, 15, 9).below);
  EXPECT_EQ(balance_of(up, 15, 11).count, 12);  // 2, 4 and 6
  EXPECT_TRUE(is_near(half(ControlState::disabled, Direction::up).at(7, 1),
                      rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(half(ControlState::hover, Direction::up).at(2, 2),
                      rgb(0xE3DFDB)));
  for (const ControlState state :
       {ControlState::activated, ControlState::clicked}) {
    EXPECT_TRUE(is_near(half(state, Direction::up).at(7, 0), rgb(0x404040)));
  }
}

TEST(SerenityOsLookTest, FramesTextFields) {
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
    std::uint32_t outer = 0x808080;
    std::uint32_t inside = 0xFFFFFF;
  };
  const std::vector<Case> cases{
      {.name = "rest", .flags = {}},
      {.name = "focus", .flags = ControlState::focused},
      {.name = "disabled", .flags = ControlState::disabled, .inside = 0xD4D0C8},
      {.name = "invalid", .flags = ControlState::invalid, .outer = 0xC00000}};
  const auto look = serenityoslook::create_serenityos_look();
  const look::Palette palette = serenityoslook::serenityos_palette(false);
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
    EXPECT_TRUE(is_near(image.at(50, 1), rgb(0x404040)));
    EXPECT_TRUE(is_near(image.at(50, 19), rgb(0xD4D0C8)));
    EXPECT_TRUE(is_near(image.at(50, 10), rgb(check.inside)));
    const auto background =
        look->text_control_background(palette, panel, check.flags);
    if (!background.has_value()) {
      FAIL() << "the look names no background";
    }
    EXPECT_TRUE(is_near(pixel(*background), rgb(check.inside)));
  }
}

TEST(SerenityOsLookTest, EtchesGroups) {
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

TEST(SerenityOsLookTest, OnlyColumnTitlesAreBold) {
  // What is tested: the font roles of the labels of buttons, columns and
  //   groups, the color of column titles, and whether the look asks for the
  //   desktop's font.
  // Success criteria: only the titles of columns are bold, and black; the look
  // wants
  //   the desktop's font.
  // Why it matters: without the font of its settings a program stands out on
  //   the desktop.
  const auto look = serenityoslook::create_serenityos_look();
  EXPECT_EQ(look->button_font_role(), text::FontRole::plain);
  EXPECT_EQ(look->column_title_font_role(), text::FontRole::bold);
  EXPECT_EQ(look->group_label_font_role(), text::FontRole::plain);
  EXPECT_FALSE(look->bold_sorted_column_title());
  EXPECT_EQ(
      look->column_title_text_color(serenityoslook::serenityos_palette(false)),
      color(0x000000));
  EXPECT_TRUE(look->info().system_fonts);
}

TEST(SerenityOsLookTest, MarksSelectedRows) {
  // What is tested: a row of 100 x 22 in every kind of list, selected with and
  //   without the focus and under the mouse, the color of its text, and the
  //   background of the list.
  // Success criteria: a selected row is brown from edge to edge, gray while the
  //   list has no focus, both with white text, also with a light accent; the
  //   mouse marks nothing; every list is white, the sidebars too.
  // Why it matters: the selection is what the next command acts on, and the
  //   gray says that keys go elsewhere.
  const auto row = [](look::ListKind kind, ControlStateFlags flags) {
    return drawn(100, 22,
                 [kind, flags](const look::ControlLook& look,
                               look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_list_row(context, rect, {}, flags, kind);
                 });
  };
  const ControlStateFlags idle = ControlState::activated;
  const ControlStateFlags active = idle | ControlState::focused;
  const auto look = serenityoslook::create_serenityos_look();
  const look::Palette palette = serenityoslook::serenityos_palette(false);
  const look::Palette yellow =
      serenityoslook::serenityos_palette(false, color(0xF9E440));
  for (const look::ListKind kind :
       {look::ListKind::list, look::ListKind::outline, look::ListKind::columns,
        look::ListKind::sidebar_list, look::ListKind::sidebar_outline}) {
    SCOPED_TRACE(static_cast<int>(kind));
    EXPECT_TRUE(is_near(row(kind, active).at(0, 0), rgb(0x84351A)));
    EXPECT_TRUE(is_near(row(kind, active).at(99, 21), rgb(0x84351A)));
    EXPECT_TRUE(is_near(row(kind, idle).at(50, 10), rgb(0x606060)));
    EXPECT_TRUE(
        is_near(row(kind, ControlState::hover).at(50, 10), rgb(0xD4D0C8)));
    EXPECT_EQ(look->list_item_text_color(palette, active, kind),
              color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(yellow, active, kind),
              color(0x000000));
    EXPECT_EQ(look->list_item_text_color(yellow, idle, kind), color(0xFFFFFF));
    EXPECT_EQ(look->list_item_text_color(palette, {}, kind), color(0x000000));
    EXPECT_EQ(look->list_background(palette, kind), color(0xFFFFFF));
  }
}

TEST(SerenityOsLookTest, BoxesTheSignsOfATree) {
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

TEST(SerenityOsLookTest, ColumnTitlesAreButtons) {
  // What is tested: the title of a column of 80 x 17 at rest and pressed, and
  //   the line between two titles.
  // Success criteria: a button's edge at rest, sunken and lighter when
  //   pressed; between two titles the shades of the one and the light of the
  //   next.
  // Why it matters: a click on it sorts the list.
  const auto title = [](ControlStateFlags flags) {
    return drawn(80, 17,
                 [flags](const look::ControlLook& look,
                         look::DrawContext& context, gfx::Rect& rect) {
                   look.draw_column_title_background(context, rect, {}, flags);
                 });
  };
  EXPECT_TRUE(is_near(title({}).at(40, 0), rgb(0xFFFFFF)));
  EXPECT_TRUE(is_near(title({}).at(40, 15), rgb(0x808080)));
  EXPECT_TRUE(is_near(title({}).at(40, 16), rgb(0x404040)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 0), rgb(0x404040)));
  EXPECT_TRUE(is_near(title(ControlState::clicked).at(40, 8), rgb(0xE3DFDB)));
  const test::Image line =
      drawn(3, 17,
            [](const look::ControlLook& look, look::DrawContext& context,
               gfx::Rect& rect) {
              look.draw_column_title_separator(context, rect, {}, {},
                                               layout::Orientation::vertical);
            });
  EXPECT_TRUE(is_near(line.at(0, 8), rgb(0x808080)));
  EXPECT_TRUE(is_near(line.at(1, 8), rgb(0x404040)));
  EXPECT_TRUE(is_near(line.at(2, 8), rgb(0xFFFFFF)));
}

TEST(SerenityOsLookTest, ScalesWithTheFont) {
  // What is tested: the heights of the controls and the size of the switch
  //   against the plain font in use.
  // Success criteria: 22, 22, 22 and 17 pixels and 34 x 16 times the font's
  //   size over 11 pixels, rounded; a text field has room for its line inside
  //   the edge.
  // Why it matters: sizes that ignored the font would cut the labels of a
  //   large font.
  const auto look = serenityoslook::create_serenityos_look();
  const text::TextSystem& system = text::TextSystem::get_default();
  const float factor = system.font_size(text::FontRole::plain) / 11;
  const auto height = [&](look::ControlKind kind) {
    return look->control_height(kind, system).value_or(-1);
  };
  EXPECT_EQ(height(look::ControlKind::button), std::round(22 * factor));
  EXPECT_EQ(height(look::ControlKind::menu_field), std::round(22 * factor));
  EXPECT_EQ(height(look::ControlKind::tab_bar), std::round(22 * factor));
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

TEST(SerenityOsLookTest, KeepsWithinItsRectangle) {
  // What is tested: every drawing method NewGUI's test kit lists, in every
  //   state, on an empty rectangle, one of a pixel, and one
  //   with NaN, infinite and swapped edges.
  // Success criteria: no operation the canvas has to discard.
  // Why it matters: views have any size while a window is laid out; a method
  //   that went on with such a rectangle would draw garbage or nothing at all.
  const auto look = serenityoslook::create_serenityos_look();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float infinity = std::numeric_limits<float>::infinity();
  const std::vector<gfx::Rect> rects{{5, 5, 5, 5},
                                     {5, 5, 6, 6},
                                     {nan, 0, 9, 9},
                                     {0, 0, infinity, 9},
                                     {9, 9, 0, 0}};
  const gfx::extension::Caps caps;
  const look::Palette palette = serenityoslook::serenityos_palette(false);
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
