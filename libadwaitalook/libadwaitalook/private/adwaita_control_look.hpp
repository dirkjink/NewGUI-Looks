// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>

namespace adwaitalook::details {

// The names of NewGUI's look interface, as its declarations use them
namespace gfx = ngui::gfx;
namespace layout = ngui::layout;
namespace text = ngui::text;
using ngui::BorderStyle;
using ngui::HashMarkLocation;
using ngui::look::ArrowDirection;
using ngui::look::BackgroundType;
using ngui::look::Border;
using ngui::look::BorderFlags;
using ngui::look::ControlKind;
using ngui::look::ControlLook;
using ngui::look::ControlStateFlags;
using ngui::look::DrawContext;
using ngui::look::FrameType;
using ngui::look::Insets;
using ngui::look::KnobStyle;
using ngui::look::ListKind;
using ngui::look::LookInfo;
using ngui::look::Palette;
using ngui::look::WindowDecorator;

/// The Adwaita look (create_adwaita_look()).
///
/// It draws every control itself, from the sizes and colors in
/// docs/adwaita-look.md. Sizes belong to the theme's font of 11 pt and
/// scale with NewGUI's plain font; lines, radii and bars keep theirs. Only the
/// layout and the text of labels come from a base look, NewGUI's flat look
/// (base_), which gets Adwaita's text colors. Like every look it is const and
/// without state after construction.
class AdwaitaControlLook final : public ControlLook {
 public:
  AdwaitaControlLook();

