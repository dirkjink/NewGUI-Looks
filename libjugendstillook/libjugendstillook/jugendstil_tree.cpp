// SPDX-FileCopyrightText: 2027 The NewGUI Authors
//
// SPDX-License-Identifier: MIT

#include <libjugendstillook/jugendstil_tree.hpp>

#include <libjugendstillook/jugendstil_look.hpp>
#include <libjugendstillook/private/jugendstil_colors.hpp>
#include <libjugendstillook/private/jugendstil_drawing.hpp>
#include <libjugendstillook/private/jugendstil_fonts.hpp>
#include <libjugendstillook/private/jugendstil_tree_drawing.hpp>

#include <libngui/app_defs.hpp>
#include <libngui/error.hpp>
#include <libngui/gfx/canvas.hpp>
#include <libngui/gfx/color.hpp>
#include <libngui/gfx/icon.hpp>
#include <libngui/gfx/path.hpp>
#include <libngui/gfx/point.hpp>
#include <libngui/gfx/rect.hpp>
#include <libngui/gfx/rrect.hpp>
#include <libngui/interface_defs.hpp>
#include <libngui/look/control_look.hpp>
#include <libngui/message.hpp>
#include <libngui/text/font.hpp>
#include <libngui/text/text_system.hpp>
#include <libngui/view.hpp>
#include <libngui/widgets/list_item.hpp>
#include <libngui/widgets/list_view.hpp>
#include <libngui/widgets/outline_list_view.hpp>
#include <libngui/widgets/scroll_bar.hpp>
#include <libngui/widgets/string_item.hpp>
#include <libngui/window.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace jugendstillook {
namespace {
using namespace details;
using namespace details::tree;
namespace text = ngui::text;
using ngui::View;
using ngui::look::ControlState;
using ngui::widgets::ListItem;
using ngui::widgets::OutlineListView;
using ngui::widgets::StringItem;

bool styled(const View& owner) {
  return owner.look().info().id == jugendstil_look_id;
}

text::FontSpec label_font(const text::TextSystem& system,
                          const text::Font* custom) {
  return custom != nullptr ? custom->spec() : body_font(system);
}

// Federo has a smaller x-height than the sample lettering. Use the extra
// room in a botanical row, but leave an application's explicit font alone.
text::FontSpec entry_font(text::FontSpec font, const text::Font* custom) {
  if (custom == nullptr) {
    font.size *= 22.0F / 17;
  }
  return font;
}

text::FontSpec detail_font(text::FontSpec font) {
  font.size *= 16.0F / 17;
  return font;
}

// All distances in the source drawing are relative to its 17 pixel text.
// The diagram, the labels and the native latch hit test share these measures.
struct Metrics {
  float scale;
  float step;
  float margin;
  float gap;
  float width;

  [[nodiscard]] float axis(std::uint32_t level) const {
    return margin + (10 * scale) + (static_cast<float>(level) * step);
  }
  [[nodiscard]] float icon(std::uint32_t level) const {
    return axis(level) + (24 * scale) + gap;
  }
  [[nodiscard]] float text_left(std::uint32_t level) const {
    return icon(level) + (14 * scale) + gap;
  }
  [[nodiscard]] float room(std::uint32_t level) const {
    return width - text_left(level) - margin;
  }
  [[nodiscard]] bool stack(std::uint32_t level) const {
    return room(level) < 325 * scale;
  }
};

Metrics metrics(float size, float width) {
  const float scale = size / 17;
  return {.scale = scale,
          .step = std::clamp(width * .085F, 18 * scale, 34 * scale),
          .margin = std::min(11 * scale, std::floor(width * .031F)),
          .gap = std::min(10 * scale, std::floor(width * .023F)),
          .width = width};
}

class Entry final : public StringItem {
 public:
  explicit Entry(TreeEntry data)
      : StringItem(data.label, data.level, data.expanded),
        detail_(data.detail),
        flower_(data.flower) {}

  void update(View* owner, const text::TextSystem& system,
              const text::Font* custom) override;
  [[nodiscard]] std::string accessible_name() const override {
    return detail_.empty() ? text() : text() + ", " + detail_;
  }
  [[nodiscard]] std::string_view detail() const { return detail_; }
  [[nodiscard]] TreeFlower symbol() const { return flower_; }

