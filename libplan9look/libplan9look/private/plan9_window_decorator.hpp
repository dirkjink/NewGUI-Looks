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

namespace plan9look::details {

/// The window frame of the look Plan 9 (docs/plan9-look.md, "Window frame"):
/// the wide, colored border of the window system rio, whose color tells the
/// active window. rio has no titles; the title is a tag of the editor Acme
/// within the border, with boxes like Acme's for the buttons.
///
/// A button the window's flags take away is left out and the others move up.
/// Windows without a title bar (bordered, modal) get the border alone, windows
/// without border nothing. The border resizes the window at every edge and
/// corner.
class Plan9WindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit Plan9WindowDecorator(const ngui::text::TextSystem& text);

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
  /// \param palette The palette drawn with.
  /// \return The color of the title and of the signs.
  [[nodiscard]] ngui::gfx::Color text_color(
      const ngui::look::Palette& palette) const;
  /// Draws \a button in \a area.
  void draw_button(ngui::look::DrawContext& context, ngui::gfx::Rect area,
                   Region button, bool pressed) const;
  void draw_title(ngui::look::DrawContext& context) const;
};

}  // namespace plan9look::details
