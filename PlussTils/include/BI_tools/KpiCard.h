#pragma once
#include <BI_tools/EditorPolicy.h>
#include <BI_tools/NumberFormat.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// A KPI card: one headline number and, when a target is set, how far the number is from it.
// The card is plain SVG in the plot's own box, so the canvas, resizing, enlarging and export treat it as a plot.
namespace pluss::bi::editor::kpi {

enum class Better { Higher, Lower };
enum class Verdict { Good, Bad, Neutral };

// A text box on a card: a frame placed as shares of the card, with the text inside it. The text may hold {name}, {value} and {note}, which stand for the card's
// own name, headline number and comparison line, so a card's usual lines can be laid out as boxes of their own.
struct TextBox {
  double x = 0, y = 0, w = 0, h = 0;
  std::string text{};
  std::string align = "centre";         // left, centre or right
  double size = 0;                      // the letter height / card height; 0 fits the text to the box
  int weight = 500;
  double padding = -1;                  // the space between the frame and the text / card height; below 0 keeps the standard padding
  std::string ink{};                    // empty keeps the card's ink
  std::string valign = "middle";        // top, middle or bottom: where the text sits between the frame's top and bottom edges
};

struct Card {
  double value = 0;
  std::optional<double> target{};
  Better better = Better::Higher;
  const NumberFormat* format = nullptr;
  std::string_view background = EditorPolicy::default_plot_background;
  std::string reference{};              // names what the target is, such as " in March", written after the target's value
  bool gauge = false;                   // draw the value on a dial between gauge_min and gauge_max
  double gauge_min = 0, gauge_max = 1;
  std::string text{};                   // a name shown in place of the number, such as the leading category
  std::string ink{};                    // the colour of the headline; empty keeps the standard ink
  std::string unit{};                   // written after each number of the card, such as "%"
  std::string prefix{};                 // written before each number of the card, such as "$"
  std::string label{};                  // a name written at the top of the card, beside the icon
  double label_size = 0;                // the name's letter height / card height; 0 takes the standard share. A name that would run past the card still shrinks to fit
  std::string icon{};                   // a badge before the label: currency, percent, trend or count
  bool left = false;                    // the lines start at the card's left edge instead of its middle
  std::string benchmark{};              // when set, the line under the headline reads "<name>: <target> | <change>% <mark>"
  double height = EditorPolicy::report_height;   // the card's height in the same units as report_width: its own shape, so a narrow card is laid out for its shape
  bool bars = false;                    // draw the trend as one bar for each period instead of a line over an area
  std::vector<double> trend{};          // the value in each period, drawn as a line and area in a box of its own
  std::vector<TextBox> texts{};                       // the text boxes the user placed
  bool standard = true;                               // draw the name, headline and comparison in their own stack; off leaves the layout to the text boxes
  std::optional<std::array<double, 4>> trend_at{};   // where the user put the trend's box: left, top, width and height, each as a share of the card
};

inline std::string escape(std::string_view text) {
  std::string out;
  for (const char c : text) {
    if (c == '&') out += "&amp;";
    else if (c == '<') out += "&lt;";
    else if (c == '>') out += "&gt;";
    else out += c;
  }
  return out;
}

inline std::string fixed(double value, int decimals) {
  char buffer[64];
  const auto [end, error] = std::to_chars(buffer, buffer + sizeof buffer, value, std::chars_format::fixed, decimals);
  return error == std::errc{} ? std::string(buffer, end) : std::string{};
}

// A column without a number format reads like the rest of the page: grouped thousands, no trailing zeros.
inline std::string general_text(double value) {
  auto text = fixed(std::abs(value), EditorPolicy::kpi_general_decimals);
  if (const auto dot = text.find('.'); dot != std::string::npos) {
    text.erase(text.find_last_not_of('0') + 1);
    if (text.back() == '.') text.pop_back();
  }
  const auto whole = std::min(text.find('.'), text.size());
  constexpr std::size_t group = 3;
  for (std::size_t at = whole; at > group; at -= group) text.insert(at - group, ",");
  const bool negative = value < 0 && text.find_first_not_of("0.,") != std::string::npos;
  return negative ? "-" + text : text;
}

inline std::string display(double value, const NumberFormat& format) {
  return format.style == "general" ? general_text(value) : format_number_text(std::to_string(value), format);
}

inline Verdict verdict(double delta, Better better) {
  if (delta == 0) return Verdict::Neutral;
  return (delta > 0) == (better == Better::Higher) ? Verdict::Good : Verdict::Bad;
}

inline const char* colour(Verdict verdict) {
  return verdict == Verdict::Good ? EditorPolicy::kpi_good
       : verdict == Verdict::Bad ? EditorPolicy::kpi_bad : EditorPolicy::kpi_neutral;
}

// Parses a target typed into the inspector. Empty means no target.
inline std::optional<double> parse_target(std::string_view text) {
  if (text.empty()) return std::nullopt;
  double value = 0;
  if (!parse_number(text, value)) throw pluss::Error("The target must be a number");
  return value;
}

// The line under the headline: direction mark, signed difference, percentage when the target is not zero.
inline std::string note(const Card& card, Verdict& verdict_out) {
  const double delta = card.value - *card.target;
  verdict_out = verdict(delta, card.better);
  const char* mark = delta == 0 ? "\xe2\x96\xac" : delta > 0 ? "\xe2\x96\xb2" : "\xe2\x96\xbc";
  if (!card.benchmark.empty()) {
    // The target and the relative change since it, with the direction mark last: "BM: 29.11M | 282.57% ▲".
    const std::string change = *card.target != 0 ? fixed(100.0 * delta / std::abs(*card.target), EditorPolicy::benchmark_percent_decimals) + "%" : std::string{};
    return card.benchmark + ": " + card.prefix + display(*card.target, *card.format) + card.unit + (change.empty() ? "" : " | " + change) + ' ' + mark;
  }
  std::string text = std::string(mark) + ' ' + (delta > 0 ? "+" : "") +
                     card.prefix + display(delta, *card.format) + card.unit;
  if (*card.target != 0)
    text += " (" + std::string(delta > 0 ? "+" : "") +
            fixed(100.0 * delta / std::abs(*card.target), EditorPolicy::kpi_percent_decimals) + "%)";
  return text + " vs " + card.prefix + display(*card.target, *card.format) + card.unit + card.reference;
}

// A line is sized to its share of the card height, then reduced until its estimated width fits the card.
inline double fitted(const Card& card, std::size_t glyphs, double share, double room_share = EditorPolicy::kpi_fit_share) {
  const double height = card.height, width = EditorPolicy::report_width;
  const double wanted = height * share;
  const double room = width * room_share / (std::max<std::size_t>(glyphs, 1) * EditorPolicy::kpi_glyph_width);
  return std::min(wanted, room);
}

// A box is a rectangle with a margin outside it and padding inside it; what it holds is drawn in `content()`, so a box never touches its neighbours or its own contents.
struct Box {
  double x = 0, y = 0, w = 0, h = 0, margin = 0, padding = 0;
  Box inset(double by) const { return {x + by, y + by, std::max(w - 2 * by, 0.0), std::max(h - 2 * by, 0.0), 0, 0}; }
  Box content() const { return inset(margin + padding); }
};

// The trend: a line over a faint area inside its own box, scaled to the range of the periods. A left-aligned card keeps it in a box at the right, beside the text;
// a centred card keeps it in a box along the bottom.
inline Box trend_box(const Card& card) {
  const double width = EditorPolicy::report_width, height = card.height;
  const double margin = height * EditorPolicy::kpi_box_margin, padding = height * EditorPolicy::kpi_box_padding;
  if (card.trend_at) {
    // A box the user placed: its frame is where they put it, and the margin and padding stay inside that frame.
    const auto& at = *card.trend_at;
    return {width * at[0], height * at[1], width * at[2], height * at[3], 0, padding};
  }
  if (card.left) {
    const double w = width * EditorPolicy::kpi_trend_width, h = height * EditorPolicy::kpi_trend_height;
    return {width - w, (height - h) / 2, w, h, margin, padding};
  }
  const double h = height * EditorPolicy::kpi_band_height;
  return {0, height - h, width, h, margin, padding};
}

inline std::string trend_svg(const Card& card, std::string_view colour) {
  if (card.trend.size() < 2) return {};
  const Box box = trend_box(card).content();
  const auto [low, high] = std::minmax_element(card.trend.begin(), card.trend.end());
  const double span = *high - *low, stroke = card.height * EditorPolicy::kpi_trend_line, base = box.y + box.h;
  const std::size_t count = card.trend.size();
  const auto height_of = [&](double value) { return box.h * (span > 0 ? (value - *low) / span : 0.5); };
  if (card.bars) {
    // One bar for each period, standing on the base line from zero (or from the lowest period when some are negative); the last is solid.
    const double floor = std::min(0.0, *low), range = std::max(*high, 0.0) - floor, slot = box.w / static_cast<double>(count), width = slot * EditorPolicy::kpi_bar_share;
    std::string out = "<g data-content=\"trend\">\n";
    for (std::size_t i = 0; i < count; ++i) {
      const double h = std::max(stroke, box.h * (range > 0 ? (card.trend[i] - floor) / range : 0.5));
      out += "<rect x=\"" + fixed(box.x + slot * static_cast<double>(i) + (slot - width) / 2, 1) + "\" y=\"" + fixed(base - h, 1) + "\" width=\"" + fixed(width, 1) +
             "\" height=\"" + fixed(h, 1) + "\" fill=\"" + std::string(colour) + "\" fill-opacity=\"" + (i + 1 == count ? "1" : fixed(EditorPolicy::kpi_bar_opacity, 2)) + "\"/>\n";
    }
    return out + "</g>\n";
  }
  std::vector<std::pair<double, double>> points;
  for (std::size_t i = 0; i < count; ++i)
    points.emplace_back(box.x + box.w * static_cast<double>(i) / static_cast<double>(count - 1), base - height_of(card.trend[i]));
  // A smooth curve through the periods (each segment bends toward its neighbours), with a dot on every period.
  std::string line = "M " + fixed(points[0].first, 1) + ' ' + fixed(points[0].second, 1);
  for (std::size_t i = 0; i + 1 < count; ++i) {
    const auto& before = points[i ? i - 1 : i]; const auto& from = points[i]; const auto& to = points[i + 1]; const auto& after = points[i + 2 < count ? i + 2 : i + 1];
    const double k = EditorPolicy::kpi_curve_tension;
    line += " C " + fixed(from.first + (to.first - before.first) * k, 1) + ' ' + fixed(from.second + (to.second - before.second) * k, 1) + ", " +
            fixed(to.first - (after.first - from.first) * k, 1) + ' ' + fixed(to.second - (after.second - from.second) * k, 1) + ", " + fixed(to.first, 1) + ' ' + fixed(to.second, 1);
  }
  std::string dots;
  for (const auto& [x, y] : points) dots += "<circle cx=\"" + fixed(x, 1) + "\" cy=\"" + fixed(y, 1) + "\" r=\"" + fixed(stroke * EditorPolicy::kpi_dot_radius, 1) + "\" fill=\"" + std::string(colour) + "\"/>\n";
  return "<g data-content=\"trend\">\n<path d=\"" + line + " L " + fixed(box.x + box.w, 1) + ' ' + fixed(base, 1) + " L " + fixed(box.x, 1) + ' ' + fixed(base, 1) + " Z\" fill=\"" +
         std::string(colour) + "\" fill-opacity=\"" + fixed(EditorPolicy::kpi_trend_opacity, 2) + "\"/>\n<path d=\"" + line + "\" fill=\"none\" stroke=\"" +
         std::string(colour) + "\" stroke-width=\"" + fixed(stroke, 1) + "\"/>\n" + dots + "</g>\n";   // the group lets the editor move the trend with its box while it is dragged
}

// The text boxes: each is a frame with padding, its text aligned inside it; an invisible frame rectangle names each box so the editor can draw its handle.
inline std::string texts_svg(const Card& card, std::string_view ink, std::string_view headline, std::string_view note) {
  const double width = EditorPolicy::report_width, height = card.height;
  std::string out;
  for (std::size_t i = 0; i < card.texts.size(); ++i) {
    const auto& box = card.texts[i];
    const Box frame{width * box.x, height * box.y, width * box.w, height * box.h, 0, height * (box.padding >= 0 ? box.padding : EditorPolicy::kpi_box_padding)};
    const Box inner = frame.content();
    std::string body = box.text;
    for (const auto& [token, value] : {std::pair<std::string_view, std::string_view>{"{name}", card.label}, {"{value}", headline}, {"{note}", note}})
      for (std::size_t at = body.find(token); at != std::string::npos; at = body.find(token, at + value.size())) body.replace(at, token.size(), value);
    const std::size_t glyphs = std::max<std::size_t>(body.size(), 1);
    // A line never runs past its frame: a chosen size shrinks to the width the text needs, and a bold line needs more than a regular one.
    const double across = inner.w / (glyphs * (box.weight >= 600 ? EditorPolicy::kpi_bold_glyph_width : EditorPolicy::kpi_glyph_width));
    const double size = box.size > 0 ? std::min(height * box.size, across) : std::min(inner.h / EditorPolicy::kpi_text_line, across);
    const double line = box.valign == "top" ? inner.y + size / 2 : box.valign == "bottom" ? inner.y + inner.h - size / 2 : inner.y + inner.h / 2;   // where the middle of the line falls
    const double at = box.align == "left" ? inner.x : box.align == "right" ? inner.x + inner.w : inner.x + inner.w / 2;
    out += "<g data-content=\"text-" + std::to_string(i) + "\">\n<text x=\"" + fixed(at, 1) + "\" y=\"" + fixed(line + size * EditorPolicy::kpi_glyph_drop, 1) + "\" font-size=\"" + fixed(size, 1) +
           "\" font-weight=\"" + std::to_string(box.weight) + "\" text-anchor=\"" + (box.align == "left" ? "start" : box.align == "right" ? "end" : "middle") +
           "\" fill=\"" + std::string(box.ink.empty() ? ink : std::string_view(box.ink)) + "\" font-family=\"system-ui, sans-serif\">" + escape(body) + "</text>\n</g>\n";
    out += "<rect data-text-box=\"" + std::to_string(i) + "\" x=\"" + fixed(frame.x, 1) + "\" y=\"" + fixed(frame.y, 1) + "\" width=\"" + fixed(frame.w, 1) +
           "\" height=\"" + fixed(frame.h, 1) + "\" data-padding=\"" + fixed(frame.padding / height, 3) + "\" fill=\"none\"/>\n";
  }
  return out;
}

inline std::string svg(const Card& card) {
  const double width = EditorPolicy::report_width, height = card.height;
  const std::string headline = card.text.empty() ? card.prefix + display(card.value, *card.format) + card.unit : card.text;
  const std::string_view ink = card.ink.empty() ? std::string_view(EditorPolicy::kpi_ink) : std::string_view(card.ink);
  const double margin = width * EditorPolicy::kpi_margin;
  const auto text = [&](double baseline, double size, std::string_view colour, std::string_view body, int weight) {
    return "<text x=\"" + fixed(card.left ? margin : width / 2, 1) + "\" y=\"" + fixed(baseline, 1) + "\" font-size=\"" + fixed(size, 1) +
           "\" font-weight=\"" + std::to_string(weight) + "\" text-anchor=\"" + (card.left ? "start" : "middle") + "\" fill=\"" + std::string(colour) +
           "\" font-family=\"system-ui, sans-serif\">" + escape(body) + "</text>\n";
  };
  // The contents are boxes stacked top to bottom with a gap between them, the stack in the middle of the card; each box's middle is where its line is centred.
  // A centred card with a trend keeps the trend in a band along the bottom, so the stack is shrunk to fit the room above the band.
  const bool band = !card.left && !card.trend_at && card.trend.size() >= 2;
  const double room = height * (band ? 1 - EditorPolicy::kpi_band_height : 1);
  const double stack = EditorPolicy::kpi_label_box + EditorPolicy::kpi_value_box + EditorPolicy::kpi_note_box + 2 * EditorPolicy::kpi_box_gap;
  const double fit = std::min(1.0, room / (height * stack));   // how far the stack shrinks to fit; 1 when nothing is in the way
  const double top = (room - height * stack * fit) / 2;
  const std::array<double, 3> boxes{top + fit * height * EditorPolicy::kpi_label_box / 2,
                                    top + fit * height * (EditorPolicy::kpi_label_box + EditorPolicy::kpi_box_gap + EditorPolicy::kpi_value_box / 2),
                                    top + fit * height * (EditorPolicy::kpi_label_box + EditorPolicy::kpi_value_box + 2 * EditorPolicy::kpi_box_gap + EditorPolicy::kpi_note_box / 2)};
  // The name of the card and its badge, along the top.
  const auto heading = [&] {
    std::string part;
    double at = margin;
    const double centre = boxes[0], badge = card.icon.empty() ? 0.0 : 1.0;
    // The name shrinks until it, its badge and the margins fit the card's width.
    const double wide = (width - 2 * margin) / (std::max<std::size_t>(card.label.size(), 1) * EditorPolicy::kpi_bold_glyph_width + badge * 2 * (EditorPolicy::kpi_badge_radius + EditorPolicy::kpi_badge_gap));
    const double size = std::min(card.label_size > 0 ? height * card.label_size : fit * height * EditorPolicy::kpi_label_share, wide);
    if (!card.icon.empty()) {
      const double radius = size * EditorPolicy::kpi_badge_radius;
      const char* glyph = card.icon == "currency" ? "$" : card.icon == "percent" ? "%" : card.icon == "trend" ? "\xe2\x86\x97" : "#";
      part += "<circle cx=\"" + fixed(at + radius, 1) + "\" cy=\"" + fixed(centre, 1) + "\" r=\"" + fixed(radius, 1) + "\" fill=\"none\" stroke=\"" +
              std::string(EditorPolicy::kpi_badge) + "\" stroke-width=\"" + fixed(radius * EditorPolicy::kpi_badge_stroke, 1) + "\"/>\n";
      part += "<text x=\"" + fixed(at + radius, 1) + "\" y=\"" + fixed(centre + size * EditorPolicy::kpi_glyph_drop, 1) + "\" font-size=\"" + fixed(size, 1) +
              "\" font-weight=\"700\" text-anchor=\"middle\" fill=\"" + std::string(EditorPolicy::kpi_badge) + "\" font-family=\"system-ui, sans-serif\">" + glyph + "</text>\n";
      at += 2 * radius + size * EditorPolicy::kpi_badge_gap;
    }
    if (!card.label.empty())
      part += "<text x=\"" + fixed(at, 1) + "\" y=\"" + fixed(centre + size * EditorPolicy::kpi_glyph_drop, 1) + "\" font-size=\"" + fixed(size, 1) +
              "\" font-weight=\"600\" text-anchor=\"start\" fill=\"" + std::string(EditorPolicy::kpi_ink) + "\" font-family=\"system-ui, sans-serif\">" + escape(card.label) + "</text>\n";
    return part;
  };
  std::string out = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" + fixed(width, 0) + "\" height=\"" + fixed(height, 0) +
                    "\" viewBox=\"0 0 " + fixed(width, 0) + ' ' + fixed(height, 0) + "\" role=\"img\">\n<rect width=\"" +
                    fixed(width, 0) + "\" height=\"" + fixed(height, 0) + "\" fill=\"" + std::string(card.background) + "\"/>\n";
  out += "<rect data-kpi=\"1\" width=\"" + fixed(width, 0) + "\" height=\"" + fixed(height, 0) + "\" fill=\"none\"/>\n";   // names the picture a number card, so the editor lets text boxes be added
  if (card.standard && (!card.label.empty() || !card.icon.empty())) out += heading();
  if (!card.gauge) {
    out += trend_svg(card, ink);
    // The frame of the trend's box, invisible: the editor reads it to draw the handle that moves and resizes the box.
    if (card.trend.size() >= 2) {
      const Box frame = trend_box(card);
      const Box shown = card.trend_at ? frame : frame.inset(frame.margin);
      out += "<rect data-trend-box=\"1\" x=\"" + fixed(shown.x, 1) + "\" y=\"" + fixed(shown.y, 1) + "\" width=\"" + fixed(shown.w, 1) +
             "\" height=\"" + fixed(shown.h, 1) + "\" fill=\"none\"/>\n";
    }
  }
  if (card.gauge) {
    // A half dial: the value's share of the range sweeps the arc; a tick marks the target.
    const double span = card.gauge_max - card.gauge_min, pi = 3.14159265358979;
    const double share = span > 0 ? std::clamp((card.value - card.gauge_min) / span, 0.0, 1.0) : 0.0;
    const double cx = width / 2, cy = height * EditorPolicy::gauge_centre, r = height * EditorPolicy::gauge_radius, w = r * EditorPolicy::gauge_thickness;
    const auto point = [&](double at, double radius) { const double a = pi * (1 - at); return fixed(cx + radius * std::cos(a), 1) + ' ' + fixed(cy - radius * std::sin(a), 1); };
    const auto arc = [&](double from, double to, std::string_view colour) {
      return "<path d=\"M " + point(from, r) + " A " + fixed(r, 1) + ' ' + fixed(r, 1) + " 0 0 1 " + point(to, r) + "\" fill=\"none\" stroke=\"" +
             std::string(colour) + "\" stroke-width=\"" + fixed(w, 1) + "\"/>\n";
    };
    out += arc(0, 1, EditorPolicy::kpi_neutral) + (share > 0 ? arc(0, share, EditorPolicy::gauge_fill) : std::string());
    if (card.target && span > 0) {
      const double at = std::clamp((*card.target - card.gauge_min) / span, 0.0, 1.0);
      out += "<line x1=\"" + point(at, r - w).substr(0, point(at, r - w).find(' ')) + "\" y1=\"" + point(at, r - w).substr(point(at, r - w).find(' ') + 1) +
             "\" x2=\"" + point(at, r + w).substr(0, point(at, r + w).find(' ')) + "\" y2=\"" + point(at, r + w).substr(point(at, r + w).find(' ') + 1) +
             "\" stroke=\"" + std::string(EditorPolicy::kpi_ink) + "\" stroke-width=\"" + fixed(w * EditorPolicy::gauge_tick, 1) + "\"/>\n";
    }
    out += text(cy - r * EditorPolicy::gauge_label_rise, std::min(height * EditorPolicy::kpi_value_share * EditorPolicy::gauge_value_share, 2 * (r - w) / (std::max<std::size_t>(headline.size(), 1) * EditorPolicy::kpi_glyph_width)), ink, headline, 600);
    if (card.target) {
      Verdict verdict = Verdict::Neutral;
      const auto line = note(card, verdict);
      out += text(cy + height * EditorPolicy::kpi_note_gap * EditorPolicy::gauge_note_drop, fitted(card, line.size(), EditorPolicy::kpi_note_share), colour(verdict), line, 500);
    }
    return out + "</svg>\n";
  }
  Verdict shown = Verdict::Neutral;
  const std::string comparison = card.target ? note(card, shown) : std::string();
  if (!card.standard) return out + texts_svg(card, ink, headline, comparison) + "</svg>\n";
  const auto lower = [&](double centre, double size) { return centre + size * EditorPolicy::kpi_glyph_drop; };   // the baseline that centres a line of that size on `centre`
  // A left-aligned card with a trend keeps its text clear of the trend's box.
  const double beside = card.trend_at ? (*card.trend_at)[0] : 1 - EditorPolicy::kpi_trend_width;   // where the trend's box begins, as a share of the width
  const double clear = card.left && card.trend.size() >= 2
                           ? std::min(EditorPolicy::kpi_fit_share, std::max(beside - EditorPolicy::kpi_margin - EditorPolicy::kpi_box_margin * height / width, EditorPolicy::kpi_box_margin))
                           : EditorPolicy::kpi_fit_share;
  const double value_size = fit * fitted(card, headline.size(), EditorPolicy::kpi_value_share, clear);
  out += text(lower(boxes[1], value_size), value_size, ink, headline, 600);
  if (card.target) {
    Verdict verdict = Verdict::Neutral;
    const auto line = note(card, verdict);
    const double note_size = fit * fitted(card, line.size(), EditorPolicy::kpi_note_share, clear);
    out += text(lower(boxes[2], note_size), note_size, colour(verdict), line, 500);
  }
  return out + texts_svg(card, ink, headline, comparison) + "</svg>\n";
}

} // namespace pluss::bi::editor::kpi