  [[nodiscard]] LookInfo info() const override;
  [[nodiscard]] layout::Alignment default_label_alignment() const override;
  [[nodiscard]] float default_label_spacing(
      const text::TextSystem& text) const override;
  [[nodiscard]] float default_item_spacing(
      const text::TextSystem& text) const override;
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
  void draw_scroll_bar_background(
      DrawContext& context, gfx::Rect& rect1, gfx::Rect& rect2,
      const gfx::Color& base, ControlStateFlags flags,
      layout::Orientation orientation) const override;
  void draw_scroll_bar_background(
      DrawContext& context, gfx::Rect& rect, const gfx::Color& base,
      ControlStateFlags flags, layout::Orientation orientation) const override;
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
  void draw_slider_triangle(DrawContext& context, gfx::Rect& rect,
                            const gfx::Color& base, ControlStateFlags flags,
                            layout::Orientation orientation) const override;
  void draw_slider_triangle(DrawContext& context, gfx::Rect& rect,
                            const gfx::Color& base, const gfx::Color& fill,
                            ControlStateFlags flags,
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
  [[nodiscard]] Insets frame_insets(const text::TextSystem& text,
                                    FrameType frame_type,
                                    ControlStateFlags flags) const override;
  [[nodiscard]] Insets background_insets(
      const text::TextSystem& text, BackgroundType background_type,
      ControlStateFlags flags) const override;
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
  [[nodiscard]] float scroll_bar_width(
      const text::TextSystem& text,
      layout::Orientation orientation) const override;
  [[nodiscard]] std::unique_ptr<WindowDecorator> create_window_decorator(
      const text::TextSystem& text) const override;
  [[nodiscard]] std::optional<Palette> colors(
      bool dark, const std::optional<gfx::Color>& accent) const override;
  [[nodiscard]] std::optional<float> control_height(
      ControlKind kind, const text::TextSystem& text) const override;
  [[nodiscard]] Insets text_control_insets(
      const text::TextSystem& text) const override;
  [[nodiscard]] bool has_scroll_bar_arrows() const override;
  void draw_tab_content_frame(DrawContext& context, gfx::Rect& rect,
                              const gfx::Color& base,
                              BorderFlags borders) const override;
  [[nodiscard]] std::optional<gfx::Size> slider_thumb_size(
      const text::TextSystem& text,
      layout::Orientation orientation) const override;
  [[nodiscard]] gfx::Size switch_size(
      const text::TextSystem& text) const override;
  void draw_switch(DrawContext& context, gfx::Rect& rect,
                   const gfx::Color& base,
                   ControlStateFlags flags) const override;
  [[nodiscard]] bool scroll_bars_overlay() const override;
  void draw_overlay_scroll_bar(DrawContext& context, gfx::Rect bar,
                               gfx::Rect thumb, const gfx::Color& base,
                               ControlStateFlags flags,
                               layout::Orientation orientation,
                               float opacity) const override;
  [[nodiscard]] float menu_corner_radius() const override;
  [[nodiscard]] Insets menu_shadow_insets() const override;
  void draw_menu_shadow(DrawContext& context, gfx::Rect menu) const override;
  [[nodiscard]] bool list_rows_by_look() const override;
  void draw_list_row(DrawContext& context, gfx::Rect row,
                     const gfx::Color& base, ControlStateFlags flags,
                     ListKind kind) const override;
  [[nodiscard]] float list_row_text_inset(const text::TextSystem& text,
                                          ListKind kind) const override;
  [[nodiscard]] float column_title_height(float height) const override;
  void draw_column_title_background(DrawContext& context, gfx::Rect rect,
                                    const gfx::Color& base,
                                    ControlStateFlags flags) const override;
  void draw_column_title_separator(
      DrawContext& context, gfx::Rect rect, const gfx::Color& line,
      const gfx::Color& light, layout::Orientation orientation) const override;
  void draw_sort_indicator(DrawContext& context, gfx::Rect rect,
                           const gfx::Color& base, bool ascending,
                           bool primary) const override;
  [[nodiscard]] bool bold_sorted_column_title() const override;
  [[nodiscard]] Insets menu_item_margins(
      const text::TextSystem& text) const override;
  void draw_menu_item_mark(DrawContext& context, const gfx::Rect& margin,
                           const gfx::Color& color,
                           ControlStateFlags flags) const override;
  [[nodiscard]] bool column_row_dividers() const override;
  [[nodiscard]] std::optional<gfx::Color> text_selection_background(
      const Palette& palette, ControlStateFlags flags) const override;
  [[nodiscard]] bool highlights_menu_field_label() const override;
  [[nodiscard]] std::optional<gfx::Color> list_background(
      const Palette& palette, ListKind kind) const override;
  [[nodiscard]] gfx::Color list_item_text_color(const Palette& palette,
                                                ControlStateFlags flags,
                                                ListKind kind) const override;
  void draw_list_latch(DrawContext& context, gfx::Rect rect,
                       const gfx::Color& base, bool expanded,
                       ControlStateFlags flags, ListKind kind) const override;
  [[nodiscard]] Insets mark_focus_insets(
      const text::TextSystem& text) const override;
  [[nodiscard]] std::optional<gfx::Color> group_background(
      const Palette& palette) const override;
  void draw_menu_bar_item_background(DrawContext& context, gfx::Rect& rect,
                                     const gfx::Color& base,
                                     ControlStateFlags flags) const override;
  [[nodiscard]] gfx::Color menu_bar_item_text_color(
      const Palette& palette) const override;
  [[nodiscard]] std::optional<gfx::Color> tab_background(
      const Palette& palette) const override;
  [[nodiscard]] std::optional<Insets> group_label_insets(
      const text::TextSystem& text) const override;
  [[nodiscard]] std::optional<Insets> spinner_button_insets(
      const text::TextSystem& text) const override;
  void draw_spinner_button(DrawContext& context, gfx::Rect& rect,
                           const gfx::Color& base, ControlStateFlags flags,
                           BorderFlags borders) const override;

  [[nodiscard]] std::optional<gfx::Color> text_control_background(
      const Palette& palette, const gfx::Color& panel,
      ControlStateFlags flags) const override;
  [[nodiscard]] text::FontRole button_font_role() const override;
  [[nodiscard]] text::FontRole group_label_font_role() const override;
  [[nodiscard]] text::FontRole column_title_font_role() const override;
  [[nodiscard]] gfx::Color column_title_text_color(
      const Palette& palette) const override;
  [[nodiscard]] Insets button_focus_insets(
      const text::TextSystem& text, ControlStateFlags flags) const override;
  void draw_button_focus_ring(DrawContext& context, const gfx::Rect& rect,
                              const gfx::Color& base,
                              ControlStateFlags flags) const override;

 private:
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

  std::shared_ptr<const ControlLook> base_;
};

}  // namespace adwaitalook::details
