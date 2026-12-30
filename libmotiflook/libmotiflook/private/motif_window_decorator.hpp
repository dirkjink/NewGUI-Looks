// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libmotiflook/private/motif_colors.hpp>

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace motiflook::details {

/// The window frame of the look Motif, as the window manager mwm draws it: a
/// raised frame in the accent around the whole window, whose corners are marked
/// off, and above the content the title between square buttons. The one of the
/// window's menu, at the left, closes the window; those that minimize and
/// maximize are at the right.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the frame alone, windows
/// without border nothing. The frame resizes the window at every edge and
/// corner. Without the focus it is gray.
class MotifWindowDecorator final : public lookcommon::WindowFrame {
 public:
  explicit MotifWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;

 private:
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const override;
  /// \param palette The palette drawn with.
  /// \return The colors of the frame: the accent's with the focus.
  [[nodiscard]] Shades frame_shades(const ngui::look::Palette& palette) const;
  /// Draws the lines across the frame where its corners begin.
  void draw_marks(ngui::gfx::Canvas& canvas, const Shades& shades) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace motiflook::details
