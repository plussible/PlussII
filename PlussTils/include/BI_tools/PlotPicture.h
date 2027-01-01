#pragma once
// The picture of one plot: its data already gathered and aggregated, its settings, and the engine's own drawing. The editor and
// the shared page's WebAssembly module both call draw_picture, so a plot is drawn by one piece of code wherever it appears.
#include <BI_tools/ChartFormat.h>
#include <BI_tools/EditorPolicy.h>
#include <BI_tools/KpiCard.h>
#include <BI_tools/NumberFormat.h>
#include <pluss/codem/series_factory.h>
#include <pluss/coden/note_factory.h>
#include <pluss/pl/flash.h>
#include <pluss/pl/studio.h>

#include <algorithm>
#include <cmath>
#include <numeric>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace pluss::bi::editor::picture {

namespace flash = pluss::pl::flash;
using ChartTrace = pluss::pl::Trace;
using ChartPane = pluss::pl::Pane;

template<bool Horizontal>
inline ChartTrace& bars(ChartPane& pane, const pluss::Note& categories, const pluss::Series& values) {
  return flash::barplot(pane, categories, values, {.horizontal = Horizontal});
}

template<bool Area>
inline ChartTrace& ordered_plot(ChartPane& pane, const pluss::Note& categories, const pluss::Series& values) {
  const auto [positions, names] = flash::detail::encode_categories(categories);
  // The axis spans every category, but writes only as many labels as fit: the others are thinned evenly.
  std::vector<double> at(names.size());
  for (std::size_t i = 0; i < at.size(); ++i) at[i] = static_cast<double>(i) + 1.0;
  const auto ticks = flash::distinct_labeled_ticks(at, names, EditorPolicy::max_axis_labels);
  const auto labels = flash::detail::label_views(ticks.labels);
  pane.x_ticks(pluss::make_series(ticks.positions), pluss::msharp::RangeView::Of<std::string_view>(labels));
  if (!at.empty()) pane.x_limits(pluss::pl::Range1d{0.5, static_cast<double>(at.size()) + 0.5});
  if constexpr (Area) return flash::areaplot(pane, positions, values);
  else return flash::lineplot(pane, positions, values);
}

