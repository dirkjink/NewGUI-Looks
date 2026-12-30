// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libngui/gfx/color.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/palette.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace icewmlook::details {

/// The window frame of the look IceWM (docs/icewm-look.md, "Window frame"):
/// a frame with the edges of a button in the accent, and a title bar that gets
/// from white to the color of titles, with the title at its left end and the
/// buttons at its right one.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the frame alone, narrower
/// as that of dialogs, windows
/// without border nothing. The border resizes the window at every edge and
/// corner.
class IceWMWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit IceWMWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return How many buttons the title bar has.
  [[nodiscard]] int button_count() const;
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  [[nodiscard]] bool is_enabled(Region button) const;
  /// \return How wide the frame is: that of dialogs is narrower.
  [[nodiscard]] float border_width() const;
  /// Draws the title bar with its buttons and the title.
  /// \param context What to draw with.
  void draw_title_bar(ngui::look::DrawContext& context) const;
  /// Draws a button.
  /// \param context What to draw with.
  /// \param button Which one.
  /// \param top The color of the title bar at its upper edge.
  /// \param bottom The color of the title bar at its lower edge.
  void draw_button(ngui::look::DrawContext& context, Region button,
                   const ngui::gfx::Color& top,
                   const ngui::gfx::Color& bottom) const;
  /// Draws the title at the left end of its room.
  /// \param context What to draw with.
  /// \param box The title bar without its buttons.
  void draw_title(ngui::look::DrawContext& context,
                  const ngui::gfx::Rect& box) const;
};

}  // namespace icewmlook::details
