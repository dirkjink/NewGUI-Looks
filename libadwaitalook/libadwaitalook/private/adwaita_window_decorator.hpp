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

namespace adwaitalook::details {

/// The window frame of the Adwaita look, as GTK draws it for a window without a
/// header bar of its own: a title bar with the title in its middle and round
/// buttons at its right (minimize, maximize, close), and a translucent outline
/// and a shadow around the window, which is rounded at every corner.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the outline and the
/// shadow, windows without border nothing. The window resizes at every edge
/// and corner, also a little outside it, in its shadow.
class AdwaitaWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit AdwaitaWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  [[nodiscard]] std::vector<ngui::gfx::Rect> footprint() const override;
  [[nodiscard]] ngui::gfx::RRect content_shape() const override;
  [[nodiscard]] Region region_at(ngui::gfx::Point where) const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;
  [[nodiscard]] ngui::gfx::Rect title_bar_rect() const override;
  [[nodiscard]] ngui::gfx::Rect resize_rect() const override;
  [[nodiscard]] std::vector<ResizeArea> resize_areas() const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  void state_changed(Change change) override;

 private:
  /// \return The window with its title bar and outline, without the shadow.
  [[nodiscard]] ngui::gfx::Rect frame_rect() const;
  [[nodiscard]] bool has_title_bar() const;
  [[nodiscard]] bool has_border() const;
  /// \return How many buttons the title bar has.
  [[nodiscard]] int button_count() const;
  /// \return The title bar's width inside the outline: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  /// \return The radius of the bottom corners: the top's, but not more than the
  /// content has room for; 0 without a title bar.
  [[nodiscard]] float bottom_radius() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace adwaitalook::details
