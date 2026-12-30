// SPDX-FileCopyrightText: 2026 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#pragma once

#include <gtest/gtest.h>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/skia_backend.hpp>
#include <libngui/test/image.hpp>
#include <libngui/test/render.hpp>

#include <utility>

namespace lookcommon::testing {

// What was drawn on \a canvas, rendered by Skia; fails the test and gives back
// an empty image if that fails.
inline ngui::test::Image render(ngui::gfx::Canvas& canvas) {
  ngui::gfx::SkiaBackend backend;
  auto image = ngui::test::render_to_image(backend, *canvas.finish());
  if (!image.has_value()) {
    ADD_FAILURE() << image.error().message;
    return {};
  }
  return *std::move(image);
}

}  // namespace lookcommon::testing
