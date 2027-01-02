// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_look.hpp>
#include <libjugendstillook/jugendstil_tree.hpp>
#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_fonts.hpp>
#include <libjugendstillook/private/jugendstil_tree_drawing.hpp>

#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/handler.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/message.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/view.hpp>
#include <libngui/widgets/button.hpp>
#include <libngui/widgets/outline_list_view.hpp>
#include <libngui/widgets/scroll_bar.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace jugendstillook {
namespace {
using namespace details;
using namespace details::tree;
using ngui::View;
using ngui::layout::Orientation;
using ngui::widgets::OutlineListView;
using ngui::widgets::ScrollBar;
namespace text = ngui::text;

constexpr auto clear_selection = ngui::four_char_code("JCLR");
constexpr auto scroll_home = ngui::four_char_code("JTOP");

struct Frame {
  float unit;
  float bar;
  float top;
  float right;
  float bottom;
};

Frame geometry(gfx::Rect box, const text::TextSystem& system) {
  const float natural =
      std::max(.75F, system.font_size(text::FontRole::plain) / 17);
  const auto unit =
      std::max(0.F, std::min({natural, box.width() / 320, box.height() / 210}));
  return {.unit = unit,
          .bar = std::round(32 * unit),
          .top = std::round(68 * unit),
          .right = box.x1 - std::round(42 * unit),
          .bottom = box.y1 - std::round(42 * unit)};
}

// NewGUI disables both arrows when the range is empty. The illustration
// also dims just the arrow pointing beyond the current end of the range.
class TreeBar final : public ScrollBar {
 public:
  using ScrollBar::ScrollBar;

  void draw(DrawContext& ctx) override {
    ScrollBar::draw(ctx);
    const auto [low, high] = range();
    if (low >= high || (value() > low && value() < high) || is_overlay() ||
        look().info().id != jugendstil_look_id) {
      return;
    }
    const auto box = bounds().inset_by_copy(1, 1);
    const bool vertical = orientation() == Orientation::vertical;
    const auto side = vertical ? box.width() : box.height();
    if (side < 22) {
      return;
    }
    const bool first = value() == low;
    const auto x = first ? box.x0 : box.x1 - side;
    const auto y = first ? box.y0 : box.y1 - side;
    using ngui::look::ArrowDirection;
    const auto back = vertical ? ArrowDirection::up : ArrowDirection::left;
    const auto forward =
        vertical ? ArrowDirection::down : ArrowDirection::right;
    scroll_button(ctx, {x, y, x + side, y + side}, first ? back : forward,
                  ngui::look::ControlState::disabled, false);
  }
};

class Action final : public ngui::widgets::Button {
 public:
  explicit Action(bool reset)
      : Button(reset ? "tree_home" : "tree_clear",
               reset ? "Scroll to origin" : "Clear selection",
               std::make_unique<ngui::Message>(reset ? scroll_home
                                                     : clear_selection)),
        reset_(reset) {
    set_view_color(std::nullopt);
  }
  void attached_to_window() override {
    Button::attached_to_window();
    if (!set_target(parent())) {
      set_enabled(false);
    }
  }
  void draw(DrawContext& ctx) override {
    const auto box = bounds();
    const auto at = center(box);
    const auto side = std::min(box.width(), box.height());
    const auto scale = side / (reset_ ? 32.F : 44.F);
    const auto fill = value() != 0 ? brass : enamel;
    if (reset_) {
      ctx.canvas.fill_rrect(
          {.rect = box, .radii = gfx::Radii::uniform(8 * scale)},
          {.color = fill});
      ctx.canvas.stroke_rrect({.rect = box.inset_by_copy(1, 1),
                               .radii = gfx::Radii::uniform(8 * scale)},
                              {.color = trim, .stroke_width = 1.3F});
      ctx.canvas.stroke_rrect({.rect = box.inset_by_copy(3, 3),
                               .radii = gfx::Radii::uniform(6 * scale)},
                              {.color = trim, .stroke_width = .8F});
    } else if (value() != 0 || is_focus()) {
      ctx.canvas.fill_ellipse(disk(at, side * .44F),
                              {.color = value() != 0 ? brass : focus});
    }
    if (is_focus()) {
      ctx.canvas.stroke_rrect({.rect = box.inset_by_copy(2, 2),
                               .radii = gfx::Radii::uniform(side * .25F)},
                              {.color = ivory, .stroke_width = 1.5F});
    }
    motif(ctx.canvas, reset_ ? Motif::home : Motif::clear,
          {.at = at, .x = scale, .y = scale});
  }