inline ChartTrace& pie(ChartPane& pane, const pluss::Note& categories, const pluss::Series& values) {
  const auto names = flash::detail::note_values(categories);
  const auto labels = flash::detail::label_views(names);
  return flash::pieplot(pane, values, pluss::msharp::RangeView::Of<std::string_view>(labels));
}
inline ChartTrace& bubble_plot(ChartPane& pane, const pluss::Series& x, const pluss::Series& y, const pluss::Series& size) { return flash::bubble_chart(pane, x, y, size); }
inline ChartTrace& map_plot(ChartPane& pane, const pluss::Note& categories, const pluss::Series& values) { return flash::mapplot(pane, categories, values); }
// Sturges' rule: one bin plus the base-2 logarithm of the row count, rounded up.
inline std::int64_t sturges_bins(std::int64_t rows) {
  return static_cast<std::int64_t>(std::ceil(std::log2(static_cast<double>(std::max<std::int64_t>(rows, 1))))) + 1;
}
inline ChartTrace& histogram(ChartPane& pane, const pluss::Series& values) {
  return flash::histplot(pane, values, static_cast<int>(sturges_bins(values.numel())));
}
// One bar per pair of text categories; each category axis is labelled.
// Two text columns crossed into a matrix: rows follow the depth categories, columns the X categories, and each cell
// sums the values that fall in it. `filled` marks the cells that received at least one row.
struct CategoryGrid {
  std::vector<std::string> columns, rows;
  std::vector<double> cells, filled;
  std::int64_t column_count() const { return static_cast<std::int64_t>(columns.size()); }
  std::int64_t row_count() const { return static_cast<std::int64_t>(rows.size()); }
  pluss::Series positions(std::size_t count) const {
    std::vector<double> at(count);
    std::iota(at.begin(), at.end(), 1.0);
    return pluss::make_series(std::move(at));
  }
  pluss::Series matrix(std::vector<double> data) const { return pluss::make_series(std::move(data), {row_count(), column_count()}); }
};
inline CategoryGrid category_grid(const pluss::Note& across, const pluss::Note& depth, const pluss::Series& values) {
  auto [xs, xnames] = flash::detail::encode_categories(across);
  auto [ys, ynames] = flash::detail::encode_categories(depth);
  CategoryGrid grid;
  grid.columns = std::move(xnames);
  grid.rows = std::move(ynames);
  grid.cells.assign(grid.columns.size() * grid.rows.size(), 0.0);
  grid.filled.assign(grid.cells.size(), 0.0);
  const auto amounts = values.items<double>();
  for (std::size_t row = 0; row < xs.size(); ++row) {
    const auto cell = (static_cast<std::size_t>(ys[row]) - 1) * grid.columns.size() + static_cast<std::size_t>(xs[row]) - 1;
    grid.cells[cell] += amounts[row];
    grid.filled[cell] = 1.0;
  }
  return grid;
}
inline void label_grid_axes(ChartPane& pane, const std::vector<std::string>& columns, const std::vector<std::string>& rows) {
  const auto xlabels = flash::detail::label_views(columns);
  const auto ylabels = flash::detail::label_views(rows);
  pane.x_categories(pluss::msharp::RangeView::Of<std::string_view>(xlabels));
  pane.y_categories(pluss::msharp::RangeView::Of<std::string_view>(ylabels));
}
inline ChartTrace& grid_bars(ChartPane& pane, const pluss::Note& across, const pluss::Note& depth, const pluss::Series& values) {
  auto grid = category_grid(across, depth, values);
  label_grid_axes(pane, grid.columns, grid.rows);
  return flash::bar3d(pane, grid.positions(grid.columns.size()), grid.positions(grid.rows.size()), grid.matrix(std::move(grid.cells)));
}
// Cells no row reached stay empty instead of reading as zero.
// Layers over categories: the columns of a grid are the categories along the axis, its rows are the layers. A layer is the
// total of one row in each column; with `percent` each column is read as shares of its own total, out of 100.
inline std::vector<double> column_totals(const CategoryGrid& grid) {
  std::vector<double> totals(grid.columns.size(), 0.0);
  for (std::size_t row = 0; row < grid.rows.size(); ++row)
    for (std::size_t column = 0; column < totals.size(); ++column) totals[column] += grid.cells[row * totals.size() + column];
  return totals;
}
inline double layer_value(const CategoryGrid& grid, const std::vector<double>& totals, std::size_t row, std::size_t column, bool percent) {
  const double cell = grid.cells[row * grid.columns.size() + column];
  return percent ? (totals[column] != 0.0 ? 100.0 * cell / totals[column] : 0.0) : cell;
}
template <bool percent, bool horizontal = false>
inline ChartTrace& stacked_columns(ChartPane& pane, const pluss::Note& across, const pluss::Note& depth, const pluss::Series& values) {
  return flash::stackedbarplot(pane, across, depth, values, {.horizontal = horizontal, .percent = percent});
}
// A ribbon chart: each column is ranked, its largest layer at the bottom, and a band joins each layer to its place in the next column.
template <bool percent>
inline ChartTrace& ribbon_chart(ChartPane& pane, const pluss::Note& across, const pluss::Note& depth, const pluss::Series& values) {
  auto grid = category_grid(across, depth, values);
  const auto count = grid.columns.size(), layers = grid.rows.size();
  const auto totals = column_totals(grid);
  const auto labels = flash::detail::label_views(grid.columns);
  pane.x_categories(pluss::msharp::RangeView::Of<std::string_view>(labels));
  const auto at = grid.positions(count);
  std::vector<std::vector<double>> lower(layers, std::vector<double>(count)), upper = lower;
  for (std::size_t column = 0; column < count; ++column) {
    std::vector<std::size_t> order(layers);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
      return layer_value(grid, totals, a, column, percent) > layer_value(grid, totals, b, column, percent);
    });
    double below = 0.0;
    for (const auto row : order) {
      lower[row][column] = below;
      below += layer_value(grid, totals, row, column, percent);
      upper[row][column] = below;
    }
  }
  ChartTrace* last = nullptr;
  for (std::size_t row = 0; row < layers; ++row) {
    last = &pane.band(at, pluss::make_series(lower[row], {static_cast<std::int64_t>(count)}), pluss::make_series(upper[row], {static_cast<std::int64_t>(count)}));
    last->label(grid.rows[row]);
  }
  if (!last) throw pluss::Error("No layers to join");
  return *last;
}
inline ChartTrace& grid_heatmap(ChartPane& pane, const pluss::Note& across, const pluss::Note& depth, const pluss::Series& values) {
  auto grid = category_grid(across, depth, values);
  label_grid_axes(pane, grid.columns, grid.rows);
  flash::HeatmapOptions options;
  options.mask = grid.matrix(grid.filled);
  return flash::heatmap(pane, grid.positions(grid.columns.size()), grid.positions(grid.rows.size()), grid.matrix(std::move(grid.cells)), options);
}
// Rows and columns are reordered so similar ones sit together; the axes carry the category names in that order.
inline ChartTrace& grid_clustermap(ChartPane& pane, const pluss::Note& across, const pluss::Note& depth, const pluss::Series& values) {
  auto grid = category_grid(across, depth, values);
  const auto clustered = flash::detail::cluster_grid(grid.positions(grid.columns.size()), grid.positions(grid.rows.size()),
                                                      grid.matrix(std::move(grid.cells)), true, true);
  const auto reorder = [](const std::vector<double>& order, const std::vector<std::string>& names) {
    std::vector<std::string> out;
    out.reserve(order.size());
    for (const double code : order) out.push_back(names[static_cast<std::size_t>(code) - 1]);
    return out;
  };
  label_grid_axes(pane, reorder(clustered.x_labels, grid.columns), reorder(clustered.y_labels, grid.rows));
  const auto shift = [](std::vector<double> at) { for (auto& v : at) v += 1.0; return pluss::make_series(std::move(at)); };
  return flash::heatmap(pane, shift(clustered.grid.x), shift(clustered.grid.y), pluss::make_series(clustered.grid.z, {static_cast<std::int64_t>(clustered.grid.y.size()), static_cast<std::int64_t>(clustered.grid.x.size())}));
}
// The mean of each category with its standard error.
inline ChartTrace& point_plot(ChartPane& pane, const pluss::Note& categories, const pluss::Series& values) {
  const auto [codes, names] = flash::detail::encode_categories(categories);
  const auto labels = flash::detail::label_views(names);
  pane.x_categories(pluss::msharp::RangeView::Of<std::string_view>(labels));
  const auto amounts = values.items<double>();
  std::vector<double> count(names.size(), 0.0), sum(names.size(), 0.0), square(names.size(), 0.0);
  for (std::size_t row = 0; row < codes.size(); ++row) {
    if (!std::isfinite(amounts[row])) continue;
    const auto at = static_cast<std::size_t>(codes[row]) - 1;
    count[at] += 1.0;
    sum[at] += amounts[row];
    square[at] += amounts[row] * amounts[row];
  }
  std::vector<double> at(names.size()), mean(names.size(), 0.0), error(names.size(), 0.0);
  std::iota(at.begin(), at.end(), 1.0);
  for (std::size_t i = 0; i < names.size(); ++i) {
    if (!count[i]) continue;
    mean[i] = sum[i] / count[i];
    if (count[i] > 1.0) error[i] = std::sqrt(std::max(0.0, (square[i] - count[i] * mean[i] * mean[i]) / (count[i] - 1.0)) / count[i]);
  }
  return flash::pointplot(pane, pluss::make_series(std::move(at)), pluss::make_series(std::move(mean)), pluss::make_series(std::move(error)));
}

