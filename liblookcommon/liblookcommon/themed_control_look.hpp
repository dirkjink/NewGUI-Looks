// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

/// \file
/// \brief What the controls of the looks share: how labels are drawn, which
/// room things take and what nearly every theme decides the same way. How a
/// control looks stays in the look.

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/glyph_run.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/text/text_system.hpp>

#include <memory>
#include <optional>
#include <string_view>

namespace lookcommon {

/// The height of a text view of one line, as NewGUI's text fields have it.
/// \param text The text system whose plain font is measured.
/// \return The height, with the pixel above and below the line.
[[nodiscard]] float text_view_height(const ngui::text::TextSystem& text);

/// The measures of a theme. They belong to the theme's own font size and grow
/// with NewGUI's plain font, unless they say otherwise.
struct ControlMeasures {
  /// How the look scales a measure to the plain font.
  float (*scaled)(float length, const ngui::text::TextSystem& text) = nullptr;
  /// The room left and right of a button's label.
  float button_side_inset = 0;
  /// The room for the arrow of a button that opens a menu.
  float drop_down_room = 0;
  /// How large check boxes and radio buttons are.
  float mark_size = 0;
  /// The least room around them, such as for a focus ring; not scaled.
  float mark_room = 0;
  /// How large a switch is.
  ngui::gfx::Size switch_size{};
  /// The room around it, such as for a focus ring; not scaled.
  float switch_room = 0;
  /// How large the thumb of a horizontal slider is; a vertical one has it
  /// turned.
  ngui::gfx::Size slider_thumb{};
  /// Where the text of a list's row begins.
  float list_text_inset = 0;
  /// How wide a scroll bar is; not scaled.
  float scroll_bar_width = 0;
  /// How high the titles of columns are at the least; not scaled.
  float title_height = 0;
};

/// How a label is drawn.
struct LabelStyle {
  /// Its color, or none for NewGUI's.
  std::optional<ngui::gfx::Color> color = std::nullopt;
  /// How far it is moved to the right and down, as on a pressed button.
  float offset = 0;
  /// The color of the same text a pixel further to the right and down, below
  /// it, which makes a disabled label look engraved; or none.
  std::optional<ngui::gfx::Color> below = std::nullopt;
};

/// A look that draws its controls itself, from the measures and colors of a
/// theme.
///
/// The layout and the text of labels come from NewGUI's flat look, their colors
/// from label_style(). What a theme decides differently from the others, its
/// look overrides. Like every look it is const and without state after
/// construction.
class ThemedControlLook : public ngui::look::ControlLook {
 public:
  /// The flat look's.
  /// \return Where labels stand.
  [[nodiscard]] ngui::layout::Alignment default_label_alignment()
      const override;
  /// The flat look's.
  /// \param text The text system to measure with.
  /// \return The space between an icon and its label.
  [[nodiscard]] float default_label_spacing(
      const ngui::text::TextSystem& text) const override;
  /// The flat look's.
  /// \param text The text system to measure with.
  /// \return The space between two items.
  [[nodiscard]] float default_item_spacing(
      const ngui::text::TextSystem& text) const override;

  /// Both parts of a scroll bar's background, one after the other.
  /// \param context What to draw with.
  /// \param rect1 The part before the thumb.
  /// \param rect2 The part after it.
  /// \param base The color of the bar.
  /// \param flags Its state.
  /// \param orientation Its direction.
  void draw_scroll_bar_background(
      ngui::look::DrawContext& context, ngui::gfx::Rect& rect1,
      ngui::gfx::Rect& rect2, const ngui::gfx::Color& base,
      ngui::look::ControlStateFlags flags,
      ngui::layout::Orientation orientation) const override;
  /// Nothing: draw_scroll_bar_border() of most looks draws the groove.
  void draw_scroll_bar_background(
      ngui::look::DrawContext& /*context*/, ngui::gfx::Rect& /*rect*/,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::layout::Orientation /*orientation*/) const override;

  using ControlLook::draw_slider_bar;
  /// A bar with one color: the one with two, all of it after the thumb.
  /// \param context What to draw with.
  /// \param rect The bar.
  /// \param base The color of the panel.
  /// \param fill_color The color of the bar.
  /// \param flags Its state.
  /// \param orientation Its direction.
  void draw_slider_bar(ngui::look::DrawContext& context, ngui::gfx::Rect rect,
                       const ngui::gfx::Color& base,
                       ngui::gfx::Color fill_color,
                       ngui::look::ControlStateFlags flags,
                       ngui::layout::Orientation orientation) const override;
  /// The same thumb as draw_slider_thumb(): themes have one kind only.
  /// \param context What to draw with.
  /// \param rect The thumb.
  /// \param base The color of the panel.
  /// \param flags Its state.
  /// \param orientation The direction of the slider.
  void draw_slider_triangle(
      ngui::look::DrawContext& context, ngui::gfx::Rect& rect,
      const ngui::gfx::Color& base, ngui::look::ControlStateFlags flags,
      ngui::layout::Orientation orientation) const override;
  /// The same thumb as draw_slider_thumb(), in the theme's color.
  /// \param context What to draw with.
  /// \param rect The thumb.
  /// \param base The color of the panel.
  /// \param flags Its state.
  /// \param orientation The direction of the slider.
  void draw_slider_triangle(
      ngui::look::DrawContext& context, ngui::gfx::Rect& rect,
      const ngui::gfx::Color& base, const ngui::gfx::Color& /*fill*/,
      ngui::look::ControlStateFlags flags,
      ngui::layout::Orientation orientation) const override;

