// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libnextsteplook/private/nextstep_colors.hpp>

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace nextsteplook::details {

/// The window frame of the look NeXTSTEP, as Window Maker draws it: a black
/// line around the window, above the content the title in the accent between
/// the button that minimizes, at the left, and the one that closes, at the
/// right, and below it a bar that resizes the window. There is no button that
/// maximizes.
///
/// A button the window's flags take away is left out and the title takes its
/// place. Windows without a title bar (bordered, modal) get the line alone,
/// windows without border nothing. Without the focus the title bar is gray.
class NextstepWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit NextstepWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  [[nodiscard]] Region region_at(ngui::gfx::Point where) const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  void state_changed(Change change) override;

 private:
  /// \return The window with its title bar.
  [[nodiscard]] ngui::gfx::Rect frame_rect() const;
  [[nodiscard]] bool has_title_bar() const;
  [[nodiscard]] bool has_border() const;
  /// \return Whether there is a bar below the content that resizes the window.
  [[nodiscard]] bool has_resize_bar() const;
  /// \return The title bar's width: the content's, but at least room for the
  /// buttons.
  [[nodiscard]] float bar_width() const;
  /// \return How far the bar's corners reach along it: at most half of it.
  [[nodiscard]] float corner_length() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// \param palette The palette drawn with.
  /// \return The colors of the title bar: the accent's with the focus.
  [[nodiscard]] Shades title_shades(const ngui::look::Palette& palette) const;
  /// \param palette The palette drawn with.
  /// \return The color of the title and the buttons' symbols.
  [[nodiscard]] ngui::gfx::Color title_color(
      const ngui::look::Palette& palette) const;
  /// Draws the bar below the content.
  void draw_resize_bar(ngui::look::DrawContext& context) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace nextsteplook::details