 private:
  bool reset_;
};

void heading(DrawContext& ctx, const Frame& frame, gfx::Rect box,
             std::string_view title) {
  const auto u = frame.unit;
  const auto width = box.width();
  const float mid = width / 2;
  const float cy = frame.top / 2;
  auto& canvas = ctx.canvas;
  const auto edge = ctx.palette.is_dark() ? gold : trim;
  const auto base = ctx.palette.is_dark() ? gold : enamel;
  canvas.save();
  canvas.clip_rrect({.rect = box.inset_by_copy(3 * u, 3 * u),
                     .radii = gfx::Radii::uniform(17 * u)});
  motif(canvas, Motif::left_cap, {.at = {0, 0}, .x = u, .y = u});
  motif(canvas, Motif::right_cap, {.at = {width, 0}, .x = u, .y = u});
  flower(canvas, TreeFlower::poppy, {36 * u, cy}, 1.39F * u);
  auto font = title_font(ctx.text);
  font.size = 26 * u;
  const float room_for_title = std::max(0.F, width - (160 * u));
  const auto title_width = ctx.text.string_width(title, font);
  if (title_width > room_for_title) {
    font.size *= std::max(.72F, room_for_title / title_width);
  }
  const auto shown =
      ctx.text.truncate(title, room_for_title, text::TruncationMode::end, font);
  const float half = ctx.text.string_width(shown, font) / 2;
  const auto h = ctx.text.height(font);
  ctx.text.shape(shown, font)
      .draw(canvas, {mid - half, cy + ((h.ascent - h.descent) / 2)},
            {.color = lettering(ctx.palette, false)});
  for (const float sign : {1.F, -1.F}) {
    const float start = sign > 0 ? 71.56F * u : width - (65.74F * u);
    const float stop = mid - (sign * (half + 20 * u));
    const float room = (stop - start) * sign;
    if (room < 34 * u) {
      continue;
    }
    const auto size = std::min(u, room / 119);
    motif(canvas, Motif::spray,
          {.at = {start, cy}, .x = size * sign, .y = size});
    const float from = start + (sign * size * 103);
    canvas.fill_rect({std::min(from, stop), cy - (.6F * u),
                      std::max(from, stop), cy + (.6F * u)},
                     {.color = edge});
    diamond(canvas, {stop, cy}, 7 * size, 3 * size, edge);
  }
  canvas.fill_rect(
      {3 * u, frame.top - (1.6F * u), width - (3 * u), frame.top - (.3F * u)},
      {.color = base});
  canvas.fill_rect(
      {5 * u, frame.top + (.5F * u), width - (5 * u), frame.top + (1.5F * u)},
      {.color = edge});
  motif(canvas, Motif::divider, {.at = {mid, frame.top}, .x = u, .y = u});
  canvas.restore();
}

void place(View* child, float x, float y, float width, float height) {
  child->move_to({std::round(x), std::round(y)});
  child->resize_to(std::max(0.F, std::round(width)),
                   std::max(0.F, std::round(height)));
}

class TreeFrame final : public View {
 public:
  TreeFrame(std::unique_ptr<OutlineListView> list, std::string_view title)
      : View("tree_frame", ngui::ViewFlag::will_draw |
                               ngui::ViewFlag::frame_events |
                               ngui::ViewFlag::full_update_on_resize),
        title_(title) {
    set_view_color(std::nullopt);
    set_explicit_min_size({240, 180});
    set_explicit_preferred_size({838, 471});
    list->set_accessible_name(title);
    // list_ names a child: invalidate_layout() runs in here already.
    auto* const added = list.get();
    add_child(std::move(list));
    list_ = added;
    auto across = std::make_unique<TreeBar>("tree_horizontal", list_, 0, 0,
                                            Orientation::horizontal);
    horizontal_ = across.get();
    add_child(std::move(across));
    auto down = std::make_unique<TreeBar>("tree_vertical", list_, 0, 0,
                                          Orientation::vertical);
    vertical_ = down.get();
    add_child(std::move(down));
    clear_ = add_child(std::make_unique<Action>(false));
    home_ = add_child(std::make_unique<Action>(true));
  }

