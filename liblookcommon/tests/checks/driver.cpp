// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <liblookcommon/testing/controls.hpp>
#include <liblookcommon/testing/empty_look.hpp>
#include <liblookcommon/testing/frame_checks.hpp>
#include <liblookcommon/testing/look_checks.hpp>
#include <liblookcommon/testing/pixels.hpp>
#include <liblookcommon/themed_control_look.hpp>
#include <liblookcommon/window_frame.hpp>

#include <gtest/gtest-spi.h>
#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/test/image.hpp>
#include <libngui/text/text_system.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <expected>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

using namespace ngui;
using namespace lookcommon::testing;
using look::ControlState;
using look::ControlStateFlags;
using look::Palette;
using lookcommon::LabelStyle;
using Region = look::WindowDecorator::Region;
using ResizeArea = look::WindowDecorator::ResizeArea;
using test::Rgba8;

// What is wrong with the look below.
enum class Fault : std::uint8_t {
  none,
  draws_anywhere,       // draws on rectangles that are none
  no_icon,              // draws labels without their icon
  frames_flat_buttons,  // draws the edge of a flat button at rest
  clicked_differs,      // a spinner's button clicked is not as one activated
  pressed_as_at_rest,   // a spinner's button never looks pressed
  disabled_pressed,     // a disabled one does
  framed_menus,         // windows without border have a frame
  titled_bordered,      // bordered ones have a title bar
  area_in_button,       // the frame resizes in its buttons
  area_in_content,      // in the content
  area_outside,         // beside the frame
  no_corner,            // not at the right bottom corner
  resizes_fixed,        // also windows of fixed size
};

constexpr std::array button_order{Region::close_button, Region::zoom_button,
                                  Region::minimize_button};
constexpr float edge_width = 4;
constexpr float bar_height = 20;
constexpr float button_width = 10;
constexpr gfx::Color black{0, 0, 0, 1};

// A frame 4 wide with a title bar of 20 and buttons of 10 x 10 at its right
// end; it resizes along its edges.
class FaultyFrame final : public lookcommon::WindowFrame {
 public:
  FaultyFrame(const text::TextSystem& text, Fault fault)
      : WindowFrame(text, {.order = button_order}), fault_(fault) {}

  [[nodiscard]] gfx::Rect button_rect(Region button) const override {
    if (!is_enabled(button)) {
      return {0, 0, 0, 0};
    }
    const float right =
        bar_width() - (static_cast<float>(place_of(button)) * button_width);
    return {right - button_width, -button_width, right, 0};
  }
  [[nodiscard]] gfx::Rect title_bar_rect() const override {
    const bool titled =
        has_title_bar() || (fault_ == Fault::titled_bordered && has_border());
    return titled ? gfx::Rect{0, edge_width - bar_height, bar_width(), 0}
                  : gfx::Rect{0, 0, 0, 0};
  }
  [[nodiscard]] std::vector<gfx::Rect> footprint() const override {
    if (fault_ == Fault::framed_menus) {
      return {{-1, -1, 0, 0}};
    }
    return WindowFrame::footprint();
  }
  [[nodiscard]] gfx::Rect resize_rect() const override {
    return fault_ == Fault::no_corner ? gfx::Rect{0, 0, 0, 0}
                                      : WindowFrame::resize_rect();
  }
  // Seven: the strips above, left, right and below, and three corners.
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override {
    if (!is_resizable() && fault_ != Fault::resizes_fixed) {
      return {};
    }
    const gfx::Rect outer = bounds();
    const float side = edge_width;
    std::vector<ResizeArea> areas{
        {.rect = {outer.x0, outer.y0, outer.x0 + side, outer.y0 + side},
         .region = Region::left_top_corner},
        {.rect = {outer.x1 - side, outer.y0, outer.x1, outer.y0 + side},
         .region = Region::right_top_corner},
        {.rect = {outer.x0, outer.y1 - side, outer.x0 + side, outer.y1},
         .region = Region::left_bottom_corner},
        {.rect = {outer.x0 + side, outer.y0, outer.x1 - side, outer.y0 + side},
         .region = Region::top_border},
        {.rect = {outer.x0, outer.y0 + side, outer.x0 + side, outer.y1 - side},
         .region = Region::left_border},
        {.rect = {outer.x1 - side, outer.y0 + side, outer.x1, outer.y1 - side},
         .region = Region::right_border},
        {.rect = {outer.x0 + side, outer.y1 - side, outer.x1 - side, outer.y1},
         .region = Region::bottom_border}};
    if (fault_ == Fault::area_in_button) {
      areas.back().rect = button_rect(Region::zoom_button);
    } else if (fault_ == Fault::area_in_content) {
      areas.back().rect.y0 -= 1;
    } else if (fault_ == Fault::area_outside) {
      areas.back().rect.y1 += 1;
    }
    return areas;
  }
  void draw(look::DrawContext& /*context*/) override {}

