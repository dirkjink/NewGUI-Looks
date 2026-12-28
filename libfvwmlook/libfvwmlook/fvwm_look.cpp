// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libfvwmlook/fvwm_look.hpp>

#include <libfvwmlook/private/fvwm_variant.hpp>
#include <libfvwmlook/private/fvwm_window_decorator.hpp>

#include <libathenalook/athena_look.hpp>
#include <libngui/error.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <expected>
#include <memory>
#include <string>

namespace fvwmlook {

namespace {

std::unique_ptr<ngui::look::WindowDecorator> create_frame(
    const ngui::text::TextSystem& text) {
  return std::make_unique<details::FvwmWindowDecorator>(text);
}

}  // namespace

std::unique_ptr<ngui::look::ControlLook> details::make_fvwm_look() {
  return athenalook::create_athena_variant(
      {.id = fvwm_look_id,
       .display_name = "fvwm",
       .palette = fvwm_palette,
       .create_window_decorator = create_frame});
}

std::shared_ptr<const ngui::look::ControlLook> create_fvwm_look() {
  return details::make_fvwm_look();
}

std::expected<void, ngui::Error> register_fvwm_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(fvwm_look_id), create_fvwm_look);
}

}  // namespace fvwmlook