using CategoryDraw = ChartTrace& (*)(ChartPane&, const pluss::Note&, const pluss::Series&);
using NumericDraw = ChartTrace& (*)(ChartPane&, const pluss::Series&, const pluss::Series&);
using SpatialDraw = ChartTrace& (*)(ChartPane&, const pluss::Series&, const pluss::Series&, const pluss::Series&);
using ValueDraw = ChartTrace& (*)(ChartPane&, const pluss::Series&);
using GridDraw = ChartTrace& (*)(ChartPane&, const pluss::Note&, const pluss::Note&, const pluss::Series&);

// How each plot that is drawn on axes is drawn: exactly one of the five calls is set.
struct DrawKind {
  std::string_view id;
  CategoryDraw categories = nullptr;
  NumericDraw numeric = nullptr;
  SpatialDraw spatial = nullptr;
  GridDraw grid = nullptr;
  ValueDraw values = nullptr;
  bool three_d = false;
  bool layered = false;   // a grid kind whose rows are layers on one axis of categories, so the value axis is the measure
};

inline constexpr DrawKind draw_kinds[] = {
  {EditorPolicy::default_plot_kind, bars<false>},
  {"horizontal", bars<true>},
  {"line", ordered_plot<false>},
  {"area", ordered_plot<true>},
  {"map", map_plot},
  {"pie", pie},
  {"waterfall", bars<false>},   // drawn by draw_picture, which knows which bars are totals
  {"scatter", nullptr, flash::scatterplot},
  {"xy-line", nullptr, flash::lineplot},
  {"xy-area", nullptr,
    [](ChartPane& pane, const pluss::Series& x, const pluss::Series& y) -> ChartTrace& { return flash::areaplot(pane, x, y); }},
  {"step", nullptr,
    [](ChartPane& pane, const pluss::Series& x, const pluss::Series& y) -> ChartTrace& { return flash::stepplot(pane, x, y); }},
  {"regression", nullptr,
    [](ChartPane& pane, const pluss::Series& x, const pluss::Series& y) -> ChartTrace& { return flash::regplot(pane, x, y); }},
  {"bubble", nullptr, nullptr, bubble_plot},
  {"scatter3d", nullptr, nullptr, flash::scatter3D, nullptr, nullptr, true},
  {"line3d", nullptr, nullptr, flash::plot3D, nullptr, nullptr, true},
  {"bar3d", nullptr, nullptr, nullptr, grid_bars, nullptr, true},
  {"box", flash::boxplot},
  {"strip", flash::stripplot},
  {"violin",
    [](ChartPane& pane, const pluss::Note& groups, const pluss::Series& values) -> ChartTrace& { return flash::violinplot(pane, groups, values); }},
  {"histogram", nullptr, nullptr, nullptr, nullptr, histogram},
  {"density", nullptr, nullptr, nullptr, nullptr,
    [](ChartPane& pane, const pluss::Series& values) -> ChartTrace& {
      pane.x_limit_method(pluss::pl::LimitMethod::Tight);  // the curve spans exactly its own grid
      return flash::kdeplot(pane, values);
    }},
  {"ecdf", nullptr, nullptr, nullptr, nullptr,
    [](ChartPane& pane, const pluss::Series& values) -> ChartTrace& { return flash::ecdfplot(pane, values); }},
  {"rug", nullptr, nullptr, nullptr, nullptr,
    [](ChartPane& pane, const pluss::Series& values) -> ChartTrace& { return flash::rugplot(pane, values); }},
  {"point",
    [](ChartPane& pane, const pluss::Note& groups, const pluss::Series& values) -> ChartTrace& { return point_plot(pane, groups, values); }},
  {"heatmap", nullptr, nullptr, nullptr, grid_heatmap},
  {"clustermap", nullptr, nullptr, nullptr, grid_clustermap},
  {"stacked", nullptr, nullptr, nullptr, stacked_columns<false>, nullptr, false, true},
  {"stackedpct", nullptr, nullptr, nullptr, stacked_columns<true>, nullptr, false, true},
  {"stackedpcth", nullptr, nullptr, nullptr, stacked_columns<true, true>, nullptr, false, true},
  {"ribbon", nullptr, nullptr, nullptr, ribbon_chart<false>, nullptr, false, true},
  {"ribbonpct", nullptr, nullptr, nullptr, ribbon_chart<true>, nullptr, false, true},
};