 private:
  std::string detail_;
  TreeFlower flower_;
};

struct Node {
  const ListItem* item = nullptr;
  const Node* parent = nullptr;
  const Node* last_child = nullptr;
  std::int32_t children = 0;
};

// One linear pass over the full outline, including hidden descendants.
// Pointers stay valid because the complete vector is allocated up front.
// No arrays indexed by an application's (possibly sparse) outline levels.
std::vector<Node> branches(const OutlineListView& list) {
  const auto count = list.full_list_count_items();
  std::vector<Node> nodes(static_cast<std::size_t>(count));
  std::vector<Node*> ancestors;
  for (std::int32_t i = 0; i < count; ++i) {
    auto& node = nodes.at(static_cast<std::size_t>(i));
    node.item = list.full_list_item_at(i);
    while (!ancestors.empty() && ancestors.back()->item->outline_level() >=
                                     node.item->outline_level()) {
      ancestors.pop_back();
    }
    if (!ancestors.empty()) {
      auto* parent = ancestors.back();
      ++parent->children;
      parent->last_child = &node;
      node.parent = parent;
    }
    ancestors.push_back(&node);
  }
  return nodes;
}

struct Row {
  gfx::Rect frame{};
  Metrics grid{};
  text::FontSpec font;
  ControlStateFlags flags;
};

void draw_branches(gfx::Canvas& canvas, const Node& node, const Row& row,
                   gfx::Color line) {
  const auto scale = row.grid.scale;
  const auto x = row.grid.axis(node.item->outline_level());
  const auto y = center(row.frame).y;
  const auto width = std::max(.85F, scale);
  const auto stem = [&](float at, float top) {
    canvas.fill_rect(
        {at - (width / 2), top, at + (width / 2), row.frame.y1 + .2F},
        {.color = line});
  };
  if (node.children > 0 && node.item->is_expanded()) {
    stem(x, y + (9 * scale));
  }
  for (const Node* n = &node; n->parent != nullptr; n = n->parent) {
    const auto u = row.grid.axis(n->parent->item->outline_level());
    if (n->parent->last_child != n) {
      stem(u, row.frame.y0 - .2F);
    }
    if (n == &node) {
      const auto end = x + ((node.children > 0 ? -12.F : 10.F) * scale);
      guide(canvas, {u, row.frame.y0 - .2F}, y, end, line,
            node.children == 0 && row.grid.step >= 16 * scale, scale);
    }
  }
}

// Federo has a single upright face. Slant only the secondary label,
// preserving shaped glyph positions and falling back to normal text when
// the host cannot provide outline data for a glyph.
void slant(gfx::Path& into, const gfx::Path& from, gfx::Point origin) {
  auto points = from.points();
  const auto next = [&] {
    const auto p = points.front();
    points = points.subspan(1);
    return gfx::Point{origin.x + p.x - (.2F * p.y), origin.y + p.y};
  };
  for (const auto verb : from.verbs()) {
    switch (verb) {
      case gfx::PathVerb::move:
        into.move_to(next());
        break;
      case gfx::PathVerb::line:
        into.line_to(next());
        break;
      case gfx::PathVerb::cubic: {
        const auto first = next();
        const auto second = next();
        into.cubic_to(first, second, next());
        break;
      }
      case gfx::PathVerb::close:
        into.close();
        break;
    }
  }
}

// Whether a glyph without an outline stands for a space. The prefixes cover
// the no-break, typographic and ideographic spaces; the visible characters
// that share them have outlines.
bool is_blank(const text::ShapedText& shaped, std::size_t glyph) {
  if (glyph >= shaped.clusters.size() ||
      shaped.clusters.at(glyph) >= shaped.text.size()) {
    return false;
  }
  const auto rest =
      std::string_view(shaped.text).substr(shaped.clusters.at(glyph));
  return std::ranges::any_of(
      std::to_array<std::string_view>(
          {" ", "\t", "\xC2\xA0", "\xE2\x80", "\xE2\x81", "\xE3\x80\x80"}),
      [rest](std::string_view space) { return rest.starts_with(space); });
}

bool write_slanted(DrawContext& ctx, const text::ShapedText& shaped,
                   gfx::Point origin, gfx::Color ink_color) {
  gfx::Path line;
  for (std::size_t i = 0; i < shaped.glyphs.size(); ++i) {
    const auto glyph = ctx.text.glyph_outline(
        shaped.font_of(i), shaped.glyphs.at(i), shaped.size_px);
    // A color bitmap, such as an emoji, has an empty outline.
    if (!glyph || (glyph->verbs().empty() && !is_blank(shaped, i))) {
      return false;
    }
    const auto at = shaped.positions.at(i);
    slant(line, *glyph, {origin.x + at.x, origin.y + at.y});
  }
  ctx.canvas.fill_path(line, {.color = ink_color});
  return true;
}

void write(DrawContext& ctx, std::string_view label, text::FontSpec font,
           gfx::Point middle_left, gfx::Color ink_color, bool italic = false) {
  const auto height = ctx.text.height(font);
  const gfx::Point origin{
      middle_left.x, middle_left.y + ((height.ascent - height.descent) / 2)};
  const auto shaped = ctx.text.shape(label, font);
  if (!italic || !write_slanted(ctx, shaped, origin, ink_color)) {
    shaped.draw(ctx.canvas, origin, {.color = ink_color});
  }
}

float badge_width(float scale, std::int32_t count) {
  return scale *
         std::max(27.F,
                  (static_cast<float>(std::to_string(count).size()) * 8) + 13);
}

float count_space(const Node& node, const Metrics& grid) {
  const auto room = grid.room(node.item->outline_level());
  if (node.children == 0 || room <= 135 * grid.scale) {
    return 0;
  }
  const auto space = badge_width(grid.scale, node.children) + grid.gap;
  if (room < 200 * grid.scale &&
      node.item->width() + space > room + grid.margin) {
    return 0;
  }
  return space;
}

float row_width(const Node& node, const Metrics& grid) {
  return grid.text_left(node.item->outline_level()) + node.item->width() +
         count_space(node, grid);
}

void badge(DrawContext& ctx, const Row& row, std::int32_t count,
           gfx::Color color) {
  const auto scale = row.grid.scale;
  const auto y = center(row.frame).y;
  const auto right = row.frame.x1 - row.grid.margin;
  const auto width = badge_width(scale, count);
  const gfx::Rect box{right - width, y - (9.4F * scale), right,
                      y + (9.4F * scale)};
  const auto digits = std::to_string(count);
  auto font = row.font;
  font.size = 14.5F * scale;
  const auto at = center(box);
  ctx.canvas.stroke_rrect(
      {.rect = box, .radii = gfx::Radii::uniform(8 * scale)},
      {.color = trim, .stroke_width = std::max(.8F, scale)});
  write(ctx, digits, font,
        {at.x - (ctx.text.string_width(digits, font) / 2), y}, color);
}

void draw_icon(DrawContext& ctx, const Node& node, const Row& row,
               const StringItem& label, const Entry* entry) {
  const float scale = row.grid.scale;
  const auto x = row.grid.axis(node.item->outline_level());
  const auto y = center(row.frame).y;
  const gfx::Point icon{row.grid.icon(label.outline_level()), y};
  if (node.children > 0) {
    latch(ctx.canvas, disk({x, y}, 10 * scale), label.is_expanded(), row.flags);
    motif(ctx.canvas,
          label.is_expanded() ? Motif::folder_open : Motif::folder_closed,
          {.at = icon, .x = scale, .y = scale});
  } else if (label.icon()) {
    const auto& image = *label.icon();
    const auto size = image.size();
    image.draw(ctx.canvas, {icon.x - (size.w / 2), icon.y - (size.h / 2)},
               ctx.scale);
  } else {
    flower(ctx.canvas, entry != nullptr ? entry->symbol() : TreeFlower::leaf,
           icon, scale);
  }
}

void draw_entry(DrawContext& ctx, const Node& node, const Row& row,
                const StringItem& label) {
  const auto scale = row.grid.scale;
  const auto y = center(row.frame).y;
  const auto selected = row.flags.has(ControlState::activated);
  const auto& palette = ctx.palette;
  auto color = lettering(palette, selected);
  if (!node.item->is_enabled()) {
    color = mix(color, selected ? selection(palette) : paper(palette), .42F);
  }
  const auto* entry = dynamic_cast<const Entry*>(&label);
  draw_icon(ctx, node, row, label, entry);
  const auto left = row.grid.text_left(label.outline_level());
  const auto count = count_space(node, row.grid);
  if (count > 0) {
    badge(ctx, row, node.children, color);
  }
  const auto detail = entry != nullptr ? entry->detail() : std::string_view{};
  auto right = row.frame.x1 - row.grid.margin - (2 * scale) - count;
  const bool stacked = !detail.empty() && row.grid.stack(label.outline_level());
  if (!detail.empty()) {
    const auto secondary = detail_font(row.font);
    const auto reserve = stacked ? 0.F : 48 * scale;
    const auto shown =
        ctx.text.truncate(detail, std::max(0.F, right - left - reserve),
                          text::TruncationMode::end, secondary);
    const auto detail_left =
        stacked ? left : right - ctx.text.string_width(shown, secondary);
    const auto detail_y = stacked ? y + (12 * scale) : y;
    write(ctx, shown, secondary, {detail_left, detail_y},
          color.with_alpha(selected ? .98F : .87F), ctx.font == nullptr);
    if (!stacked) {
      right = detail_left - (2 * row.grid.gap);
    }
  }
  const auto primary =
      entry != nullptr ? entry_font(row.font, ctx.font) : row.font;
  const auto name = ctx.text.truncate(label.text(), std::max(0.F, right - left),
                                      text::TruncationMode::end, primary);
  write(ctx, name, primary, {left, stacked ? y - (10 * scale) : y}, color);
}

ControlStateFlags row_state(const ListItem& item, bool hot, bool active) {
  ControlStateFlags flags;
  if (item.is_selected()) {
    flags |= ControlState::activated;
  }
  if (!item.is_enabled()) {
    flags |= ControlState::disabled;
  }
  if (hot) {
    flags |= ControlState::hover;
  }
  if (active) {
    flags |= ControlState::focused;
  }
  return flags;
}

class TreeList final : public OutlineListView {
 public:
  using OutlineListView::OutlineListView;

