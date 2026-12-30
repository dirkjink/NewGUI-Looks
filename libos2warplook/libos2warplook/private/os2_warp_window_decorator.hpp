// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace os2warplook::details {

/// The window frame of the look OS/2 Warp: a raised frame around the window and
/// above the content a title bar in the accent, gray without the focus. The
/// buttons stand on the frame at its right: close, minimize and maximize.
///
/// The button that closes is always there, faded if the window cannot be
/// closed; the other two only where they do something, and not in floating
/// windows, whose title bar is lower. Windows without a title bar (bordered,
/// modal) get the frame alone, windows without border nothing. The frame
/// resizes the window at every edge and corner.
class Os2WarpWindowDecorator final : public lookcommon::WindowFrame {
 public:
  explicit Os2WarpWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;

 private:
  /// \return How wide the frame is beside the content, and how high above and
  /// below it.
  [[nodiscard]] ngui::gfx::Size border() const;
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const override;
  [[nodiscard]] bool is_enabled(Region button) const override;
  /// \return Whether the title bar shows \a button, even if disabled.
  [[nodiscard]] bool is_shown(Region button) const;
  /// \return Where \a button is drawn, empty if it is not shown.
  [[nodiscard]] ngui::gfx::Rect button_area(Region button) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_caption(ngui::look::DrawContext& context) const;
};

}  // namespace os2warplook::details
