// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libworkbenchlook/private/workbench_colors.hpp>

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace workbenchlook::details {

/// The window frame of the look Workbench: an edge of light and shade outside,
/// one around the content, and between them the color that says whether the
/// window has the focus.
///
/// At the left of the title stands the button that closes, at the right end
/// those that maximize and minimize; the last has the sign of the button that
/// puts a window behind the others in Workbench. Each is there only if it does
/// something, in floating windows only the first. Windows without a title bar
/// (bordered, modal) get the frame alone, windows without border nothing. The
/// frame resizes the window, and in windows for documents a button in the lower
/// right corner of the content.
class WorkbenchWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit WorkbenchWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return The width between the sides of the frame: the content's, but at
  /// least what the title bar needs for its buttons.
  [[nodiscard]] float content_width() const;
  /// \return Whether the title bar shows \a button.
  [[nodiscard]] bool is_shown(Region button) const;
  /// \return The title bar without the buttons.
  [[nodiscard]] ngui::gfx::Rect caption_rect() const;
  void draw_caption(ngui::look::DrawContext& context,
                    const Shades& shades) const;
  void draw_buttons(ngui::look::DrawContext& context,
                    const Shades& shades) const;
};

}  // namespace workbenchlook::details