 protected:
  [[nodiscard]] gfx::Insets edges() const override {
    return {.left = edge_width,
            .top = has_title_bar() ? bar_height : edge_width,
            .right = edge_width,
            .bottom = edge_width};
  }
  [[nodiscard]] float bar_width() const override {
    return std::max(content_size().w,
                    static_cast<float>(button_count()) * button_width);
  }

 private:
  Fault fault_;
};

float doubled(float length, const text::TextSystem& /*text*/) {
  return 2 * length;
}

// A look that draws just what the checks look at.
class FaultyLook final : public EmptyLook {
 public:
  explicit FaultyLook(Fault fault = Fault::none)
      : EmptyLook({.scaled = doubled,
                   .button_side_inset = 5,
                   .drop_down_room = 9,
                   .mark_size = 6,
                   .mark_room = 1,
                   .switch_size = {20, 10},
                   .switch_room = 3,
                   .slider_thumb = {7, 11},
                   .list_text_inset = 4,
                   .scroll_bar_width = 16,
                   .title_height = 22}),
        fault_(fault) {}

  using EmptyLook::draw_label;

  [[nodiscard]] look::LookInfo info() const override {
    look::LookInfo info;
    info.id = "faulty";
    info.display_name = "Faulty";
    info.required = look::ConformanceLevel::c1;
    return info;
  }
  // Two lines, and 22 more for a text field.
  [[nodiscard]] std::optional<float> control_height(
      look::ControlKind kind, const text::TextSystem& text) const override {
    const text::FontHeight font = text.height(text::FontRole::plain);
    const float line = std::ceil(font.ascent + font.descent + font.leading);
    return (2 * line) +
           (kind == look::ControlKind::text_control ? 22.0F : 0.0F);
  }
  // NewGUI's own draw on rectangles that are none.
  void draw_column_title_separator(
      look::DrawContext& /*context*/, gfx::Rect /*rect*/,
      const gfx::Color& /*line*/, const gfx::Color& /*light*/,
      layout::Orientation /*orientation*/) const override {}
  void draw_menu_item_mark(look::DrawContext& /*context*/,
                           const gfx::Rect& /*margin*/,
                           const gfx::Color& /*color*/,
                           ControlStateFlags /*flags*/) const override {}
  void draw_status_bar(look::DrawContext& context, gfx::Rect& rect,
                       const gfx::Color& /*base*/,
                       const gfx::Color& /*bar_color*/,
                       float /*progress_position*/) const override {
    if (fault_ == Fault::draws_anywhere) {
      context.canvas.fill_rect(rect, {.color = black});
    }
  }
  void draw_label(look::DrawContext& context, std::string_view label,
                  gfx::ImageHandle icon, gfx::Rect rect, const gfx::Color& base,
                  ControlStateFlags flags, const layout::Alignment& alignment,
                  const gfx::Color* text_color) const override {
    if (fault_ != Fault::no_icon) {
      EmptyLook::draw_label(context, label, icon, rect, base, flags, alignment,
                            text_color);
    }
  }
  void do_draw_button_frame(look::DrawContext& context, gfx::Rect& rect,
                            const std::optional<gfx::Radii>& /*radii*/,
                            const gfx::Color& /*base*/,
                            const gfx::Color& /*background*/,
                            ControlStateFlags /*flags*/,
                            look::BorderFlags /*borders*/) const override {
    if (fault_ == Fault::frames_flat_buttons) {
      context.canvas.fill_rect(rect, {.color = black});
    }
  }
  void draw_spinner_button(look::DrawContext& context, gfx::Rect& rect,
                           const gfx::Color& /*base*/, ControlStateFlags flags,
                           look::BorderFlags /*borders*/) const override {
    const bool clicked = flags.has(ControlState::clicked);
    const bool pressed = clicked || flags.has(ControlState::activated);
    const bool pale =
        flags.has(ControlState::disabled) && fault_ != Fault::disabled_pressed;
    const bool missed = fault_ == Fault::pressed_as_at_rest ||
                        (clicked && fault_ == Fault::clicked_differs);
    const bool shown = pressed && !pale && !missed;
    if (shown && !rect.is_empty() && std::isfinite(rect.width())) {
      context.canvas.fill_rect(rect, {.color = black});
    }
  }
  [[nodiscard]] std::unique_ptr<look::WindowDecorator> create_window_decorator(
      const text::TextSystem& text) const override {
    return std::make_unique<FaultyFrame>(text, fault_);
  }

