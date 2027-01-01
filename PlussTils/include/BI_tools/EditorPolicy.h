#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#if defined(__APPLE__)
#include <sys/sysctl.h>
#elif defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN   // keeps winsock.h out, so a later winsock2.h does not redefine its types
#endif
#ifndef NOMINMAX
#define NOMINMAX   // windows.h would otherwise define min and max as macros
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace pluss::bi::editor {

// Resource ceilings for the local editor. The browser receives these through
// Project::state_json; it must not keep a second copy of the same values.
struct EditorPolicy {
  static constexpr int project_version = 7;
  static constexpr std::size_t max_visuals = 24;
  static constexpr double max_card_space = 6.0;       // the padding or the gap of a card, in rem, at most
  static constexpr std::size_t max_card_depth = 6;    // containers inside containers: the page's own, then each one inside the last, to six levels
  // The canvas page: positions and sizes are whole thousandths of the canvas (or of the section that holds the item).
  static constexpr long canvas_extent = 1000;          // the canvas along each axis
  static constexpr long canvas_snap = 15;              // an edge this close to a neighbour's facing edge, or to the bounds, moves onto it
  static constexpr long canvas_panel_size = 300;       // the width and height of a new section
  static constexpr long canvas_card_size = 400;        // the width and height of a new card, halved until it fits
  static constexpr long canvas_step = 50;              // the steps in which a free place for a new card is looked for
  static constexpr std::size_t max_canvas_panels = 24; // the sections of one canvas page
  static constexpr std::size_t max_pockets = 12;      // the pockets of one card, besides its main one
  static constexpr long canvas_least = 40;             // the smallest width or height an item keeps when others are pushed or it is dropped
  static constexpr std::size_t max_card_cells = 12;   // the cells of one card: its columns times its rows
  // The page is cut into this many equal columns; a plot is as wide as a whole number of them. Twelve divides into halves, thirds,
  // quarters and sixths, so a row of two, three, four or six plots, and any mix of them, fills the page.
  static constexpr std::size_t canvas_columns = 12;
  static constexpr std::size_t min_plot_columns = canvas_columns / 6;
  static constexpr std::size_t card_columns = canvas_columns / 4;   // a headline card starts a quarter of the page wide
  static constexpr std::size_t min_plot_height = 16, max_plot_height = 64; // rem
  static constexpr std::size_t max_pages = 256;
  static constexpr std::size_t page_name_bytes = 256;
  static constexpr const char* ribbon_colour = "#0a1b33";
  static constexpr const char* default_plot_background = "#f7fbff";
  static constexpr double dark_background_luma = 0.5;      // a background darker than this reads with light ink
  static constexpr const char* light_ink = "#eef3fb";
  static constexpr const char* default_plot_colour = "#397fc4";
  // The named colours the bars, lines and points of a plot can wear from a menu; a custom colour stays beside them.
  static constexpr std::array<std::pair<const char*, const char*>, 8> series_swatches{{
    {"Blue", default_plot_colour}, {"Teal", "#2aa6a0"}, {"Green", "#4caf6a"}, {"Amber", "#e8b630"},
    {"Orange", "#e8833a"}, {"Red", "#d95550"}, {"Purple", "#8d6bc9"}, {"Grey", "#8896a8"}}};
  static constexpr const char* default_plot_kind = "column";
  // A slicer is a page filter the reader edits in place. Its values travel as one text field.
  static constexpr double map_bubble_share = 24.0;   // the largest bubble's radius is this fraction of the map's width, in a shared file
  static constexpr int ratio_percent_decimals = 1;   // a ratio of two columns shown as a percent
  static constexpr int ratio_decimals = 3;
  static constexpr int general_decimals = 3;   // a General number is written to this many decimals, as the shared file writes it
  static constexpr char list_separator = '\x1f';   // between the values of a list selection
  static constexpr char pair_separator = '\x1e';   // inside one value of a list, between a column and its statistic
  static constexpr std::size_t calendar_date_chars = 10;   // "2024-01-31"
  static constexpr char range_separator = '/';      // between the bounds of a range (as date ranges)
  static constexpr std::size_t max_slicers = max_visuals;
  static constexpr double report_width = 840;
  // Budget a source observation per horizontal SVG unit for row-level plots.
  static constexpr auto plot_rows = static_cast<std::int64_t>(report_width);
  static constexpr double report_height = report_width * 0.4;
  // A KPI card is drawn in the same box as a plot. Text sizes are shares of that box, so they follow its size.
  // Table visual: rows shown by default and at most, and the widest table a page offers.
  static constexpr std::int64_t table_default_rows = 100;
  static constexpr std::int64_t table_visible_rows = 12;   // rows a table shows before the rest scrolls; zero shows every row and the card grows to fit
  static constexpr std::int64_t table_max_rows = 2000;
  // Breakdown visuals. A tree shows this many branches under each node (the rest are counted, not drawn) and goes this many levels deep.
  static constexpr std::size_t tree_branches = 12;
  static constexpr std::size_t tree_depth = 6;
  // Key influencers: a value needs this many rows to be ranked, a column with more distinct values than this is a label and not a
  // category, and this many influencers are listed.
  static constexpr std::size_t influencer_min_rows = 30;
  static constexpr std::size_t influencer_max_values = 50;
  static constexpr std::size_t influencer_listed = 10;
  static constexpr std::size_t tree_branches_max = 50, influencer_listed_max = 50, influencer_min_rows_max = 10000;
  // A plot of individual rows (a scatter, a box, a histogram) follows a shared file's filters while its table has at most this many rows,
  // since the file then keeps every row; a larger table shows the plot as the editor drew it. The key numbers the rows in table order.
  static constexpr std::int64_t share_plot_rows = 20000;
  static constexpr const char* share_row_key = "(row)";
  static constexpr std::size_t share_max_rows = 250000;   // summarised rows in one page of a shared dashboard
  static constexpr std::size_t max_hover_plots = 2;    // plots drawn in a hover page
  static constexpr std::size_t max_name_length = 64;   // a bookmark or parameter name
  static constexpr std::size_t max_bookmarks = 24, max_parameters = 24;
  static constexpr std::size_t max_page_links = 8, max_heading_length = 160;   // buttons on one page; characters   // per page; per project
  static constexpr std::size_t max_themes = 24, max_column_defaults = 64;
  static constexpr std::size_t max_drill_levels = 6;   // columns in one drill-down, broadest first
  static constexpr std::size_t table_max_columns = 24;
  // Bar chart race: the most steps and categories one race carries, and the pace of one step at normal speed.
  static constexpr std::size_t race_max_steps = 2000;
  static constexpr std::size_t race_max_names = 200;
  // The most labels written along a category axis; more are thinned evenly, the first and last kept, so dates never print over each other.
  static constexpr std::int64_t max_axis_labels = 14;
  static constexpr int race_default_top = 10;
  static constexpr int race_step_ms = 800;
  // Animate: the most pictures one chart renders (one per time value), and the margin added to the fixed axes.
  static constexpr std::size_t animate_max_frames = 60;
  static constexpr double animate_pad = 0.05;
  // A text card is laid out on a canvas this many units wide; a character is taken to be this share of the text size wide, which
  // only decides how tall the card is (the browser wraps the words itself), and a line this many text sizes tall.
  static constexpr int text_card_width = 600;
  static constexpr double text_glyph_share = 0.6;
  static constexpr double text_line_height = 1.45;
  static constexpr double text_card_padding = 16.0;
  // The markers a bullet line of a text card may carry: a name for the control, and the character as a numeric reference
  // (the card is read as XML, which has no named ones). A marker is drawn in a box this wide (in marker text sizes), so
  // a larger marker pushes the words along; a sub bullet is set in by the main bullet's width.
  struct Marker { std::string_view name, reference; };
  static constexpr std::array<Marker, 10> text_markers{{
    {"bullet", "&#8226;"}, {"ring", "&#9675;"}, {"square", "&#9632;"}, {"hollow square", "&#9633;"}, {"diamond", "&#9670;"},
    {"filled arrow", "&#9654;"}, {"hollow arrow", "&#9655;"}, {"dash", "&#8211;"}, {"check", "&#10003;"}, {"star", "&#9733;"}}};
  static constexpr double text_marker_width = 0.9;       // the widest marker, in its own text size
  static constexpr double text_marker_gap = 0.2;         // the space between a marker and its words, in em
  static constexpr int text_levels = 2;                  // a bullet and a sub bullet
  static constexpr double text_paragraph_gap = 0.35;    // the space after a paragraph of a text card, in em
  static constexpr double kpi_value_share = 0.30;       // headline height / card height
  static constexpr double kpi_note_share = 0.09;        // comparison height / card height
  static constexpr double kpi_margin = 0.06;            // a left-aligned line starts this share of the card width from the edge
  static constexpr double kpi_label_share = 0.15;       // the name's height / card height
  static constexpr double kpi_label_box = 0.26;         // the name's box (badge and name) / card height; the contents of a card are boxes stacked top to bottom
  static constexpr double kpi_value_box = 0.34;         // the headline's box / card height
  static constexpr double kpi_note_box = 0.14;          // the comparison's box / card height
  static constexpr double kpi_box_gap = 0.06;           // between two boxes / card height; the stack sits in the middle of the card
  static constexpr double kpi_badge_radius = 0.85;      // the badge's radius / the name's height
  static constexpr double kpi_badge_stroke = 0.12;      // the badge's outline / its radius
  static constexpr double kpi_badge_gap = 0.5;          // between badge and name, / the name's height
  static constexpr double kpi_glyph_drop = 0.35;        // baseline below the middle of a line, / its font size
  static constexpr const char* kpi_badge = "#7a8aa0";
  static constexpr double kpi_note_gap = 0.20;          // note baseline below the headline, / card height
  static constexpr double kpi_fit_share = 0.72;         // widest line / card width, which leaves a margin at each side
  static constexpr double kpi_glyph_width = 0.60;       // average glyph width / font size
  // What the editor keeps of the pages it has drawn, in bytes, until an edit changes them; the pages looked at longest ago go first.
  static constexpr std::size_t max_kept_view_bytes = std::size_t{512} << 20;
  // The colours of the further lines of a line plot, after the colour of the first, in the order they are added.
  static constexpr const char* series_colours[] = {"#d1497b", "#3c7a3b", "#397fc7", "#e0a030", "#7b4ea3", "#2a9d8f"};
  static constexpr double kpi_bold_glyph_width = 0.68;  // average glyph width / font size of a bold line (weight 600 and above), which is wider than a regular one
  static constexpr int kpi_percent_decimals = 1;
  static constexpr double compare_shade = 0.85;      // the period before is drawn in this share of the series colour, so it reads as a darker tone of it
  static constexpr int benchmark_percent_decimals = 2;   // the change since the benchmark, in the compact "BM: 29.11M | 282.57%" line
  static constexpr int kpi_general_decimals = 3;         // as the browser shows an unformatted number
  static constexpr const char* kpi_ink = "#233248";
  static constexpr const char* text_ink = "#1f2d3d";    // the colour of the words of a text card, and of its markers until chosen
  static constexpr double kpi_band_height = 0.28;       // a centred card's trend band along the bottom: its height / card height
  static constexpr double kpi_trend_height = 0.38;      // the trend's box: its height / card height
  static constexpr double kpi_trend_width = 0.34;       // a left-aligned card's trend box at the right: its width / card width; the text keeps the rest
  static constexpr double kpi_text_line = 1.25;         // a text line's height / its letter height, so a fitted letter leaves room above and below
  static constexpr double kpi_box_margin = 0.03;        // the space outside a box / card height
  static constexpr double kpi_box_padding = 0.03;       // the space inside a box, between its edge and what it holds / card height
  static constexpr double kpi_trend_opacity = 0.22;     // fill of the area under the trend
  static constexpr double kpi_trend_line = 0.012;       // stroke width / card height
  static constexpr double kpi_bar_share = 0.55;         // a trend bar's width / the room of its period
  static constexpr double kpi_bar_opacity = 0.45;       // the earlier bars of a bar trend; the last is solid
  static constexpr double kpi_curve_tension = 1.0 / 6;  // how far a trend curve bends toward its neighbours (a Catmull-Rom spline)
  static constexpr double kpi_dot_radius = 1.6;         // a trend dot's radius / the trend's line width
  // The gauge: the dial's centre sits at gauge_centre of the card's height and its radius is a share of the height.
  static constexpr double gauge_centre = 0.74, gauge_radius = 0.52, gauge_thickness = 0.2, gauge_tick = 0.35;
  static constexpr double gauge_label_rise = 0.28, gauge_value_share = 0.7, gauge_note_drop = 1.3;
  static constexpr double gauge_headroom = 1.25;   // the dial's end, as a multiple of the larger of the value and the target, when none is given
  static constexpr const char* gauge_fill = "#2f7de1";
  static constexpr const char* kpi_good = "#1f8a4c";
  static constexpr const char* kpi_bad = "#c0392b";
  static constexpr const char* kpi_neutral = "#5b6b7f";
  static constexpr const char* asset_directory = "tables";
  // The stored copy of a table: parquet keeps every column type and reads back far faster than text.
  static constexpr const char* stored_extension = ".parquet";
  static constexpr const char* joined_column_suffix = "_right";
  // File sizes follow the computer. An imported file is read, staged, parsed and copied into the workspace, so it needs
  // several times its own size in memory; the ceiling is the share of physical memory one file may take.
  static constexpr std::size_t import_memory_multiple = 8;
  static constexpr std::size_t extract_multiple = 4;      // an unpacked table against the largest file
  static constexpr std::size_t package_multiple = 4;      // a whole package against its largest table
  static constexpr std::size_t min_ceiling_bytes = std::size_t{64} << 20;  // when the computer will not say how much memory it has

  [[nodiscard]] static std::size_t physical_memory() {
#if defined(__APPLE__)
    std::uint64_t bytes = 0;
    std::size_t size = sizeof bytes;
    if (sysctlbyname("hw.memsize", &bytes, &size, nullptr, 0) == 0) return static_cast<std::size_t>(bytes);
#elif defined(_WIN32)
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof status;
    if (GlobalMemoryStatusEx(&status)) return static_cast<std::size_t>(status.ullTotalPhys);
#else
    const long pages = sysconf(_SC_PHYS_PAGES), page = sysconf(_SC_PAGE_SIZE);
    if (pages > 0 && page > 0) return static_cast<std::size_t>(pages) * static_cast<std::size_t>(page);
#endif
    return 0;
  }
  // The largest file this computer can take in. The Settings page can lower it or raise it up to this ceiling.
  [[nodiscard]] static std::size_t import_ceiling() {
    static const std::size_t ceiling = std::max(physical_memory() / import_memory_multiple, min_ceiling_bytes);
    return ceiling;
  }
  // The limit in force: what the user asked for in Settings, never above the ceiling; the ceiling when nothing was asked.
  [[nodiscard]] static std::size_t import_limit(std::optional<std::size_t> requested = std::nullopt) {
    return requested && *requested > 0 ? std::min(*requested, import_ceiling()) : import_ceiling();
  }
  [[nodiscard]] static std::string size_message(std::string_view what, std::size_t limit) {
    return std::string(what) + " exceeds the " + std::to_string(std::max<std::size_t>(limit >> 20, 1)) +
           " MiB import limit. Change it under Settings, Data.";
  }
  // The kinds of file a table can be imported from. A file name ending in .gz is the same kind once it is decompressed.
  enum class ImportKind { Unknown, Csv, Excel, SqlDump };
  static constexpr std::string_view compressed_suffix = ".gz";
  static constexpr std::string_view import_choices = "a .csv, .xlsx or .sql file, or one of them compressed as .gz";
  [[nodiscard]] static std::string_view without_compression(std::string_view filename) {
    return filename.ends_with(compressed_suffix) ? filename.substr(0, filename.size() - compressed_suffix.size()) : filename;
  }
  [[nodiscard]] static ImportKind import_kind(std::string_view filename) {
    const auto name = without_compression(filename);
    const auto dot = name.rfind('.');
    if (dot == std::string_view::npos) return ImportKind::Unknown;
    std::string extension(name.substr(dot));
    for (auto& c : extension) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c);
    if (extension == ".csv") return ImportKind::Csv;
    if (extension == ".xlsx") return ImportKind::Excel;
    if (extension == ".sql") return ImportKind::SqlDump;
    return ImportKind::Unknown;
  }
  [[nodiscard]] static std::size_t max_extract_bytes() { return import_ceiling() * extract_multiple; }
  [[nodiscard]] static std::size_t max_package_bytes() { return max_extract_bytes() * package_multiple; }
  // The project file and the workspace settings are text, so they do not grow with the data.
  static constexpr std::size_t max_project_bytes = std::size_t{16} << 20;
  static constexpr std::size_t max_listed_files = 500;
  static constexpr const char* converted_suffix = "_converted";  // a suggested conversion keeps the original column
  static constexpr std::string_view category_separator = " › ";  // splits an operation category into nested menus
  static constexpr int max_round_places = 15;           // beyond this a double has no digits left to round
  static constexpr std::size_t max_workspace_bytes = std::size_t{256} << 10;
  static constexpr auto max_compression_ratio = 100;
  // A table's size in cells follows the computer too: a cell is a value of at most one machine word, and a table is held beside
  // the same number of working copies as an imported file. One column may use every cell, so the row limit is the cell limit.
  static constexpr std::size_t cell_bytes = 8;
  static constexpr std::int64_t max_extract_columns = 16'384;
  [[nodiscard]] static std::int64_t max_extract_cells() {
    static const auto cells = static_cast<std::int64_t>(std::max(physical_memory() / import_memory_multiple, min_ceiling_bytes) / cell_bytes);
    return cells;
  }
  [[nodiscard]] static std::int64_t max_extract_rows() { return max_extract_cells(); }
  static constexpr auto max_history = 32;
  static constexpr std::size_t max_steps = 128;
  static constexpr std::size_t max_tables = 64;
  // A shared column name suggests a relation when it reads as a key: a table's own key (account_id in account), or a name
  // ending in one of these.
  static constexpr std::string_view relation_owner_suffix = "_id";
  static constexpr std::string_view relation_key_name = "id";
  static constexpr std::array<std::string_view, 3> relation_key_suffixes{"_id", "_key", "_code"};
  // Columns written with a short table prefix (l_orderkey, o_orderkey) are matched by what follows the prefix, which must end like a key.
  static constexpr std::size_t relation_prefix_max = 4;
  static constexpr std::array<std::string_view, 3> relation_stem_endings{"key", "id", "code"};
  static constexpr std::size_t max_relations = max_tables * 4;  // a few links per table, as in a star or snowflake
  // Bound the dense value matrix even when the input is sparse. The row
  // key also needs one visible grid column. Divide before multiplying.
  static constexpr std::int64_t max_pivot_cells = 1'000'000;
  static constexpr bool pivot_fits(std::int64_t rows, std::int64_t columns) {
    return columns < preview_columns && (columns == 0 || rows <= max_pivot_cells / columns);
  }
  // A list slicer shows one checkbox per distinct value, so its budget matches the points a row-level plot may draw.
  static constexpr std::int64_t max_slicer_options = plot_rows;
  static constexpr std::int64_t example_rows = 3;
  static constexpr std::int64_t preview_rows = 20;
  static constexpr std::int64_t export_rows = 200;
  static constexpr std::int64_t preview_columns = 100;
  static constexpr std::int64_t max_window_rows = 256;
  static constexpr std::int64_t grid_overscan_rows = 8;
  static constexpr std::int64_t grid_visible_rows = 10;
  static constexpr std::size_t max_selection_cells = 10000;
  static constexpr std::size_t max_formula_chars = 4096;
  static constexpr std::size_t max_formula_depth = 64;
};

} // namespace pluss::bi::editor
