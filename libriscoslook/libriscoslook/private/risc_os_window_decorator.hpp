// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <libriscoslook/private/risc_os_colors.hpp>

#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/size.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <vector>

namespace riscoslook::details {

/// The window frame of the look RISC OS: black lines around the window and the
/// parts of its frame, which are cream with the focus and gray without, and a
/// plain title in the middle.
///
/// At the left of the title stands the button that closes, at the right end
/// those that minimize and maximize. Each is there only if it does something,
/// in floating windows only the first. Windows without a title bar (bordered,
/// modal) get the line alone, windows without border nothing. A strip outside
/// the line resizes the window, and in windows for documents a button in the
/// lower right corner of the content.
class RiscOsWindowDecorator final : public ngui::look::WindowDecorator {
 public:
  explicit RiscOsWindowDecorator(const ngui::text::TextSystem& text);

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
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const;
  /// \return Whether the title bar shows \a button.
  [[nodiscard]] bool is_shown(Region button) const;
  /// \return The title bar without the buttons.
  [[nodiscard]] ngui::gfx::Rect caption_rect() const;
  void draw_button(ngui::look::DrawContext& context, const Slab& slab,
                   Region button) const;
  void draw_caption(ngui::look::DrawContext& context, const Slab& slab) const;
};

}  // namespace riscoslook::details