 private:
  [[nodiscard]] LabelStyle label_style(
      const Palette& /*palette*/, const gfx::Color& /*base*/,
      ControlStateFlags /*flags*/,
      const std::optional<gfx::Color>& /*text_color*/,
      bool /*has_icon*/) const override {
    return {};
  }

  Fault fault_;
};

// How many failures \a check adds; they do not count for the running test.
int failures_of(const std::function<void()>& check) {
  ::testing::TestPartResultArray results;
  {
    const ::testing::ScopedFakeTestPartResultReporter reporter(
        ::testing::ScopedFakeTestPartResultReporter::
            INTERCEPT_ONLY_CURRENT_THREAD,
        &results);
    check();
  }
  int failures = 0;
  for (int i = 0; i < results.size(); i++) {
    failures += results.GetTestPartResult(i).failed() ? 1 : 0;
  }
  return failures;
}

using LookCheck = std::function<void(const look::ControlLook&)>;

// How many failures \a check adds for a look with \a fault.
int failures_with(Fault fault, const LookCheck& check) {
  const FaultyLook look(fault);
  return failures_of([&] { check(look); });
}

std::expected<void, Error> register_faulty(look::LookRegistry& registry) {
  return registry.add("faulty", [] { return std::make_unique<FaultyLook>(); });
}

TEST(LookChecksTest, FindAWrongRegistration) {
  // What is tested: check_registration() with a look that registers as it
  //   must, one with another id or name, one looked for by another id, one that
  //   lets itself be registered twice and one that is never registered;
  //   check_plugin() with a file that does not exist.
  // Success criteria: no failure for the first, one for each other.
  // Why it matters: every look is checked with these; a check that lets a fault
  //   pass would hide it in all of them.
  const auto failures = [](RegisterLook* add, const char* look_id,
                           const char* id, const char* name) {
    return failures_of([&] { check_registration(add, look_id, id, name); });
  };
  EXPECT_EQ(failures(register_faulty, "faulty", "faulty", "Faulty"), 0);
  EXPECT_EQ(failures(register_faulty, "faulty", "other", "Faulty"), 1);
  EXPECT_EQ(failures(register_faulty, "faulty", "faulty", "Other"), 1);
  EXPECT_EQ(failures(register_faulty, "other", "faulty", "Faulty"), 1);
  RegisterLook* const twice =
      [](look::LookRegistry& registry) -> std::expected<void, Error> {
    if (registry.ids().empty()) {
      return register_faulty(registry);
    }
    return {};
  };
  EXPECT_EQ(failures(twice, "faulty", "faulty", "Faulty"), 1);
  RegisterLook* const never =
      [](look::LookRegistry& /*registry*/) -> std::expected<void, Error> {
    return std::unexpected(Error{});
  };
  EXPECT_EQ(failures(never, "faulty", "faulty", "Faulty"), 1);

  EXPECT_EQ(failures_with(Fault::none,
                          [](const look::ControlLook& look) {
                            check_plugin("no-such-plugin.so", "faulty", look);
                          }),
            1);
}

