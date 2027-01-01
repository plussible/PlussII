#pragma once
#include <BI_tools/Canvas.h>
#include <BI_tools/Style.h>
#include <algorithm>
#include <map>
#include <string>
#include <vector>

// The pockets of a card: boxes inside the card that hold its content, the way paragraphs sit in a page. A card starts with one pocket, the
// main one, that holds the card's plot, number or table and fills the card. More pockets (text, for now) share the card with it. Pockets
// never overlap and never leave their card; their boxes are thousandths of the card, so the one placement engine of Canvas.h moves,
// resizes and evens them, as it does cards in a section.
namespace pluss::bi::editor::pocket {

inline constexpr std::string_view main_id = "main";

struct Pocket {
  std::string id, kind{"text"}, text;
  canvas::Rect box{};
  style::Settings style{};
};

struct Layout {
  canvas::Rect main{0, 0, canvas::whole, canvas::whole};
  style::Settings main_style{};
  std::vector<Pocket> items{};

  // The boxes in order: the main pocket, then the others.
  [[nodiscard]] std::vector<canvas::Rect> boxes() const {
    std::vector<canvas::Rect> all{main};
    for (const auto& item : items) all.push_back(item.box);
    return all;
  }
  [[nodiscard]] std::size_t index_of(std::string_view id) const {
    if (id == main_id) return 0;
    const auto at = std::find_if(items.begin(), items.end(), [&](const Pocket& item) { return item.id == id; });
    if (at == items.end()) throw pluss::Error("Unknown pocket");
    return 1 + static_cast<std::size_t>(at - items.begin());
  }
  void apply(const std::vector<canvas::Rect>& next) {
    main = next.at(0);
    for (std::size_t i = 0; i < items.size(); ++i) items[i].box = next.at(i + 1);
  }
  [[nodiscard]] style::Settings& style_of(std::string_view id) { const auto at = index_of(id); return at ? items[at - 1].style : main_style; }
};

// A new pocket. It takes free room in the card when there is some; when the main pocket fills the card, the main pocket gives up the lower
// third, so a line of text lands under the card's content.
inline Pocket& add(Layout& layout, std::string kind, std::string text) {
  if (layout.items.size() >= EditorPolicy::max_pockets) throw pluss::Error("Pocket limit reached");
  const canvas::Rect bounds{0, 0, canvas::whole, canvas::whole};
  std::optional<canvas::Rect> room;
  const auto others = layout.boxes();
  for (long h = canvas::whole / 3; h >= EditorPolicy::canvas_least && !room; h /= 2)
    for (long y = 0; y + h <= canvas::whole && !room; y += EditorPolicy::canvas_step)
      if (canvas::fits(others, {0, y, canvas::whole, h}, bounds)) room = canvas::Rect{0, y, canvas::whole, h};
  if (!room) {
    const long taken = canvas::whole / 3;
    if (layout.main.h - taken < EditorPolicy::canvas_least) throw pluss::Error("There is no room in the card for another pocket");
    layout.main.h -= taken;
    room = canvas::Rect{layout.main.x, layout.main.bottom(), layout.main.w, taken};
  }
  std::size_t number = 1;
  const auto taken_id = [&](const std::string& id) { return std::any_of(layout.items.begin(), layout.items.end(), [&](const Pocket& p) { return p.id == id; }); };
  while (taken_id("Pocket " + std::to_string(number))) ++number;
  layout.items.push_back({"Pocket " + std::to_string(number), std::move(kind), std::move(text), *room, {}});
  return layout.items.back();
}

inline void remove(Layout& layout, std::string_view id) {
  if (id == main_id) throw pluss::Error("The main pocket holds the card's content and cannot be removed");
  const auto at = layout.index_of(id) - 1;
  const canvas::Rect freed = layout.items[at].box;
  layout.items.erase(layout.items.begin() + static_cast<std::ptrdiff_t>(at));
  // The room the pocket leaves goes back to the main pocket when it lies along a whole edge of it, so the card has no empty strip.
  auto& main = layout.main;
  if (freed.x == main.x && freed.w == main.w) {
    if (freed.y == main.bottom()) main.h += freed.h;
    else if (freed.bottom() == main.y) { main.y = freed.y; main.h += freed.h; }
  } else if (freed.y == main.y && freed.h == main.h) {
    if (freed.x == main.right()) main.w += freed.w;
    else if (freed.right() == main.x) { main.x = freed.x; main.w += freed.w; }
  }
}

inline void place(Layout& layout, std::string_view id, long x, long y) {
  const auto at = layout.index_of(id);
  auto boxes = layout.boxes();
  const auto landed = canvas::drop(boxes, {0, 0, canvas::whole, canvas::whole}, x, y, boxes[at].w, boxes[at].h, at);
  if (!landed) throw pluss::Error("There is no room there in the card");
  boxes[at] = *landed;
  layout.apply(boxes);
}

inline void drag(Layout& layout, std::string_view id, canvas::Edge edge, long to) {
  layout.apply(canvas::drag_edge(layout.boxes(), layout.index_of(id), edge, to, {0, 0, canvas::whole, canvas::whole}));
}

// `shape` is the card's width over its height as drawn.
inline void even(Layout& layout, double shape) { layout.apply(canvas::equal(1 + layout.items.size(), shape)); }

}  // namespace pluss::bi::editor::pocket
