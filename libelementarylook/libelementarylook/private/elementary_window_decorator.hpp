// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace elementarylook::details {

/// The window frame of the elementary look: a title bar with the bold title in
/// its middle, the button that closes at its left, the one that maximizes at
/// its right, round corners, a line around the window and a shadow.
///
/// elementary has no button that minimizes; a window that asks for one gets it
/// beside the one that maximizes. A button the window's flags take away is left
/// out. Windows without a title bar (bordered, modal) get the line and the
/// shadow, windows without border nothing. The window resizes at every edge and
/// corner, from outside it, in its shadow.
class ElementaryWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit ElementaryWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  [[nodiscard]] Region region_at(ngui::gfx::Point where) const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  [[nodiscard]] ngui::gfx::RRect content_shape() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  void state_changed(Change change) override;

 private:
  /// \return The window with its title bar, without the shadow.
  [[nodiscard]] ngui::gfx::Rect frame_rect() const;
  [[nodiscard]] bool has_title_bar() const;
  [[nodiscard]] bool has_border() const;
  /// \return How many buttons the title bar has.
  [[nodiscard]] int button_count() const;
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  /// \return The radius of the window's lower corners.
  [[nodiscard]] float bottom_radius() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace elementarylook::details
