// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace keramiklook::details {

/// The window frame of the look Keramik, which KDE 3's window manager draws: a
/// title bar that gets darker downwards inside a light line, and a bubble with
/// the title that rises above it in the active window.
///
/// At the right end stand the buttons that minimize, maximize and close. Each
/// is there only if it does something, in floating windows only the last.
/// Dialogs without a title bar (modal) get the frame alone, other windows
/// without one (bordered) a line, windows without border nothing. The frame
/// resizes the window.
class KeramikWindowDecorator final : public lookcommon::ThinFrame {
 public:
  explicit KeramikWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;
  [[nodiscard]] float top_grip() const override;

 private:
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const override;
  /// \return The title bar as it is drawn, with the frame at its ends but
  /// without the room for the bubble above it.
  [[nodiscard]] ngui::gfx::Rect bar_rect() const;
  /// \return The title bar without the buttons.
  [[nodiscard]] ngui::gfx::Rect caption_rect() const;
  /// \return The color of the title.
  [[nodiscard]] ngui::gfx::Color bar_text(
      const ngui::look::Palette& palette) const;
  /// Draws the frame at the sides and below.
  void draw_frame(ngui::look::DrawContext& context) const;
  /// Draws the title bar without what stands on it.
  void draw_bar(ngui::look::DrawContext& context) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  /// Draws the bubble with the title.
  void draw_caption(ngui::look::DrawContext& context) const;
};

}  // namespace keramiklook::details