  void draw(DrawContext& ctx) override {
    if (!styled(*this)) {
      OutlineListView::draw(ctx);
      return;
    }
    const auto area = bounds();
    ctx.canvas.fill_rect(area, {.color = paper(ctx.palette)});
    const auto font = label_font(ctx.text, ctx.font);
    const auto grid = metrics(font.size, area.width());
    const bool scrollable =
        scroll_bar(ngui::layout::Orientation::horizontal) != nullptr;
    const bool active =
        is_focus() && window() != nullptr && window()->is_active();
    std::int32_t visible = 0;
    for (const auto& node : branches(*this)) {
      auto* item = item_at(visible);
      if (item == nullptr) {
        break;
      }
      if (item != node.item) {
        continue;
      }
      const auto index = visible++;
      const auto frame = item_frame(index);
      if (frame.y0 >= area.y1) {
        break;
      }
      if (frame.y1 <= area.y0) {
        continue;
      }
      const auto level = item->outline_level();
      const auto width = scrollable
                             ? std::max(area.width(), row_width(node, grid))
                             : area.width();
      const Row row{.frame = {0, frame.y0, width, frame.y1},
                    .grid = grid,
                    .font = font,
                    .flags = row_state(*item, index == hover_, active)};
      row_background(ctx, row.frame, row.flags);
      const auto line =
          item->is_selected() || ctx.palette.is_dark() ? trim : twig;
      draw_branches(ctx.canvas, node, row, line);
      if (const auto* label = dynamic_cast<const StringItem*>(item)) {
        draw_entry(ctx, node, row, *label);
      } else {
        // A custom ListItem owns its content, including its icons.
        if (node.children > 0) {
          latch(ctx.canvas,
                disk({grid.axis(level), center(frame).y}, 10 * grid.scale),
                item->is_expanded(), row.flags);
        }
        auto content = row.frame;
        content.x0 = grid.axis(level) + 20 * grid.scale;
        item->draw_item(this, ctx, content,
                        lettering(ctx.palette, item->is_selected()));
      }
    }
  }