TEST(LookChecksTest, FindDrawingOnOddRectangles) {
  // What is tested: check_odd_rectangles() with a look that draws nothing on
  //   rectangles that are none, and one that does so in a single method.
  // Success criteria: no failure for the first, some for the second.
  // Why it matters: every look is checked with it; a check that lets a fault
  //   pass would hide it in all of them.
  const LookCheck check = [](const look::ControlLook& look) {
    check_odd_rectangles(look, {Palette::light()});
  };
  EXPECT_EQ(failures_with(Fault::none, check), 0);
  EXPECT_GT(failures_with(Fault::draws_anywhere, check), 0);
}

TEST(LookChecksTest, FindWrongToolButtons) {
  // What is tested: check_tool_button_icon() with a look that draws the icon
  //   alone, in two sizes, one that leaves it out and one that draws an edge.
  // Success criteria: no failure for the first, one for each of the others.
  // Why it matters: every look is checked with it; a check that lets a fault
  //   pass would hide it in all of them.
  const LookCheck check = [](const look::ControlLook& look) {
    const Palette palette = Palette::light();
    const Rgba8 window = pixel(palette.get(look::ColorRole::panel_background));
    check_tool_button_icon(look, palette, window);
  };
  EXPECT_EQ(failures_with(Fault::none, check), 0);
  EXPECT_EQ(failures_with(Fault::no_icon, check), 1);
  EXPECT_EQ(failures_with(Fault::frames_flat_buttons, check), 1);
  EXPECT_EQ(failures_with(Fault::none,
                          [](const look::ControlLook& look) {
                            check_tool_button_icon(look, Palette::light(),
                                                   rgb(0x00FF00), 32);
                          }),
            1);
}

TEST(LookChecksTest, FindMarksWithoutFocus) {
  // What is tested: check_focus_of_marks() with marks on which the focus colors
  //   six pixels, and five.
  // Success criteria: six are enough unless more are asked for or some lie
  //   outside the part to look at; five are not. There is a failure for each of
  //   the eight kinds of marks.
  // Why it matters: every look with such marks is checked with it; a check that
  //   lets a fault pass would hide it in all of them.
  const auto marks = [](float pixels) -> DrawMark {
    return [pixels](bool /*radio*/, ControlStateFlags flags, bool /*dark*/) {
      return draw_control(FaultyLook(), Palette::light(), 9, 9,
                          [&](const look::ControlLook& /*look*/,
                              look::DrawContext& context, gfx::Rect& /*rect*/) {
                            if (flags.has(ControlState::focused)) {
                              context.canvas.fill_rect({0, 0, pixels, 1},
                                                       {.color = black});
                            }
                          });
    };
  };
  EXPECT_EQ(failures_of([&] { check_focus_of_marks(marks(6), 9); }), 0);
  EXPECT_EQ(failures_of([&] { check_focus_of_marks(marks(5), 9); }), 8);
  EXPECT_EQ(failures_of([&] { check_focus_of_marks(marks(6), 9, 6); }), 8);
  EXPECT_EQ(failures_of([&] { check_focus_of_marks(marks(6), 5); }), 8);
}