  /// A label in label_style(), where the flat look puts it.
  /// \param context What to draw with.
  /// \param label The text.
  /// \param rect The room for it.
  /// \param base The color below it.
  /// \param flags The state of its control.
  /// \param text_color The color asked for, or nullptr.
  void draw_label(ngui::look::DrawContext& context, std::string_view label,
                  ngui::gfx::Rect rect, const ngui::gfx::Color& base,
                  ngui::look::ControlStateFlags flags,
                  const ngui::gfx::Color* text_color) const override;
  /// A label in label_style().
  /// \param context What to draw with.
  /// \param label The text.
  /// \param rect The room for it.
  /// \param base The color below it.
  /// \param flags The state of its control.
  /// \param alignment Where in the room it stands.
  /// \param text_color The color asked for, or nullptr.
  void draw_label(ngui::look::DrawContext& context, std::string_view label,
                  ngui::gfx::Rect rect, const ngui::gfx::Color& base,
                  ngui::look::ControlStateFlags flags,
                  const ngui::layout::Alignment& alignment,
                  const ngui::gfx::Color* text_color) const override;
  /// A label in label_style().
  /// \param context What to draw with.
  /// \param label The text.
  /// \param base The color below it.
  /// \param flags The state of its control.
  /// \param where The start of its base line.
  /// \param text_color The color asked for, or nullptr.
  void draw_label(ngui::look::DrawContext& context, std::string_view label,
                  const ngui::gfx::Color& base,
                  ngui::look::ControlStateFlags flags,
                  const ngui::gfx::Point& where,
                  const ngui::gfx::Color* text_color) const override;
  /// A label in label_style() beside an icon.
  /// \param context What to draw with.
  /// \param label The text.
  /// \param icon The icon, or 0 for none.
  /// \param rect The room for both.
  /// \param base The color below them.
  /// \param flags The state of their control.
  /// \param alignment Where in the room they stand.
  /// \param text_color The color asked for, or nullptr.
  void draw_label(ngui::look::DrawContext& context, std::string_view label,
                  ngui::gfx::ImageHandle icon, ngui::gfx::Rect rect,
                  const ngui::gfx::Color& base,
                  ngui::look::ControlStateFlags flags,
                  const ngui::layout::Alignment& alignment,
                  const ngui::gfx::Color* text_color) const override;

  /// The flat look's, with ControlMeasures::button_side_inset and
  /// ControlMeasures::drop_down_room for buttons.
  /// \param text The text system to measure with.
  /// \param background_type The kind of background.
  /// \param flags Its state.
  /// \return The room on each side.
  [[nodiscard]] ngui::gfx::Insets background_insets(
      const ngui::text::TextSystem& text,
      ngui::look::BackgroundType background_type,
      ngui::look::ControlStateFlags flags) const override;
  /// ControlMeasures::scroll_bar_width.
  /// \return Haiku's measure: one less than the pixels.
  [[nodiscard]] float scroll_bar_width(
      const ngui::text::TextSystem& /*text*/,
      ngui::layout::Orientation /*orientation*/) const override;
  /// ControlMeasures::slider_thumb.
  /// \param text The text system to measure with.
  /// \param orientation The direction of the slider.
  /// \return Its size, turned for a vertical slider.
  [[nodiscard]] std::optional<ngui::gfx::Size> slider_thumb_size(
      const ngui::text::TextSystem& text,
      ngui::layout::Orientation orientation) const override;
  /// ControlMeasures::switch_size with ControlMeasures::switch_room around it.
  /// \param text The text system to measure with.
  /// \return Its size.
  [[nodiscard]] ngui::gfx::Size switch_size(
      const ngui::text::TextSystem& text) const override;
  /// The room around a check box, which centers it beside its label, but at
  /// least ControlMeasures::mark_room.
  /// \param text The text system to measure with.
  /// \return The room on each side.
  [[nodiscard]] ngui::gfx::Insets mark_focus_insets(
      const ngui::text::TextSystem& text) const override;

