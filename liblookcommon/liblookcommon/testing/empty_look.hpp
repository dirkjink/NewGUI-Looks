// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief A look that draws nothing, for the tests of this library. They link
/// lookcommon::lookcommon as well.

#include <liblookcommon/themed_control_look.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <optional>

namespace lookcommon::testing {

/// What ThemedControlLook leaves to a look, drawing nothing. A test overrides
/// what it is about.
class EmptyLook : public ThemedControlLook {
 public:
  /// A look with some measures.
  /// \param measures The measures; ControlMeasures::scaled has to be there.
  explicit EmptyLook(const ControlMeasures& measures)
      : ThemedControlLook(measures) {}

  // Each does nothing, whatever it is given.
  /// \cond
  using ThemedControlLook::draw_slider_bar;

  [[nodiscard]] ngui::look::LookInfo info() const override { return {}; }
  void draw_slider_bar(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::gfx::Color /*left_fill_color*/,
      ngui::gfx::Color /*right_fill_color*/, float /*slider_scale*/,
      ngui::look::ControlStateFlags /*flags*/,
      ngui::layout::Orientation /*orientation*/) const override {}
  void draw_slider_thumb(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::layout::Orientation /*orientation*/) const override {}
  void draw_menu_bar_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  void draw_menu_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  void draw_menu_item_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  void draw_status_bar(ngui::look::DrawContext& /*context*/,
                       ngui::gfx::Rect& /*rect*/,
                       const ngui::gfx::Color& /*base*/,
                       const ngui::gfx::Color& /*bar_color*/,
                       float /*progress_position*/) const override {}
  void draw_check_box(ngui::look::DrawContext& /*context*/,
                      ngui::gfx::Rect& /*rect*/,
                      const ngui::gfx::Color& /*base*/,
                      ngui::look::ControlStateFlags /*flags*/) const override {}
  void draw_radio_button(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/,
      ngui::look::ControlStateFlags /*flags*/) const override {}
  void draw_scroll_view_frame(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      ngui::gfx::Rect /*vertical_scroll_bar_frame*/,
      ngui::gfx::Rect /*horizontal_scroll_bar_frame*/,
      const ngui::gfx::Color& /*base*/, ngui::BorderStyle /*border_style*/,
      ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  void draw_arrow_shape(ngui::look::DrawContext& /*context*/,
                        ngui::gfx::Rect& /*rect*/,
                        const ngui::gfx::Color& /*base*/,
                        ngui::look::ArrowDirection /*direction*/,
                        ngui::look::ControlStateFlags /*flags*/,
                        float /*tint*/) const override {}
  [[nodiscard]] ngui::gfx::Color slider_bar_color(
      const ngui::look::Palette& /*palette*/,
      const ngui::gfx::Color& /*base*/) const override {
    return {};
  }
  void draw_slider_hash_marks(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, std::int32_t /*count*/,
      ngui::HashMarkLocation /*location*/,
      ngui::look::ControlStateFlags /*flags*/,
      ngui::layout::Orientation /*orientation*/) const override {}
  void draw_active_tab(ngui::look::DrawContext& /*context*/,
                       ngui::gfx::Rect& /*rect*/,
                       const ngui::gfx::Color& /*base*/,
                       ngui::look::ControlStateFlags /*flags*/,
                       ngui::look::BorderFlags /*borders*/,
                       ngui::look::Border /*side*/, std::int32_t /*index*/,
                       std::int32_t /*selected*/, std::int32_t /*first*/,
                       std::int32_t /*last*/) const override {}
  void draw_inactive_tab(ngui::look::DrawContext& /*context*/,
                         ngui::gfx::Rect& /*rect*/,
                         const ngui::gfx::Color& /*base*/,
                         ngui::look::ControlStateFlags /*flags*/,
                         ngui::look::BorderFlags /*borders*/,
                         ngui::look::Border /*side*/, std::int32_t /*index*/,
                         std::int32_t /*selected*/, std::int32_t /*first*/,
                         std::int32_t /*last*/) const override {}
  void draw_splitter(ngui::look::DrawContext& /*context*/,
                     ngui::gfx::Rect& /*rect*/,
                     const ngui::gfx::Color& /*base*/,
                     ngui::layout::Orientation /*orientation*/,
                     ngui::look::ControlStateFlags /*flags*/,
                     ngui::look::BorderFlags /*borders*/) const override {}
  void draw_border(ngui::look::DrawContext& /*context*/,
                   ngui::gfx::Rect& /*rect*/, const ngui::gfx::Color& /*base*/,
                   ngui::BorderStyle /*border_style*/,
                   ngui::look::ControlStateFlags /*flags*/,
                   ngui::look::BorderFlags /*borders*/) const override {}
  void draw_raised_border(ngui::look::DrawContext& /*context*/,
                          ngui::gfx::Rect& /*rect*/,
                          const ngui::gfx::Color& /*base*/,
                          ngui::look::ControlStateFlags /*flags*/,
                          ngui::look::BorderFlags /*borders*/) const override {}
  void draw_group_frame(ngui::look::DrawContext& /*context*/,
                        ngui::gfx::Rect& /*rect*/,
                        const ngui::gfx::Color& /*base*/,
                        ngui::look::BorderFlags /*borders*/) const override {}
  void draw_text_control_border(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  [[nodiscard]] ngui::look::Insets frame_insets(
      const ngui::text::TextSystem& /*text*/,
      ngui::look::FrameType /*frame_type*/,
      ngui::look::ControlStateFlags /*flags*/) const override {
    return {};
  }
  void draw_tab_frame(ngui::look::DrawContext& /*context*/,
                      ngui::gfx::Rect& /*rect*/,
                      const ngui::gfx::Color& /*base*/,
                      ngui::look::ControlStateFlags /*flags*/,
                      ngui::look::BorderFlags /*borders*/,
                      ngui::BorderStyle /*border_style*/,
                      ngui::look::Border /*side*/) const override {}
  void draw_scroll_bar_button(ngui::look::DrawContext& /*context*/,
                              ngui::gfx::Rect /*rect*/,
                              const ngui::gfx::Color& /*base*/,
                              const ngui::gfx::Color& /*text*/,
                              ngui::look::ControlStateFlags /*flags*/,
                              ngui::look::ArrowDirection /*direction*/,
                              ngui::layout::Orientation /*orientation*/,
                              bool /*down*/) const override {}
  void draw_scroll_bar_thumb(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::layout::Orientation /*orientation*/,
      ngui::look::KnobStyle /*knob_style*/) const override {}
  void draw_scroll_bar_border(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::layout::Orientation /*orientation*/) const override {}
  void do_draw_button_frame(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const std::optional<ngui::gfx::Radii>& /*radii*/,
      const ngui::gfx::Color& /*base*/, const ngui::gfx::Color& /*background*/,
      ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  void do_draw_button_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const std::optional<ngui::gfx::Radii>& /*radii*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/,
      ngui::layout::Orientation /*orientation*/) const override {}
  void do_draw_button_with_pop_up_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const std::optional<ngui::gfx::Radii>& /*radii*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/,
      ngui::layout::Orientation /*orientation*/) const override {}
  void do_draw_menu_field_frame(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const std::optional<ngui::gfx::Radii>& /*radii*/,
      const ngui::gfx::Color& /*base*/, const ngui::gfx::Color& /*background*/,
      ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  void do_draw_menu_field_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const std::optional<ngui::gfx::Radii>& /*radii*/,
      const ngui::gfx::Color& /*base*/, bool /*popup_indicator*/,
      ngui::look::ControlStateFlags /*flags*/) const override {}
  void do_draw_plain_menu_field_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override {}
  /// \endcond
};

}  // namespace lookcommon::testing