TEST(LookChecksTest, FindWrongSpinnerButtons) {
  // What is tested: check_pressed_spinner_button() with a look whose button is
  //   black while it is pressed, and with one for each way to get that wrong.
  // Success criteria: no failure for the first, some for each of the others and
  //   for another color.
  // Why it matters: every look with such buttons is checked with it; a check
  //   that lets a fault pass would hide it in all of them.
  const auto check_for = [](const Rgba8& pressed) -> LookCheck {
    return [pressed](const look::ControlLook& look) {
      check_pressed_spinner_button(look, Palette::light(), {30, 28}, pressed);
    };
  };
  const LookCheck check = check_for(rgb(0x000000));
  EXPECT_EQ(failures_with(Fault::none, check), 0);
  EXPECT_EQ(failures_with(Fault::none, check_for(rgb(0x101010))), 1);
  EXPECT_EQ(failures_with(Fault::clicked_differs, check), 1);
  EXPECT_EQ(failures_with(Fault::disabled_pressed, check), 1);
  EXPECT_EQ(failures_with(Fault::pressed_as_at_rest, check), 2);
}

TEST(LookChecksTest, FindEveryWrongSize) {
  // What is tested: check_line_sizes() and check_font_sizes() with the sizes
  //   that a look has, then with one of them changed at a time.
  // Success criteria: no failure for the look's own sizes, one for each that is
  //   changed.
  // Why it matters: a size that is not compared could change in any look
  //   without a test that says so.
  const FaultyLook look;
  const text::TextSystem& system = text::TextSystem::get_default();
  const auto height = [&](look::ControlKind kind) {
    return look.control_height(kind, system).value_or(-1);
  };
  const text::FontHeight font = system.height(text::FontRole::plain);
  const float line = std::ceil(font.ascent + font.descent + font.leading);
  const float size = system.font_size(text::FontRole::plain);

  // For the font that is used, the sizes are those the look has.
  const FontSizes own{.font = size,
                      .button = height(look::ControlKind::button),
                      .menu_field = height(look::ControlKind::menu_field),
                      .tab_bar = height(look::ControlKind::tab_bar),
                      .mark = height(look::ControlKind::check_box),
                      .switch_size = look.switch_size(system),
                      .inset = look.text_control_insets(system).top};
  const auto font_failures = [&](const FontSizes& sizes) {
    return failures_of([&] { check_font_sizes(look, sizes); });
  };
  EXPECT_EQ(font_failures(own), 0);
  for (float FontSizes::* const member :
       {&FontSizes::button, &FontSizes::menu_field, &FontSizes::tab_bar,
        &FontSizes::mark, &FontSizes::switch_rim, &FontSizes::inset}) {
    FontSizes wrong = own;
    wrong.*member += 1;
    EXPECT_EQ(font_failures(wrong), 1);
  }
  FontSizes wide = own;
  wide.switch_size.w += 1;
  EXPECT_EQ(font_failures(wide), 1);

  const float factor = size / 12;
  const LineSizes around{
      .button = own.button - line,
      .menu_field = own.menu_field - line,
      .text_control = height(look::ControlKind::text_control) - line,
      .mark = own.mark / factor,
      .switch_size = {own.switch_size.w / factor, own.switch_size.h / factor},
      .inset = own.inset};
  const auto line_failures = [&](const LineSizes& sizes) {
    return failures_of([&] { check_line_sizes(look, sizes); });
  };
  EXPECT_EQ(line_failures(around), 0);
  for (float LineSizes::* const member :
       {&LineSizes::button, &LineSizes::menu_field, &LineSizes::text_control,
        &LineSizes::mark, &LineSizes::inset}) {
    LineSizes wrong = around;
    wrong.*member += 2;
    EXPECT_EQ(line_failures(wrong), 1);
  }
  LineSizes high = around;
  high.switch_size.h += 2;
  EXPECT_EQ(line_failures(high), 1);
}

TEST(FrameChecksTest, FindFramesWhereNoneBelong) {
  // What is tested: check_frames_without_title() with a correct frame, one that
  //   also surrounds windows without border, and one with a title bar on
  //   bordered windows.
  // Success criteria: no failure for the first, one for each of the others.
  // Why it matters: every look is checked with it; a check that lets a fault
  //   pass would hide it in all of them.
  const LookCheck check = [](const look::ControlLook& look) {
    check_frames_without_title(look);
  };
  EXPECT_EQ(failures_with(Fault::none, check), 0);
  EXPECT_EQ(failures_with(Fault::framed_menus, check), 1);
  EXPECT_EQ(failures_with(Fault::titled_bordered, check), 1);
}

