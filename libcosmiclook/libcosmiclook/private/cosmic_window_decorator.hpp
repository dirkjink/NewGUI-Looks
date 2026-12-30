// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace cosmiclook::details {

/// The window frame of the COSMIC look: a title bar in the window's color with
/// the bold title in its middle and round buttons at its right, which minimize,
/// maximize and close; round corners, a line around the window, with the focus
/// a wider one in the accent around that, and a shadow.
///
/// A button the window's flags take away is left out. Windows without a title
/// bar (bordered, modal) get the lines and the shadow, windows without border
/// nothing. The window resizes at every edge and corner, from outside it, on
/// its lines and in its shadow.
class CosmicWindowDecorator final : public lookcommon::ShadowFrame {
 public:
  explicit CosmicWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::RRect content_shape() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;

 private:
  /// \return The width of all buttons with the room around them.
  [[nodiscard]] float buttons_width() const;
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const override;
  /// \return The radius of the window's lower corners.
  [[nodiscard]] float bottom_radius() const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace cosmiclook::details
