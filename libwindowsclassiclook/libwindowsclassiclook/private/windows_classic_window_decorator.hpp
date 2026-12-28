// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace windowsclassiclook::details {

/// The window frame of the look Windows Classic: a raised edge around the
/// window and above the content a title bar in the accent, which gets lighter
/// towards the buttons at the right: minimize, maximize and close. Without the
/// focus the title bar is gray.
///
/// A button the window's flags take away is gray; minimize and maximize are
/// left out when the window has neither, and in floating windows, whose title
/// bar is lower. Windows without a title bar (bordered, modal) get the edge
/// alone, windows without border nothing. The frame resizes the window at every
/// edge and corner.
class WindowsClassicWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit WindowsClassicWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return How wide the frame is beside the content.
  [[nodiscard]] float border_width() const;
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// \return Whether the title bar shows \a button, even if disabled.
  [[nodiscard]] bool is_shown(Region button) const;
  /// \return Where \a button is drawn, empty if it is not shown.
  [[nodiscard]] ngui::gfx::Rect button_area(Region button) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_caption(ngui::look::DrawContext& context) const;
};

}  // namespace windowsclassiclook::details
