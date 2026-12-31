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

namespace windowmakerlook::details {

/// The colors of a title bar in its upper left and in its lower right corner.
struct TitleColors {
  ngui::gfx::Color start{};
  ngui::gfx::Color end{};
};

/// The window frame of the look Window Maker (docs/looks/windowmaker-look.md,
/// "Window frame"): a black line around the window, a title bar in the accent
/// with the button that minimizes at its left end and the one that closes at
/// its right one, and a bar below the content, which resizes the window.
///
/// A button the window's flags take away is left out, and the title bar takes
/// its room. A window that cannot be resized has no bar below. Windows without
/// a title bar (bordered, modal) get the line and that bar alone, windows
/// without border nothing.
class WindowMakerWindowDecorator final : public lookcommon::WindowFrame {
 public:
  explicit WindowMakerWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;

 private:
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const override;
  /// \return How high the bar is that resizes the window; 0 without one.
  [[nodiscard]] float resize_bar_height() const;
  /// Draws the title bar with its buttons and the title.
  /// \param context What to draw with.
  void draw_title_bar(ngui::look::DrawContext& context) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  /// \param colors The colors of the title bar.
  void draw_button(ngui::look::DrawContext& context, Region button,
                   const TitleColors& colors) const;
  /// Draws the bar that resizes the window.
  /// \param context What to draw with.
  void draw_resize_bar(ngui::look::DrawContext& context) const;
  /// Draws the title at the left end of its room.
  /// \param context What to draw with.
  /// \param box The title bar without its buttons.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& box) const;
};

}  // namespace windowmakerlook::details
