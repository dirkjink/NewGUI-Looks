// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/themed_control_look.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

namespace jugendstillook::details {

// The names of NewGUI's look interface, as its declarations use them
namespace gfx = ngui::gfx;
namespace layout = ngui::layout;
namespace text = ngui::text;
using lookcommon::LabelStyle;
using lookcommon::ThemedControlLook;
using ngui::BorderStyle;
using ngui::HashMarkLocation;
using ngui::look::ArrowDirection;
using ngui::look::BackgroundType;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ControlKind;
using ngui::look::ControlStateFlags;
using ngui::look::DrawContext;
using ngui::look::FrameType;
using ngui::look::Insets;
using ngui::look::KnobStyle;
using ngui::look::ListKind;
using ngui::look::LookInfo;
using ngui::look::Palette;
using ngui::look::WindowDecorator;

/// Art Nouveau controls drawn in logical pixels, with ornaments fitted
/// to the space reserved by the same measures as the layout.
class JugendstilControlLook final : public ThemedControlLook {
 public:
  JugendstilControlLook();

  [[nodiscard]] LookInfo info() const override;
  [[nodiscard]] text::FontRole group_label_font_role() const override;
  [[nodiscard]] text::FontRole column_title_font_role() const override;
  void draw_label(DrawContext& context, std::string_view label, gfx::Rect rect,
                  const gfx::Color& base, ControlStateFlags flags,
                  const gfx::Color* text_color) const override;
  void draw_label(DrawContext& context, std::string_view label, gfx::Rect rect,
                  const gfx::Color& base, ControlStateFlags flags,
                  const layout::Alignment& alignment,
                  const gfx::Color* text_color) const override;
  void draw_label(DrawContext& context, std::string_view label,
                  const gfx::Color& base, ControlStateFlags flags,
                  const gfx::Point& where,
                  const gfx::Color* text_color) const override;
  void draw_label(DrawContext& context, std::string_view label,
                  gfx::ImageHandle icon, gfx::Rect rect, const gfx::Color& base,
                  ControlStateFlags flags, const layout::Alignment& alignment,
                  const gfx::Color* text_color) const override;
  void draw_menu_bar_background(DrawContext& context, gfx::Rect& rect,
                                const gfx::Color& base, ControlStateFlags flags,
                                BorderFlags borders) const override;
  void draw_menu_background(DrawContext& context, gfx::Rect& rect,
                            const gfx::Color& base, ControlStateFlags flags,
                            BorderFlags borders) const override;
  void draw_menu_item_background(DrawContext& context, gfx::Rect& rect,
                                 const gfx::Color& base,
                                 ControlStateFlags flags,
                                 BorderFlags borders) const override;
  void draw_status_bar(DrawContext& context, gfx::Rect& rect,
                       const gfx::Color& base, const gfx::Color& bar_color,
                       float progress_position) const override;
  void draw_check_box(DrawContext& context, gfx::Rect& rect,
                      const gfx::Color& base,
                      ControlStateFlags flags) const override;
  void draw_radio_button(DrawContext& context, gfx::Rect& rect,
                         const gfx::Color& base,
                         ControlStateFlags flags) const override;
  void draw_scroll_view_frame(DrawContext& context, gfx::Rect& rect,
                              gfx::Rect vertical_scroll_bar_frame,
                              gfx::Rect horizontal_scroll_bar_frame,
                              const gfx::Color& base, BorderStyle border_style,
                              ControlStateFlags flags,
                              BorderFlags borders) const override;
  void draw_arrow_shape(DrawContext& context, gfx::Rect& rect,
                        const gfx::Color& base, ArrowDirection direction,
                        ControlStateFlags flags, float tint) const override;
  [[nodiscard]] gfx::Color slider_bar_color(
      const Palette& palette, const gfx::Color& base) const override;
  void draw_slider_bar(DrawContext& context, gfx::Rect rect,
                       const gfx::Color& base, gfx::Color left_fill_color,
                       gfx::Color right_fill_color, float slider_scale,
                       ControlStateFlags flags,
                       layout::Orientation orientation) const override;
  void draw_slider_bar(DrawContext& context, gfx::Rect rect,
                       const gfx::Color& base, gfx::Color fill_color,
                       ControlStateFlags flags,
                       layout::Orientation orientation) const override;
  void draw_slider_thumb(DrawContext& context, gfx::Rect& rect,
                         const gfx::Color& base, ControlStateFlags flags,
                         layout::Orientation orientation) const override;
  void draw_slider_hash_marks(DrawContext& context, gfx::Rect& rect,
                              const gfx::Color& base, std::int32_t count,
                              HashMarkLocation location,
                              ControlStateFlags flags,
                              layout::Orientation orientation) const override;
  void draw_active_tab(DrawContext& context, gfx::Rect& rect,
                       const gfx::Color& base, ControlStateFlags flags,
                       BorderFlags borders, Border side, std::int32_t index,
                       std::int32_t selected, std::int32_t first,
                       std::int32_t last) const override;
  void draw_inactive_tab(DrawContext& context, gfx::Rect& rect,
                         const gfx::Color& base, ControlStateFlags flags,
                         BorderFlags borders, Border side, std::int32_t index,
                         std::int32_t selected, std::int32_t first,
                         std::int32_t last) const override;
  void draw_splitter(DrawContext& context, gfx::Rect& rect,
                     const gfx::Color& base, layout::Orientation orientation,
                     ControlStateFlags flags,
                     BorderFlags borders) const override;
  void draw_border(DrawContext& context, gfx::Rect& rect,
                   const gfx::Color& base, BorderStyle border_style,
                   ControlStateFlags flags, BorderFlags borders) const override;
  void draw_raised_border(DrawContext& context, gfx::Rect& rect,
                          const gfx::Color& base, ControlStateFlags flags,
                          BorderFlags borders) const override;
  void draw_group_frame(DrawContext& context, gfx::Rect& rect,
                        const gfx::Color& base,
                        BorderFlags borders) const override;
  void draw_text_control_border(DrawContext& context, gfx::Rect& rect,
                                const gfx::Color& base, ControlStateFlags flags,
                                BorderFlags borders) const override;
  [[nodiscard]] Insets frame_insets(const text::TextSystem& text,
                                    FrameType frame_type,
                                    ControlStateFlags flags) const override;
  [[nodiscard]] ngui::look::TabBarLayout tab_bar() const override;
  void draw_tab_frame(DrawContext& context, gfx::Rect& rect,
                      const gfx::Color& base, ControlStateFlags flags,
                      BorderFlags borders, BorderStyle border_style,
                      Border side) const override;
  void draw_scroll_bar_button(DrawContext& context, gfx::Rect rect,
                              const gfx::Color& base, const gfx::Color& text,
                              ControlStateFlags flags, ArrowDirection direction,
                              layout::Orientation orientation,
                              bool down) const override;
  void draw_scroll_bar_thumb(DrawContext& context, gfx::Rect& rect,
                             const gfx::Color& base, ControlStateFlags flags,
                             layout::Orientation orientation,
                             KnobStyle knob_style) const override;
  void draw_scroll_bar_border(DrawContext& context, gfx::Rect rect,
                              const gfx::Color& base, ControlStateFlags flags,
                              layout::Orientation orientation) const override;
  [[nodiscard]] std::unique_ptr<WindowDecorator> create_window_decorator(
      const text::TextSystem& text) const override;
  [[nodiscard]] std::optional<Palette> colors(
      bool dark, const std::optional<gfx::Color>& accent) const override;
  [[nodiscard]] std::optional<float> control_height(
      ControlKind kind, const text::TextSystem& text) const override;
  [[nodiscard]] Insets text_control_insets(
      const text::TextSystem& text) const override;
  void draw_tab_content_frame(DrawContext& context, gfx::Rect& rect,
                              const gfx::Color& base,
                              BorderFlags borders) const override;
  void draw_switch(DrawContext& context, gfx::Rect& rect,
                   const gfx::Color& base,
                   ControlStateFlags flags) const override;
  [[nodiscard]] gfx::Color menu_bar_item_text_color(
      const Palette& palette) const override;
  [[nodiscard]] float menu_corner_radius() const override;
  [[nodiscard]] Insets menu_shadow_insets() const override;
  void draw_menu_shadow(DrawContext& context, gfx::Rect menu) const override;
  void draw_list_row(DrawContext& context, gfx::Rect row,
                     const gfx::Color& base, ControlStateFlags flags,
                     ListKind kind) const override;
  void draw_column_title_background(DrawContext& context, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags) const override;
  void draw_column_title_separator(
      DrawContext& context, gfx::Rect rect, const gfx::Color& line,
      const gfx::Color& light, layout::Orientation orientation) const override;
  void draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                           const gfx::Color& base, bool ascending,
                           bool primary) const override;
  [[nodiscard]] Insets menu_item_margins(
      const text::TextSystem& text) const override;
  void draw_menu_item_mark(DrawContext& context, const gfx::Rect& margin,
                           const gfx::Color& color,
                           ControlStateFlags flags) const override;
  [[nodiscard]] std::optional<gfx::Color> list_background(
      const Palette& palette, ListKind kind) const override;
  [[nodiscard]] gfx::Color list_item_text_color(const Palette& palette,
                                                ControlStateFlags flags,
                                                ListKind kind) const override;
  [[nodiscard]] ngui::look::OutlineRowLayout outline_row(
      const text::TextSystem& text, gfx::Rect row, std::int32_t level,
      ListKind kind) const override;
  void draw_list_latch(DrawContext& context, gfx::Rect rect,
                       const gfx::Color& base, bool expanded,
                       ControlStateFlags flags, ListKind kind) const override;
  void draw_menu_bar_item_background(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags) const override;
  [[nodiscard]] std::optional<gfx::Color> text_selection_background(
      const Palette& palette, ControlStateFlags flags) const override;
  [[nodiscard]] std::optional<Insets> spinner_button_insets(
      const text::TextSystem& text) const override;
  void draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                           const gfx::Color& base, ControlStateFlags flags,
                           BorderFlags borders) const override;

  [[nodiscard]] std::optional<gfx::Color> text_control_background(
      const Palette& palette, const gfx::Color& panel,
      ControlStateFlags flags) const override;
  [[nodiscard]] gfx::Color column_title_text_color(
      const Palette& palette) const override;

 private:
  [[nodiscard]] LabelStyle label_style(
      const Palette& palette, const gfx::Color& base, ControlStateFlags flags,
      const std::optional<gfx::Color>& text_color,
      bool has_icon) const override;
  void do_draw_button_frame(DrawContext& context, gfx::Rect& rect,
                            const std::optional<gfx::Radii>& radii,
                            const gfx::Color& base,
                            const gfx::Color& background,
                            ControlStateFlags flags,
                            BorderFlags borders) const override;
  void do_draw_button_background(
      DrawContext& context, gfx::Rect& rect,
      const std::optional<gfx::Radii>& radii, const gfx::Color& base,
      ControlStateFlags flags, BorderFlags borders,
      layout::Orientation orientation) const override;
  void do_draw_button_with_pop_up_background(
      DrawContext& context, gfx::Rect& rect,
      const std::optional<gfx::Radii>& radii, const gfx::Color& base,
      ControlStateFlags flags, BorderFlags borders,
      layout::Orientation orientation) const override;
  void do_draw_menu_field_frame(DrawContext& context, gfx::Rect& rect,
                                const std::optional<gfx::Radii>& radii,
                                const gfx::Color& base,
                                const gfx::Color& background,
                                ControlStateFlags flags,
                                BorderFlags borders) const override;
  void do_draw_menu_field_background(DrawContext& context, gfx::Rect& rect,
                                     const std::optional<gfx::Radii>& radii,
                                     const gfx::Color& base,
                                     bool popup_indicator,
                                     ControlStateFlags flags) const override;
  void do_draw_plain_menu_field_background(DrawContext& context,
                                           gfx::Rect& rect,
                                           const gfx::Color& base,
                                           ControlStateFlags flags,
                                           BorderFlags borders) const override;
};

}  // namespace jugendstillook::details