  /// The looks draw the rows of lists themselves.
  /// \return true.
  [[nodiscard]] bool list_rows_by_look() const override;
  /// A selected row in the palette's color from side to side; the themes do not
  /// mark the one under the mouse.
  /// \param context What to draw with.
  /// \param row The row. Nothing is drawn if it has no area.
  /// \param flags Its state.
  void draw_list_row(ngui::look::DrawContext& context, ngui::gfx::Rect row,
                     const ngui::gfx::Color& /*base*/,
                     ngui::look::ControlStateFlags flags,
                     ngui::look::ListKind /*kind*/) const override;
  /// ControlMeasures::list_text_inset in lists, the flat look's in outlines.
  /// \param text The text system to measure with.
  /// \param kind The kind of list.
  /// \return Where the text of a row begins.
  [[nodiscard]] float list_row_text_inset(
      const ngui::text::TextSystem& text,
      ngui::look::ListKind kind) const override;
  /// The color of lists for the sidebars too, whose text has the color of the
  /// other lists'.
  /// \param palette The palette.
  /// \return ColorRole::list_background.
  [[nodiscard]] std::optional<ngui::gfx::Color> list_background(
      const ngui::look::Palette& palette,
      ngui::look::ListKind /*kind*/) const override;
  /// ControlMeasures::title_height, or more if there is.
  /// \param height The height NewGUI would take.
  /// \return The height of the titles.
  [[nodiscard]] float column_title_height(float height) const override;
  /// The themes mark the sorted column by the arrow only.
  /// \return false.
  [[nodiscard]] bool bold_sorted_column_title() const override;
  /// The themes have no lines between the columns of a row.
  /// \return false.
  [[nodiscard]] bool column_row_dividers() const override;
  /// The themes show the focus of a menu field at the field.
  /// \return false.
  [[nodiscard]] bool highlights_menu_field_label() const override;
  /// The pages of tabs have the color of the window.
  /// \param palette The palette.
  /// \return ColorRole::panel_background.
  [[nodiscard]] std::optional<ngui::gfx::Color> tab_background(
      const ngui::look::Palette& palette) const override;
  /// The menu bar has the color of the window.
  /// \param context What to draw with.
  /// \param rect The bar.
  void draw_menu_bar_background(
      ngui::look::DrawContext& context, ngui::gfx::Rect& rect,
      const ngui::gfx::Color& /*base*/, ngui::look::ControlStateFlags /*flags*/,
      ngui::look::BorderFlags /*borders*/) const override;
  /// An open menu's title is on the color of selected menu items.
  /// \param context What to draw with.
  /// \param rect The title.
  /// \param flags Its state; only an activated one has a background.
  void draw_menu_bar_item_background(
      ngui::look::DrawContext& context, ngui::gfx::Rect& rect,
      const ngui::gfx::Color& /*base*/,
      ngui::look::ControlStateFlags flags) const override;
  /// An arrow on the ground of the scroll bar.
  /// \param context What to draw with.
  /// \param rect The button.
  /// \param base The color of the panel.
  /// \param flags Its state.
  /// \param direction Where its arrow points.
  /// \param orientation The direction of the scroll bar.
  void draw_scroll_bar_button(
      ngui::look::DrawContext& context, ngui::gfx::Rect rect,
      const ngui::gfx::Color& base, const ngui::gfx::Color& /*text*/,
      ngui::look::ControlStateFlags flags, ngui::look::ArrowDirection direction,
      ngui::layout::Orientation orientation, bool /*down*/) const override;
  /// A slider's groove has the color of the window.
  /// \param palette The palette.
  /// \return ColorRole::panel_background.
  [[nodiscard]] ngui::gfx::Color slider_bar_color(
      const ngui::look::Palette& palette,
      const ngui::gfx::Color& /*base*/) const override;
  /// Selected text is on the accent.
  /// \param palette The palette.
  /// \return ColorRole::status_bar.
  [[nodiscard]] std::optional<ngui::gfx::Color> text_selection_background(
      const ngui::look::Palette& palette,
      ngui::look::ControlStateFlags /*flags*/) const override;
  /// Text fields have the color of documents, also disabled ones.
  /// \param palette The palette.
  /// \return ColorRole::document_background.
  [[nodiscard]] std::optional<ngui::gfx::Color> text_control_background(
      const ngui::look::Palette& palette, const ngui::gfx::Color& /*panel*/,
      ngui::look::ControlStateFlags /*flags*/) const override;
  /// The titles of groups are not bold.
  /// \return FontRole::plain.
  [[nodiscard]] ngui::text::FontRole group_label_font_role() const override;

 protected:
  /// A look with the measures of its theme.
  /// \param measures The measures; ControlMeasures::scaled has to be there.
  explicit ThemedControlLook(const ControlMeasures& measures);

  /// How a label is drawn. A disabled one gets its color here only: the flat
  /// look does not pale it.
  /// \param palette The palette.
  /// \param base The color below the label.
  /// \param flags The state of its control. ControlState::is_control is there
  /// for buttons and check boxes, not for tabs.
  /// \param text_color The color asked for; none for check boxes, whose labels
  /// stand beside them.
  /// \param has_icon Whether an icon stands beside the text.
  /// \return Its color, place and what is below it.
  [[nodiscard]] virtual LabelStyle label_style(
      const ngui::look::Palette& palette, const ngui::gfx::Color& base,
      ngui::look::ControlStateFlags flags,
      const std::optional<ngui::gfx::Color>& text_color,
      bool has_icon) const = 0;

  /// NewGUI's flat look, for what a theme takes from it.
  /// \return The look.
  [[nodiscard]] const ngui::look::ControlLook& flat_look() const;

 private:
  ControlMeasures measures_;
  std::shared_ptr<const ngui::look::ControlLook> flat_;
};

}  // namespace lookcommon
