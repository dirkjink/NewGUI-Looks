// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libnextsteplook/private/nextstep_colors.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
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
class NextstepWindowDecorator final : public lookcommon::WindowFrame {
 public:
  explicit NextstepWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;

 private:
  /// \return Whether there is a bar below the content that resizes the window.
  [[nodiscard]] bool has_resize_bar() const;
  /// \return The title bar's width: the content's, but at least room for the
  /// buttons.
  [[nodiscard]] float bar_width() const override;
  /// \return How far the bar's corners reach along it: at most half of it.
  [[nodiscard]] float corner_length() const;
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
