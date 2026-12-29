// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libkde1look/private/kde1_colors.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace kde1look::details {

/// The window frame of the look KDE 1: a raised edge around the window, a
/// marked corner from which one resizes it, and above the content the title in
/// a sunken box that goes over from the accent to black. Without the focus the
/// title is gray and has no box.
///
/// Minimize, maximize and close stand at the right as embossed signs, which get
/// an edge under the mouse. What a window does without is left out, and the
/// others move up. Windows without a title bar (bordered, modal) get the edge
/// alone, windows without border nothing. The frame resizes the window at every
/// edge and corner.
class Kde1WindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit Kde1WindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return The title bar's width: the content's, but at least room for the
  /// buttons.
  [[nodiscard]] float bar_width() const;
  /// \return The room of the buttons the window has, with the gap between them.
  [[nodiscard]] float buttons_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  static void draw_corner(ngui::gfx::Canvas& canvas,
                          const ngui::gfx::Rect& frame, const Shades& shades);
  void draw_button(ngui::look::DrawContext& context, Region button) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace kde1look::details