TEST(FrameChecksTest, FindMisplacedButtons) {
  // What is tested: check_button_row() with the places the frame has, and with
  //   one of them wrong at a time.
  // Success criteria: no failure for the right places, some for each wrong one.
  // Why it matters: every look with such buttons is checked with it; a check
  //   that lets a fault pass would hide it in all of them.
  const ButtonRow own{.minimize = {275, -5},
                      .zoom = {285, -5},
                      .close = {295, -5},
                      .title_bar = {0, -16, 300, 0},
                      .title_text = {100, -5}};
  const auto failures = [](const ButtonRow& row) {
    return failures_with(Fault::none, [&row](const look::ControlLook& look) {
      check_button_row(look, row);
    });
  };
  EXPECT_EQ(failures(own), 0);
  for (gfx::Point ButtonRow::* const member :
       {&ButtonRow::minimize, &ButtonRow::zoom, &ButtonRow::close,
        &ButtonRow::title_text}) {
    ButtonRow wrong = own;
    (wrong.*member).y = 50;
    EXPECT_GT(failures(wrong), 0);
  }
  ButtonRow high = own;
  high.title_bar.y0 -= 1;
  EXPECT_EQ(failures(high), 1);
}

TEST(FrameChecksTest, FindWrongResizeAreas) {
  // What is tested: check_seven_resize_areas() and check_resize_areas(), with
  //   and without a title bar that resizes nothing, with a correct frame, with
  //   one for each way to get the areas wrong, and with a point that resizes
  //   something else; a point on a button with an area under it.
  // Success criteria: no failure for the correct frame, some for each fault
  //   that the check is there for; the point on the button resizes nothing, so
  //   that expecting the area under it is one failure more.
  // Why it matters: every look is checked with one of them; a check that lets a
  //   fault pass would hide it in all of them.
  const auto check_with = [](Region corner,
                             std::optional<gfx::Size> inset) -> LookCheck {
    return [corner, inset](const look::ControlLook& look) {
      check_resize_areas(
          look,
          {{.where = {-2, -18}, .region = Region::left_top_corner},
           {.where = {150, 202}, .region = Region::bottom_border},
           {.where = {302, 202}, .region = corner},
           {.where = {150, 100}, .region = Region::none}},
          inset);
    };
  };
  const LookCheck seven = check_seven_resize_areas;
  const LookCheck buttons =
      check_with(Region::right_bottom_corner, std::nullopt);
  const LookCheck title =
      check_with(Region::right_bottom_corner, gfx::Size{0, 0});
  for (const LookCheck& check : {seven, buttons, title}) {
    EXPECT_EQ(failures_with(Fault::none, check), 0);
    for (const Fault fault :
         {Fault::area_in_button, Fault::area_outside, Fault::resizes_fixed}) {
      EXPECT_GT(failures_with(fault, check), 0) << static_cast<int>(fault);
    }
  }
  for (const LookCheck& check : {buttons, title}) {
    EXPECT_GT(failures_with(Fault::area_in_content, check), 0);
    EXPECT_EQ(failures_with(Fault::no_corner, check), 1);
  }
  EXPECT_EQ(failures_with(Fault::none,
                          check_with(Region::right_border, std::nullopt)),
            1);
  const auto on_button = [](Region expected) -> LookCheck {
    return [expected](const look::ControlLook& look) {
      check_resize_areas(look, {{.where = {285, -5}, .region = expected}});
    };
  };
  EXPECT_EQ(
      failures_with(Fault::area_in_button, on_button(Region::bottom_border)),
      failures_with(Fault::area_in_button, on_button(Region::none)) + 1);
}

}  // namespace