  void frame_resized(float width, float height) override {
    // ListView adjusts the bars before asking the rows for their new sizes.
    // A detail crossing the stacking threshold changes both dimensions.
    const auto previous = item_frame(count_items() - 1).y1;
    OutlineListView::frame_resized(width, height);
    if (previous != item_frame(count_items() - 1).y1 && styled(*this)) {
      OutlineListView::frame_resized(width, height);
    }
  }

  void get_preferred_size(float* width, float* height) override {
    if (!styled(*this)) {
      OutlineListView::get_preferred_size(width, height);
      return;
    }
    if (width != nullptr) {
      const auto grid = current_grid();
      *width = 0;
      std::int32_t visible = 0;
      for (const auto& node : branches(*this)) {
        if (item_at(visible) == node.item) {
          *width = std::max(*width, row_width(node, grid));
          ++visible;
        }
      }
      // ListView computes the horizontal range using the bar's width.
      // The ornamental bar overhangs the viewport by a margin at each end.
      const auto* bar = scroll_bar(ngui::layout::Orientation::horizontal);
      if (bar != nullptr && *width > bounds().width()) {
        *width += std::max(0.F, bar->bounds().width() - bounds().width());
      }
    }
    if (height != nullptr) {
      *height = item_frame(count_items() - 1).y1;
    }
  }