// The drawing of a plot, or null for a plot that is not drawn on axes (a card, a table, a race).
constexpr const DrawKind* find_draw(std::string_view id) {
  for (const auto& kind : draw_kinds) if (kind.id == id) return &kind;
  return nullptr;
}

// Everything a picture needs, gathered and aggregated by the caller. Text categories are `labels` (and `depth` for a pair of them),
// numbers are `x`, `y` and `third` (the Z column or the bubble size). `compare`, `low` and `high` follow the order of `labels`,
// with NaN where a category has no value; `fixed_*` hold an axis still while a chart animates.
struct PlotInput {
  std::string kind, colour, group, measure, z;
  charts::Settings settings;
  std::vector<std::string> labels, depth;
  std::vector<double> x, y, third, compare, low, high;
  std::string compare_label;   // names the compare line in the legend
  std::vector<std::pair<std::string, std::vector<double>>> lines;   // more measures over the same categories, drawn as lines beside the first
  std::optional<pluss::pl::Range1d> fixed_x, fixed_y, fixed_z;
  NumberFormat format;
};

inline std::string draw_picture(const PlotInput& in) {
  const auto* draws = find_draw(in.kind);
  if (!draws) throw pluss::Error("This plot is not drawn on axes: " + in.kind);
  const auto series = [](const std::vector<double>& values) {
    return pluss::make_series(values, {static_cast<std::int64_t>(values.size())});
  };
  const auto& settings = in.settings;
  pluss::pl::Studio studio;
  studio.tight_layout();
  charts::style(studio, settings);
  // A plot can ask for a taller or flatter picture, so it fills the tile it sits in; the width stays, so the text keeps its size.
  if (const auto at = settings.find("aspect"); at != settings.end() && !at->second.empty())
    studio.size(studio.extent().width, studio.extent().width * std::stod(at->second) / 100.0);
  auto& pane = draws->three_d ? studio.pane3() : studio.pane2();
  const auto y = series(in.y);
  std::optional<pluss::Note> labels, depth;   // a Note has no empty state of its own
  if (!in.labels.empty()) labels = pluss::make_note(in.labels);
  if (!in.depth.empty()) depth = pluss::make_note(in.depth);
  const auto draw = [&]() -> ChartTrace& {
    if (draws->values) {
      pane.x_label(in.measure);
      return draws->values(pane, y);
    }
    if (draws->grid) {
      if (draws->layered) {
        if (in.kind == "stackedpcth") pane.x_label(in.measure).y_label(in.group);   // a horizontal stack lays its categories up the side
        else pane.x_label(in.group).y_label(in.measure);
      }
      else pane.x_label(in.group).y_label(in.z).z_label(in.measure);
      return draws->grid(pane, *labels, *depth, y);
    }
    if (draws->spatial) {
      pane.x_label(in.group).y_label(in.measure).z_label(in.z);
      return draws->spatial(pane, series(in.x), y, series(in.third));
    }
    if (in.kind == "waterfall") {
      // Bars named in the setting stand on zero; "last" (the default) makes the final bar the total, "none" floats every bar.
      std::vector<std::string> totals;
      const auto named = settings.contains("waterfallTotals") ? settings.at("waterfallTotals") : std::string("last");
      if (named == "last") { if (!in.labels.empty()) totals.push_back(in.labels.back()); }
      else if (named != "none") for (std::size_t from = 0, to; from <= named.size(); from = to + 1) {
        to = named.find(',', from);
        if (to == std::string::npos) to = named.size();
        totals.push_back(named.substr(from, to - from));
      }
      auto& steps = flash::waterfallplot(pane, *labels, y, totals);
      if (settings.contains("barWidth")) steps.bar_width(std::stod(settings.at("barWidth")) / 100.0);
      return steps;
    }
    return draws->numeric ? draws->numeric(pane, series(in.x), y) : draws->categories(pane, *labels, y);
  };
  // A band between two columns, drawn behind the line: only where both edges exist, so it covers the periods it has and not the gaps.
  const bool band = !in.low.empty() && !in.high.empty();
  const auto positions = in.labels.empty() ? std::vector<double>{} : flash::detail::encode_categories(*labels).first;
  if (in.low.empty() != in.high.empty()) throw pluss::Error("Choose both edges of the band");
  if (band) {
    std::vector<double> at, lo, hi;
    for (std::size_t i = 0; i < in.low.size(); ++i)
      if (std::isfinite(in.low[i]) && std::isfinite(in.high[i])) { at.push_back(positions[i]); lo.push_back(in.low[i]); hi.push_back(in.high[i]); }
    if (at.size() >= 2) {
      auto stroke = charts::parse_colour(in.colour);
      stroke.alpha *= 0.22;
      pane.band(series(at), series(lo), series(hi)).stroke(stroke);
    }
  }
  auto& trace = draw();
  charts::apply(pane, trace, settings, in.colour, in.measure, in.kind == "horizontal" || in.kind == "stackedpcth");
  const bool stepped = in.kind == "area" && settings.contains("areaSteps") && settings.at("areaSteps") == "true";
  const bool dotted = in.kind == "area" && settings.contains("areaDots") && settings.at("areaDots") == "true";
  const bool keyed = in.kind == "area" && settings.contains("areaKeyLine") && settings.at("areaKeyLine") == "true";
  if (stepped) trace.stepped();
  if (dotted) trace.dots();
  if (keyed) trace.line_key();
  // A line read as a share of another column's total is a fraction, written as a percentage.
  auto labelled_as = in.format;
  if (settings.contains("lineBy") && !settings.at("lineBy").empty()) labelled_as.style = "percent";
  const bool curved = settings.contains("smooth") && settings.at("smooth") == "true";
  const bool tagged = settings.contains("endTags") && settings.at("endTags") == "true";
  const bool tinted = settings.contains("lineTint") && settings.at("lineTint") == "true";
  if (curved && (in.kind == "line" || in.kind == "area")) trace.smooth();
  if (in.kind == "line") {
    if (tagged) trace.label(in.measure).end_tag();
    if (tinted) trace.tint();
    // Each further measure is a line of its own over the same categories, in the next colour of the series palette.
    std::size_t next = 0;
    for (const auto& [name, values] : in.lines) {
      std::vector<double> at, shown_values;
      for (std::size_t i = 0; i < values.size(); ++i)
        if (std::isfinite(values[i])) { at.push_back(positions[i]); shown_values.push_back(values[i]); }
      if (at.size() < 2) continue;
      const auto tone = charts::parse_colour(EditorPolicy::series_colours[next++ % std::size(EditorPolicy::series_colours)]);
      auto& line = flash::lineplot(pane, series(at), series(shown_values)).stroke(tone);
      line.label(name);
      if (curved) line.smooth();
      if (tagged) line.end_tag();
      if (tinted) line.tint();
      if (settings.contains("markLabels") && settings.at("markLabels") != "none") {
        line.mark_labels(settings.at("markLabels") == "inside" ? pluss::pl::MarkLabels::Inside : pluss::pl::MarkLabels::Outside);
        const auto format = labelled_as;
        line.mark_text([format](double value) { return kpi::display(value, format); });
      }
    }
  }
  if (!in.compare.empty()) {
    std::vector<double> at, shown_values;
    for (std::size_t i = 0; i < in.compare.size(); ++i)
      if (std::isfinite(in.compare[i])) { at.push_back(positions[i]); shown_values.push_back(in.compare[i]); }
    if (at.size() >= 2) {
      // With no colour chosen the period before takes a darker shade of the series colour.
      auto tone = charts::parse_colour(settings.contains("compareColour") && !settings.at("compareColour").empty() ? settings.at("compareColour") : in.colour);
      if (!settings.contains("compareColour") || settings.at("compareColour").empty()) {
        tone.red *= static_cast<float>(EditorPolicy::compare_shade);
        tone.green *= static_cast<float>(EditorPolicy::compare_shade);
        tone.blue *= static_cast<float>(EditorPolicy::compare_shade);
      }
      // Beside an area the earlier period is an area too, drawn in front; beside a line it is a line.
      auto& earlier = in.kind == "area" ? flash::areaplot(pane, series(at), series(shown_values)).stroke(tone)
                                        : flash::lineplot(pane, series(at), series(shown_values)).stroke(tone);
      if (!in.compare_label.empty()) earlier.label(in.compare_label);
      if (in.kind == "area") {   // the period before is drawn the way the series is
        if (stepped) earlier.stepped();
        if (dotted) earlier.dots();
        if (keyed) earlier.line_key();
      }
      if (settings.contains("markLabels")) {
        earlier.mark_labels(settings.at("markLabels") == "inside" ? pluss::pl::MarkLabels::Inside : pluss::pl::MarkLabels::Outside);
        const auto format = labelled_as;
        earlier.mark_text([format](double value) { return kpi::display(value, format); });
      }
    }
  }
  // A trend line is the straight line that fits the drawn values: against the X values, or against the order of the categories.
  if (in.kind == "line" && settings.contains("trendline") && settings.at("trendline") == "true") {
    if (draws->numeric) pane.trend(series(in.x), y);
    else pane.trend(series(positions), y);
  }
  if (in.fixed_x) pane.x_limits(*in.fixed_x);
  if (in.fixed_y) pane.y_limits(*in.fixed_y);
  if (in.fixed_z) pane.z_limits(*in.fixed_z);
  if (in.kind == "bubble" && settings.contains("bubbleSize")) trace.bubbles(std::stod(settings.at("bubbleSize")) / 100.0);
  if (in.kind == "waterfall")
    trace.change_colours(charts::parse_colour(settings.contains("riseColour") ? settings.at("riseColour") : "#1faa42"),
                         charts::parse_colour(settings.contains("fallColour") ? settings.at("fallColour") : "#d64550"));
  if (in.kind == "pie" && settings.contains("pieHole")) trace.hole(std::stod(settings.at("pieHole")) / 100.0);
  // The slices wear the colours listed, in order: the ramp holds each colour once, with the first and last repeated at the ends.
  if (in.kind == "pie" && settings.contains("sliceColours") && !settings.at("sliceColours").empty()) {
    std::vector<pluss::pl::Rgba> colours;
    const auto& text = settings.at("sliceColours");
    for (std::size_t from = 0; from <= text.size();) {
      const auto end = std::min(text.find(',', from), text.size());
      auto piece = text.substr(from, end - from);
      piece.erase(0, piece.find_first_not_of(' '));
      piece.erase(piece.find_last_not_of(' ') + 1);
      colours.push_back(charts::parse_colour(piece));
      from = end + 1;
    }
    colours.insert(colours.begin(), colours.front());
    colours.push_back(colours.back());
    trace.palette(pluss::pl::PaletteRamp("slices", std::move(colours)));
  }
  // The edges of a ribbon's bands can be drawn as curves, each band from the same points.
  if (curved && draws && draws->layered && in.kind.rfind("ribbon", 0) == 0)
    for (auto& layer : pane.traces()) layer.smooth();
  if (settings.contains("markLabels")) {
    const auto where = settings.at("markLabels") == "inside" ? pluss::pl::MarkLabels::Inside : pluss::pl::MarkLabels::Outside;
    trace.mark_labels(where);
    const auto format = labelled_as;
    if (draws && draws->layered) {   // every layer of a stack carries its own value, not only the last one drawn
      for (auto& layer : pane.traces()) {
        layer.mark_labels(where);
        layer.mark_text([format](double value) { return kpi::display(value, format); });
      }
    }
    if (in.kind == "histogram") trace.mark_text([](double count) { return kpi::general_text(count); });
    else trace.mark_text([format](double value) { return kpi::display(value, format); });
  }
  return studio.to_svg();
}

} // namespace pluss::bi::editor::picture
