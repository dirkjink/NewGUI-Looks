// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <liblookcommon/window_frame.hpp>
#include <libngui/gfx/insets.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

namespace jugendstillook::details {

/// A ruled frame with three poppy heads for the title bar actions.
class JugendstilWindowDecorator final : public lookcommon::ShadowFrame {
 public:
  explicit JugendstilWindowDecorator(const ngui::text::TextSystem& text);

  [[nodiscard]] ngui::gfx::Rect bounds() const override;
  [[nodiscard]] ngui::gfx::Rect button_rect(Region button) const override;

  [[nodiscard]] Region region_at(ngui::gfx::Point where) const override;

  void draw(ngui::look::DrawContext& context) override;

 protected:
  [[nodiscard]] ngui::gfx::Insets edges() const override;

 private:
  /// \return The title bar's width: the content's, but at
  /// least room for the buttons.
  [[nodiscard]] float bar_width() const override;
  [[nodiscard]] float button_space() const;
  [[nodiscard]] ngui::gfx::Point poppy_origin() const;
  void draw_buttons(ngui::look::DrawContext& context) const;
  void draw_title(ngui::look::DrawContext& context) const;

  float bar_height_;
};

}  // namespace jugendstillook::details