  void message_received(ngui::Message* message) override {
    if (message->what == ngui::msg_mouse_wheel_changed &&
        ngui::modifiers_of(*message).has(ngui::Modifier::shift) &&
        message->get_float("be:wheel_delta_x", 0) == 0 && styled(*this)) {
      auto* bar = scroll_bar(ngui::layout::Orientation::horizontal);
      if (bar != nullptr) {
        float step = 0;
        bar->get_steps(&step, nullptr);
        const auto delta = step * message->get_float("be:wheel_delta_y", 0);
        // Also at either end: the list must not start to scroll vertically.
        if (delta != 0 && bar->range().min < bar->range().max) {
          bar->set_value(bar->value() + delta);
          return;
        }
      }
    }
    OutlineListView::message_received(message);
  }

  void key_down(std::string_view bytes) override {
    if (bytes.size() == 1 && bytes.front() == ngui::keys::escape &&
        current_selection() >= 0 && styled(*this)) {
      deselect_all();
      return;
    }
    OutlineListView::key_down(bytes);
  }

  void mouse_moved(gfx::Point where, ngui::MouseTransit transit,
                   const ngui::Message* drag) override {
    const auto hot = transit == ngui::MouseTransit::entered ||
                             transit == ngui::MouseTransit::inside
                         ? index_of(where)
                         : -1;
    if (hot != hover_) {
      hover_ = hot;
      invalidate();
    }
    OutlineListView::mouse_moved(where, transit, drag);
  }

  void make_focus(bool on) override {
    if (parent() != nullptr) {
      parent()->invalidate();
    }
    OutlineListView::make_focus(on);
  }

  // Double-click and Enter use ListView's normal invocation. A caller's
  // explicit invocation or selection message always keeps its target.
  std::expected<void, ngui::Error> invoke(
      const ngui::Message* message = nullptr) override {
    if (message == nullptr && invocation_message() == nullptr &&
        styled(*this)) {
      auto* item = item_at(current_selection());
      if (item != nullptr && current_selection(1) < 0 &&
          count_items_under(item, false) > 0) {
        expand_or_collapse(item, !item->is_expanded());
        return {};
      }
    }
    return OutlineListView::invoke(message);
  }

 protected:
  gfx::Rect latch_rect(gfx::Rect frame, std::int32_t level) const override {
    if (!styled(*this)) {
      return OutlineListView::latch_rect(frame, level);
    }
    const auto grid = current_grid();
    const auto x = grid.axis(static_cast<std::uint32_t>(std::max(0, level)));
    return disk({x, center(frame).y}, 10 * grid.scale);
  }

 private:
  Metrics current_grid() const {
    return metrics(label_font(text::TextSystem::get_default(), own_font()).size,
                   bounds().width());
  }
  std::int32_t hover_ = -1;
};

void Entry::update(View* owner, const text::TextSystem& system,
                   const text::Font* custom) {
  // Any other list draws the entry as a plain StringItem, which needs the
  // baseline and the size that StringItem measures.
  if (!styled(*owner) || dynamic_cast<const TreeList*>(owner) == nullptr) {
    StringItem::update(owner, system, custom);
    return;
  }
  const auto font = label_font(system, custom);
  const auto grid = metrics(font.size, owner->bounds().width());
  const auto label = system.string_width(text(), entry_font(font, custom));
  float width = label;
  const bool stacked = !detail_.empty() && grid.stack(outline_level());
  if (!detail_.empty()) {
    const auto detail = system.string_width(detail_, detail_font(font));
    width = stacked ? std::max(label, detail) : label + detail + (2 * grid.gap);
  }
  set_width(std::ceil(width + grid.margin + (2 * grid.scale)));
  set_height(std::ceil((stacked ? 54.F : 36.F) * grid.scale));
}
}  // namespace

std::unique_ptr<ngui::widgets::OutlineListView> create_tree(
    std::string_view name, ngui::widgets::ListViewType type) {
  return std::make_unique<TreeList>(name, type);
}

std::unique_ptr<ngui::widgets::StringItem> create_tree_item(TreeEntry entry) {
  return std::make_unique<Entry>(entry);
}
}  // namespace jugendstillook
