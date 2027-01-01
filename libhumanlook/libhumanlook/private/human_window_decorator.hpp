// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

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

namespace humanlook::details {

/// The window frame of the look Human (docs/looks/human-look.md, "Window
/// frame"): a dark line with round corners, a title bar like glass with the
/// title in its middle, and at its right end the buttons, light boxes with a
/// sign.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the border alone, windows
/// without border nothing. The border resizes the window at every edge and
/// corner.
class HumanWindowDecorator final : public lookcommon::WindowFrame {
 public:
  explicit HumanWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return Where the first button begins, or the end of the title bar.
  [[nodiscard]] float buttons_left() const;
  /// Draws the title bar and the title.
  /// \param context What to draw with.
  /// \param bar Its place inside the outer line.
  void draw_bar(ngui::look::DrawContext& context,
                const ngui::gfx::Rect& bar) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// Draws the title in the middle of its part of the bar.
  /// \param context What to draw with.
  /// \param bar The place from the window's edge to the buttons.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& bar) const;
};

}  // namespace humanlook::details