  // NewGUI calls this after an application took a child out. The list may be
  // destroyed next, so the frame and its bars must let go of it here.
  void invalidate_layout(bool descendants = false) override {
    if (list_ != nullptr && list_->parent() != this) {
      const View* const released = std::exchange(list_, nullptr);
      for (auto* bar : {horizontal_, vertical_}) {
        if (bar != nullptr && bar->target() == released) {
          bar->set_target(static_cast<View*>(nullptr));
        }
      }
      invalidate();
    }
    View::invalidate_layout(descendants);
  }

  void do_layout() override {
    const auto box = bounds();
    const auto frame = geometry(box, text::TextSystem::get_default());
    const auto [u, bar, top, right, bottom] = frame;
    place(horizontal_, 13 * u, bottom, right - (18 * u), bar);
    place(vertical_, right, top + (4 * u), bar, bottom - top - (9 * u));
    place(clear_, box.x1 - (57 * u), 12 * u, 44 * u, 44 * u);
    place(home_, right, bottom, bar, bar);
    if (list_ == nullptr) {
      return;
    }
    const auto padding = box.width() < 460 * u ? 6 * u : 14 * u;
    place(list_, (13 * u) + padding, top + (18 * u),
          right - (18 * u) - (2 * padding), bottom - top - (37 * u));
    if (auto* bar_x = list_->scroll_bar(Orientation::horizontal)) {
      bar_x->set_steps(std::round(38 * u), list_->bounds().width());
    }
  }

  void draw(DrawContext& ctx) override {
    const auto box = bounds();
    const auto frame = geometry(box, ctx.text);
    const auto u = frame.unit;
    if (u <= 0) {
      return;
    }
    auto& canvas = ctx.canvas;
    const auto outer = box.inset_by_copy(1.5F * u, 1.5F * u);
    const gfx::RRect shape{.rect = outer,
                           .radii = gfx::Radii::uniform(18.71F * u)};
    canvas.fill_rrect(shape, {.color = paper(ctx.palette)});
    heading(ctx, frame, box, title_);
    const auto edge = list_ != nullptr && list_->is_focus() ? focus : enamel;
    canvas.stroke_rrect(shape, {.color = edge, .stroke_width = 3 * u});
    canvas.stroke_rrect({.rect = box.inset_by_copy(4.6F * u, 4.6F * u),
                         .radii = gfx::Radii::uniform(16 * u)},
                        {.color = trim, .stroke_width = 1.55F * u});
    canvas.stroke_rrect({.rect = box.inset_by_copy(7 * u, 7 * u),
                         .radii = gfx::Radii::uniform(14 * u)},
                        {.color = trim, .stroke_width = .73F * u});
  }

  void message_received(ngui::Message* message) override {
    switch (message->what) {
      case clear_selection:
        if (list_ != nullptr) {
          list_->deselect_all();
        }
        return;
      case scroll_home:
        if (list_ != nullptr) {
          list_->scroll_to({0, 0});
        }
        return;
      default:
        View::message_received(message);
    }
  }

 private:
  std::string title_;
  // The application may take the list out; the other children are the frame's.
  OutlineListView* list_ = nullptr;
  ScrollBar* horizontal_ = nullptr;
  ScrollBar* vertical_ = nullptr;
  View* clear_ = nullptr;
  View* home_ = nullptr;
};
}  // namespace

std::unique_ptr<ngui::View> frame_tree(
    std::unique_ptr<ngui::widgets::OutlineListView> tree,
    std::string_view title) {
  if (!tree) {
    return nullptr;
  }
  return std::make_unique<TreeFrame>(std::move(tree), title);
}
}  // namespace jugendstillook
