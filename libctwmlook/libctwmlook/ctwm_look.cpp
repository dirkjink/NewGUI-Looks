// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libctwmlook/ctwm_look.hpp>

#include <libctwmlook/private/ctwm_variant.hpp>
#include <libctwmlook/private/ctwm_window_decorator.hpp>

#include <libathenalook/athena_look.hpp>
#include <libngui/error.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/look/look_registry.hpp>
#include <libngui/look/window_decorator.hpp>
#include <libngui/text/text_system.hpp>

#include <expected>
#include <memory>
#include <string>

namespace ctwmlook {

namespace {

std::unique_ptr<ngui::look::WindowDecorator> create_frame(
    const ngui::text::TextSystem& text) {
  return std::make_unique<details::CtwmWindowDecorator>(text);
}

}  // namespace

std::unique_ptr<ngui::look::ControlLook> details::make_ctwm_look() {
  return athenalook::create_athena_variant(
      {.id = ctwm_look_id,
       .display_name = "ctwm",
       .palette = ctwm_palette,
       .create_window_decorator = create_frame});
}

std::shared_ptr<const ngui::look::ControlLook> create_ctwm_look() {
  return details::make_ctwm_look();
}

std::expected<void, ngui::Error> register_ctwm_look(
    ngui::look::LookRegistry& registry) {
  return registry.add(std::string(ctwm_look_id), create_ctwm_look);
}

}  // namespace ctwmlook
