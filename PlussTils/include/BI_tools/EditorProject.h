#pragma once
#include <memory>
#include <atomic>
#include <functional>

#include <pluss/bi/detail/json_lite.h>
#include <bundle/Nexus.h>
#include <BI_tools/Canvas.h>
#include <BI_tools/EditorPolicy.h>
#include <BI_tools/Pocket.h>
#include <BI_tools/Section.h>
#include <BI_tools/Style.h>
#include <BI_tools/NumberFormat.h>

#include <filesystem>
#include <cstdint>
#include <map>
#include <set>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace pluss::bi::editor {
struct Json;

// UI commands are stored as data and replayed against the source. The browser
// never performs a DataFrame operation or writes the project file itself.
enum class StepKind { Filter, Sort, Columns, FillNull, DropNull, Duplicates,
                      Calculate, Summarize, FormulaColumn, FormulaMeasure,
                      FormulaTable, Operation, Combine };

struct ProjectStep {
  std::uint64_t id = 0;
  StepKind kind = StepKind::Filter;
  std::string feature;
  std::string relation;
  std::string value;
  bool ascending = true;
  bool nulls_last = true;
  std::vector<std::string> columns;
};

struct SourceApproval { std::filesystem::path path; };

class Project {
public:
  explicit Project(std::filesystem::path file, bool recover = false,
                   std::set<std::filesystem::path> approved = {});
  static std::filesystem::path recovery_path(std::filesystem::path file);
  // Whether the project holds a change that is not saved. A recovery copy is kept only while it does: looking around (choosing a page or a plot,
  // moving a panel) changes nothing, and a save leaves nothing to recover.
  [[nodiscard]] bool edited() const noexcept { return edited_; }
  void mark_edited() noexcept { edited_ = true; }
  // How many pages were drawn from the data, as against put together again from what was kept.
  [[nodiscard]] std::size_t pages_drawn() const noexcept { return pages_drawn_; }
  void checkpoint() const;
  void set_workspace(std::string data);
  // Project defaults every visual inherits until it overrides a field.
  void set_defaults(std::string_view settings);
  [[nodiscard]] std::string defaults_json() const;
  std::filesystem::path convert() const;
  // Write the project under a new name and carry on from there. The old file keeps what it last saved.
  void save_as(std::filesystem::path destination);
  [[nodiscard]] const std::filesystem::path& file() const noexcept { return file_; }
  // With active_only, the pages other than the one in view carry only what the tab strip reads (see pages_json); the editor asks for this form.
  [[nodiscard]] std::string report_json(bool active_only = false) const;
  // The boxes of one canvas page and the undo state: all a geometry command changes, so the editor need not redraw the whole report.
  [[nodiscard]] std::string canvas_json(std::size_t page) const;
  [[nodiscard]] std::string page_view_json(std::size_t page) const;
  [[nodiscard]] std::size_t page_total() const noexcept { return pages_.size(); }
  [[nodiscard]] std::size_t page_active() const noexcept { return active_page_; }
  // One sample drawing per plot kind that is drawn as a picture, for the Plot kinds gallery.
  [[nodiscard]] static std::string plot_previews_json();
  void move_page(std::size_t from, std::size_t to, bool copy = false);
  void filter_page(std::size_t index, std::string feature, std::string relation, std::string value);
  // add: a slicer on a text (list) or numeric (range) column. set: its selection. remove: drop it.
  void slicer(std::string_view action, std::size_t index, std::string feature, std::string value = {});
  void plot_layout(std::size_t index, std::size_t columns, std::size_t rows);
  void visual_command(std::string_view action, std::size_t page, std::size_t visual,
                      std::size_t to = 0, std::size_t width = 0, std::size_t height = 0);
  void format_chart(std::size_t index, std::string_view settings, std::string colour, std::string plot);
  // Reads a question that names columns of the page's table ("top 5 products by profit") and adds the plot that answers it;
  // the new plot is selected. The question must name its columns; nothing is guessed.
  void ask(std::size_t index, std::string question, const std::string& section = {});
  // A card is a frame with a grid of cells; plots go into its cells (page_command "insert" with the card's name as `name` and the
  // cell as `cell`), and a plot may cover several (visual_command "spanVisual"). addCard makes an empty one of `columns` by `rows`
  // cells: at the end of a flowing page, or, on a layout of rows and columns, in the page cell `cell` (the first free one when
  // zero). resizeCard changes its grid (every plot must keep its place), placeCard moves a card to another page cell of a layout,
  // removeCard frees its plots to stand on their own. heightCard gives the rows of a card relative heights, as a comma list with one
  // positive number for each row (`heights`, "1,3,3" makes the first row a third as tall as the others); empty returns them to equal.
  // weightCard does the same for the columns of a card: one positive number for each column in `heights`, empty for equal columns.
  // spaceCard sets the room inside a card: `heights` is "padding,gap" in rem (the margin between its edge and its cells, and between cells); empty restores the defaults.
  void card_command(std::string_view action, std::size_t page, std::string name, std::size_t columns, std::size_t rows, std::size_t cell = 0, std::size_t visual = 0, std::string heights = {});
  // A canvas page: sections and the cards in them. `name` is a section (or, for "putCard", the one to put the plot `visual` into);
  // x and y are where a drop lands and w and h the size, in thousandths of the canvas (or of the section, for a card); `extra` is the
  // edge ("left", "right", "top", "bottom") for "dragEdge" and "dragCardEdge", where x or y is the new position of that edge.
  // Actions: addPanel, movePanel, dragEdge, removePanel, putCard, dragCardEdge. Nothing here reads the data.
  void canvas_command(std::string_view action, std::size_t page, std::string name, long x = 0, long y = 0, long w = 0, long h = 0, std::string extra = {}, std::size_t visual = 0);
  // Where a drop would land: the box, or "null" when there is no room. Used for the markers shown while an item is carried.
  [[nodiscard]] std::string canvas_preview(std::size_t page, std::string name, long x, long y, long w, long h, std::string_view panel = {}, std::size_t visual = 0) const;
  void page_command(std::string_view action, std::size_t index, std::string name = {},
                    std::string group = {}, std::string measure = {}, std::string colour = {},
                    std::string plot = {}, std::size_t cell = 0, std::string z = {});
  // A relation links a column of one table to a column of another. It describes the data (cardinality, unmatched rows)
  // and fills in the keys when those two tables are joined. It is stored with the project, not with a table's steps.
  struct Relation { std::string left, left_key, right, right_key; };
  void relate(std::string left, std::string left_key, std::string right, std::string right_key);
  void unrelate(std::size_t index);
  // The Relations view. With `counted` false it returns at once: the tables and links, each link marked pending, no suggestions.
  // The counts (each link's audit, then the suggestions) read whole columns, so a view asks for them link by link.
  [[nodiscard]] std::string relations_json(bool counted = true) const;
  [[nodiscard]] std::string relation_audit_json(std::size_t index) const;
  // Cross-filtering: a click on a bar or slice picks its category in one plot, and every other plot on the page shows
  // only the rows of the picked categories. mode: set (replace), toggle (add or drop one), clear. Not saved with the
  // project and not part of undo: it is the state of the page you are looking at.
  void pick(std::size_t page, std::size_t visual, std::string value, std::string_view mode);
  // Drill-down: a plot with levels (text columns, broadest first) shows the first level, and a click on a mark opens
  // that value at the next level. mode: down (with the value clicked), up, reset.
  void set_levels(std::size_t page, std::size_t visual, std::vector<std::string> levels);
  void drill(std::size_t page, std::size_t visual, std::string value, std::string_view mode);
  // Hover pages: the page shown for a mark of a plot. It must be a page of the same table; it is drawn for the rows of that mark.
  void set_tooltip(std::size_t page, std::size_t visual, std::string tooltip_page);
  [[nodiscard]] std::string tooltip_json(std::size_t page, std::size_t visual, std::string value) const;
  // Bookmarks: save (the page as it is now, under a name), apply, remove.
  void bookmark(std::size_t page, std::string_view mode, std::string name);
  // Parameters: a named value the project's filters and conditional formatting can use by writing @name. mode: set, remove.
  void parameter(std::string_view mode, std::string name, std::string value);
  // A parameter a reader can move: kind is number (a slider from low to high in steps) or choice (one of the listed options, which may be
  // column names). A choice can drive the grouping or the value of the selected plot (bind_parameter), so one plot can switch between columns.
  void define_parameter(std::string name, std::string kind, std::string options, std::string low, std::string high, std::string step, std::string value);
  void page_heading(std::size_t page, std::string text);
  void page_link(std::size_t page, std::string_view mode, std::string label, std::string target, std::string carry, std::string icon = {});
  void bind_parameter(std::size_t page, std::string name, std::string field);   // field: group, measure or z; empty unbinds the field named by `name`
  // Append the rows of another table of the project to the current table, as a step. The other table must have the same
  // columns and is used as loaded. (Adding columns of another table is Join, in Relations.)
  void append_table(std::string other);
  // Keep the current table, with its steps applied, as a new table of the project that starts from those rows.
  // Relations and joins then see its new columns.
  void keep_table(std::string name);
  // Report settings, saved with the project: switches for the interactions and the month a fiscal year starts in.
  void report_setting(const std::string& key, const std::string& value);
  [[nodiscard]] bool report_flag(const std::string& key) const;
  [[nodiscard]] double canvas_ratio() const;   // the shape of a canvas page, width over height (Settings, This project, Canvas shape)
  // A saved theme is a name and a set of visual defaults, kept with the project.
  void theme(std::string_view mode, std::string name, std::string settings);
  // What a column is summed or ordered by when a plot does not say, kept with the project.
  void column_default(std::string_view mode, std::string column, std::string aggregate, std::string order);
  // rows: read only the first that many data rows (unset reads them all).
  // How a CSV is read. Anything other than the defaults reads the file with those options and keeps the table as read.
  struct CsvImport {
    std::optional<std::size_t> rows;       // only the first rows
    char delimiter = 0;                    // 0 finds it from the file
    char decimal = '.';
    char thousands = 0;                    // 0 for none
    char comment = 0;                      // lines that start with it are skipped; 0 for none
    std::vector<std::string> missing;      // texts read as missing values, besides the usual ones
    bool day_first = false;
    bool header = true;
    bool detect = true;                    // false keeps every column as text, as written
    bool usual_missing = true;             // false keeps text such as NA or None as text; only an empty cell is missing
    [[nodiscard]] bool plain() const {
      return !rows && !delimiter && decimal == '.' && !thousands && !comment && missing.empty() && !day_first && header && detect && usual_missing;
    }
  };
  void import_csv(std::string_view filename, std::string_view bytes, const CsvImport& options);
  void import_csv(std::string_view filename, std::string_view bytes, std::optional<std::size_t> rows = std::nullopt) {
    CsvImport options;
    options.rows = rows;
    import_csv(filename, bytes, options);
  }
  // Every sheet of an .xlsx workbook becomes its own table, stored as CSV like any other source.
  struct ExcelImport {
    std::vector<std::string> sheets;   // empty means every sheet
    bool header{true};
    std::int64_t header_row{1};        // 1-based, as Excel numbers rows
    std::optional<std::size_t> rows;   // keep only the first that many data rows of each sheet
    bool find_table{false};            // look for the table inside the sheet, for sheets with notes around it
    bool detect{true};                 // false turns every column into text
    bool dates{false};                 // numbers in a date format are read as dates, not as serial numbers
  };
  void import_excel(std::string_view filename, std::string_view bytes, const ExcelImport& options);
  void import_excel(std::string_view filename, std::string_view bytes) { import_excel(filename, bytes, ExcelImport{}); }
  static std::string excel_sheets_json(std::string_view bytes);
  struct WebFile { std::string name, bytes; };
  // A file of text or bytes as the user chose it, ready to read: a .gz is decompressed (never past `limit` bytes) and its
  // name loses the suffix, so the caller sees the kind of file it holds.
  static WebFile unpack(std::string name, std::string bytes, std::size_t limit);
  // A SQL dump (the CREATE TABLE and INSERT statements a database export writes), possibly compressed, holds tables;
  // each one chosen becomes a table of the workspace, stored as CSV like any other source.
  static std::string sql_tables_json(std::string_view dump);
  void import_sql(std::string_view dump, std::string_view table, const CsvImport& options);
  // A table on the web: the file is fetched once and read like a file chosen on this computer. Only https addresses of a
  // .csv, .xlsx or .sql file (or one compressed as .gz) are taken, never a name that stands for this computer or its network, and nothing over the limit.
  static WebFile fetch_web(std::string_view address, std::size_t limit);
  // Where a table was read from, so it can be read again. Only a table added from a file path or a web address remembers one;
  // a file uploaded from the browser has no place to go back to, and neither has a sheet or a table of a SQL dump.
  struct Origin { std::string location; CsvImport options; };
  void remember_origin(const std::string& table, std::string location, const CsvImport& options);
  [[nodiscard]] std::string origin_of(const std::string& table) const;
  // The bytes at a path on this computer or at a web address, read within the limit and decompressed when they are a .gz.
  static WebFile read_location(const std::string& location, std::size_t limit);
  struct Refreshed { std::string table; std::size_t before, after; };
  // Reads each named table again from where it came from (every table that has an origin when none is named). The steps, formats,
  // links and pages stay. A table whose new file would break a step keeps its rows, and the call stops with the reason; nothing
  // changes for any table when one refuses.
  std::vector<Refreshed> refresh(const std::vector<std::string>& tables = {});
  void select_table(std::string_view name);
  // Takes a table out of the workspace, with its relations and its stored copy. A page that shows it, or a step that appends it, refuses.
  void remove_table(std::string name);
  // A table keeps its name, which relations, joins, formulas and pages use; a title is only what the lists and headings show,
  // with the name underneath. An empty title, or the name itself, takes the title away.
  void retitle_table(std::string name, std::string title);
  // Rows match when every pair of columns agrees: each pair is a column of the current table and one of the other.
  using KeyPairs = std::vector<std::pair<std::string, std::string>>;
  void join_table(std::string name, std::string right, KeyPairs keys, std::string how);
  void join_table(std::string name, std::string right, std::string left_key, std::string right_key, std::string how) {
    join_table(std::move(name), std::move(right), KeyPairs{{std::move(left_key), std::move(right_key)}}, std::move(how));
  }
  [[nodiscard]] std::string inspect_join_json(std::string_view right, const KeyPairs& keys) const;
  [[nodiscard]] std::string inspect_join_json(std::string_view right, std::string_view left_key, std::string_view right_key) const {
    return inspect_join_json(right, KeyPairs{{std::string(left_key), std::string(right_key)}});
  }
  void filter(std::string feature, std::string relation, std::string value);
  void sort(std::string feature, bool ascending, bool nulls_last);
  void select_columns(std::vector<std::string> columns);
  void fill_null(std::string feature, std::string value);
  void drop_null(std::string feature);
  void drop_duplicates();
  void operation(std::string id, std::vector<std::string> args);
  void calculate(std::string name, std::string source, std::string operation, std::string amount);
  void summarize(std::string group, std::string measure, std::string statistic);
  void formula_column(std::string name, std::string expression);
  void formula_measure(std::string name, std::string expression);
  void formula_table(std::string expression);
  void set_number_format(std::string scope, std::string column, NumberFormat format);
  [[nodiscard]] std::string formula_examples_json(const std::string& source, const std::string& other,
                                                  const std::vector<std::string>& examples) const;
  [[nodiscard]] std::string formula_preview_json(std::string_view expression, bool measure) const;
  void edit_filter(std::uint64_t id, std::string feature, std::string relation, std::string value);
  void remove_step(std::uint64_t id);
  // Put a step at a new position among the table's steps; the table must still evaluate.
  void move_step(std::uint64_t id, std::size_t to);
  void set_page_defaults(std::size_t index, std::string_view settings);
  void preview_step(std::uint64_t id);
  void preview_final() noexcept { preview_id_ = 0; }
  void undo();
  void redo();
  // A change to the report (pages, plots, slicers, parameters, settings) is one step of the same history as a change to the data. The editor
  // takes the report's state before a command and hands it back afterwards; nothing is recorded when the command changed nothing.
  [[nodiscard]] std::string report_state() const;
  void note_report(const std::string& before);
  void save();
  void load();
  void export_html(const std::filesystem::path& destination) const;
  // One self-contained interactive file of every visible page: slicers and clicks on bar, column and pie plots work
  // offline from summarised numbers (not the rows); other plots are shown as they are now.
  // Writes the interactive file. With an audience (a text column and one of its values) the file is made for that reader alone: the
  // rows of every other value are removed before anything is written, so they are not in the file at all, not merely hidden. A page
  // that cannot be restricted by the column, or reads a table the restriction does not reach, stops the share with an error.
  void share_html(const std::filesystem::path& destination, const std::string& audience_column = {}, const std::string& audience_value = {}) const;
  // The values of a column, one for each audience a share can be made for.
  [[nodiscard]] std::vector<std::string> audience_values(const std::string& column) const;
  [[nodiscard]] std::string state_json() const;
  // `brief` leaves out the duplicate-row count and the conversion suggestions, which scan the whole table.
  [[nodiscard]] std::string quality_json(bool brief = false) const;
  [[nodiscard]] std::string grid_json(std::int64_t start, std::int64_t count) const;
  [[nodiscard]] std::string grid_column_width_json(std::int64_t column) const;
  [[nodiscard]] std::string selection_json(std::vector<std::pair<std::int64_t, std::int64_t>> cells) const;
  [[nodiscard]] const std::string& active_table() const noexcept { return table_name_; }
  [[nodiscard]] bool has_source() const noexcept { return !source_.empty(); }

private:
  void adopt_table(std::string name, pluss::table::DataFrame frame);
  struct EvaluatedView {
    pluss::bundle::Nexus tables;
    std::map<std::uint64_t, double> measures;
  };
  [[nodiscard]] const EvaluatedView& view(std::uint64_t through_id = 0) const;
  [[nodiscard]] pluss::table::DataFrame evaluate(std::uint64_t through_id = 0) const;
  [[nodiscard]] pluss::bundle::Nexus evaluated_tables(std::string_view name) const;
  [[nodiscard]] pluss::table::DataFrame evaluate_table(std::string_view name) const;
  [[nodiscard]] std::string preview_html() const;
  void remember(const std::vector<ProjectStep>& before);
  void append_step(ProjectStep step);
  struct TableWorkspace {
    std::filesystem::path source;
    std::vector<ProjectStep> steps;
    std::vector<std::vector<ProjectStep>> undo;
    std::vector<std::vector<ProjectStep>> redo;
    std::uint64_t next_id = 1;
    std::uint64_t preview_id = 0;
    NumberFormat table_format;
    std::map<std::string, NumberFormat> column_formats;
  };
  void stash_active();
  void activate(std::string_view name);

  struct Visual {
    std::string group, measure, z{};
    std::map<std::string, std::string> bind{};   // field (group, measure, z) -> the choice parameter that sets it
    std::vector<std::string> levels{};   // drill-down columns, broadest first; empty means the plot does not drill
    std::string tooltip{};               // the page shown when the pointer rests on a mark; empty shows none
    std::string panel{};                 // a canvas page: the section the card sits in; empty on a grid page
    pocket::Layout pockets{};            // a canvas page: the boxes inside the card that hold its content (the main pocket holds the plot itself)
    style::Settings style{};             // a canvas page: the card's own box style (see Style.h)
    canvas::Rect box{};                  // a canvas page: where it sits in that section, in thousandths of the section, never overlapping its neighbours
    std::string card{};                  // the card whose grid the plot sits in (see ReportPage::cards); empty for a plot on its own
    std::size_t slot = 0;                // its first cell in that card's grid, counted from 1 in row order
    std::size_t across = 1, down = 1;    // how many cells it covers from there, to the right and downwards
    std::size_t merge_across = 1, merge_down = 1;   // a plot on its own: how many cells of the page's layout it covers, from its cell to the right and downwards
    std::string colour = EditorPolicy::default_plot_colour;
    std::string plot = EditorPolicy::default_plot_kind;
    std::map<std::string, std::string> settings{};
    std::size_t width = EditorPolicy::canvas_columns, height = 0, cell = 0;
    void resize(std::size_t columns, std::size_t rem);
    [[nodiscard]] std::string fields_json() const;
  };
  struct ReportPage {
    std::string name, table;
    // A canvas page: sections that sit on one fixed canvas without overlapping, each holding cards that sit anywhere inside it without
    // overlapping or leaving it. There is no grid; the rules of every move are in canvas::drop and canvas::drag_edge.
    using Panel = section::Section;
    bool canvas = false;
    std::vector<Panel> panels{};
    [[nodiscard]] const Panel* panel_named(std::string_view name) const;
    [[nodiscard]] std::vector<canvas::Rect> panel_boxes() const;                              // the boxes of the sections, in order
    [[nodiscard]] std::vector<std::size_t> cards_of(std::string_view panel) const;            // the plots that sit in a section, as indices into `visuals`
    [[nodiscard]] std::vector<canvas::Rect> card_boxes(const std::vector<std::size_t>& cards) const;
    [[nodiscard]] std::optional<canvas::Rect> room_in(std::string_view panel) const;          // a free box in the section for one more card
    std::vector<Visual> visuals{};
    std::size_t selected = 0, columns = 0, rows = 0;
    // A card: a grid of cells that holds plots. Its plots follow each other in `visuals`; `at` is where it sits among them (the
    // index of its first plot, or, while it is empty, the index of the plot it comes before).
    // On a layout of rows and columns a card takes one cell of the page, `cell`; on a flowing page `cell` is zero.
    // A card may sit in a cell of another card (`parent`, at `slot`), to any depth up to EditorPolicy::max_card_depth; it then takes no cell of the page
    // and its `cell` repeats that of the card it hangs from. The plots of a card and of the cards inside it follow each other.
    struct CardGrid { std::string name; std::size_t columns = 1, rows = 1, at = 0, cell = 0; std::string heights{}, weights{}, space{}; std::size_t merge_across = 1, merge_down = 1; std::string parent{}; std::size_t slot = 0;
                    std::string direction{}; };   // direction: empty for a card; "horizontal" or "vertical" for a container, whose cells are its items in a line, and which holds cards and other containers   // merge_*: cells of the page's layout the card covers
    std::vector<CardGrid> cards{};
    // A layout of rows and columns whose cells differ in size: one positive weight for each column and for each row, as typed (empty: all equal).
    std::string column_weights{}, row_heights{};   // columns share the width as typed weights; rows have heights in rem, 0 for a row that fits its content
    [[nodiscard]] const CardGrid* card_grid(std::string_view name) const;
    [[nodiscard]] std::string top(std::string_view card) const;       // the card on the page that holds `card`, directly or through the cards between
    [[nodiscard]] std::size_t card_cell(std::string_view card) const; // the cell of the page that card takes, zero on a flowing page
    [[nodiscard]] std::size_t card_depth(std::string_view card) const;// 1 for a card on the page, 2 for one inside it, and so on
    [[nodiscard]] bool card_slot_free(const CardGrid& grid, std::size_t slot, const CardGrid* skip = nullptr) const;   // no plot or card covers that cell of the card
    [[nodiscard]] bool cards_whole() const;   // every card's plots follow each other
    void settle_cards();   // puts each card's `at` back where its plots are, after plots moved or went
    // True when `candidate` (its slot, across and down) lies inside the card's grid and covers no cell of another plot of the card.
    [[nodiscard]] bool card_has_room(const CardGrid& grid, const Visual& candidate, const Visual* skip = nullptr) const;
    [[nodiscard]] std::size_t occupied() const;   // the cells of a layout that are taken: plots on their own, and cards
    // Merging: a plot on its own or a card may cover several cells of a layout of rows and columns, from its cell to the right and downwards.
    // The call refuses a block that leaves the layout or covers a cell another plot or card holds; `self` is the one being merged.
    void check_merge(std::size_t first, std::size_t across, std::size_t down, const void* self) const;
    [[nodiscard]] bool covers(std::size_t cell) const;   // true when some plot or card covers the cell, whether it starts there or not
    void swap_cells(std::size_t from, std::size_t to);   // what sits in one cell of the layout trades places with what sits in the other
    void validate_layout(std::size_t across, std::size_t down) const;
    std::size_t free_cell(std::size_t requested) const;
    void order_cells(std::size_t active);
    std::string tab_colour{};
    // A heading over the page, which may hold {Column} where the value shown on the page goes (the one value the column has among the
    // rows the page shows, else "All"), and buttons to other pages; a button may carry the picked value to the page it opens.
    std::string heading{};
    struct Link { std::string label, target, carry{}, icon{}; };   // carry: the column whose picked value the button passes on
    std::vector<Link> links{};
    bool hidden = false, locked = false;
    std::optional<ProjectStep> filter{};
    std::vector<ProjectStep> slicers{};   // one per column; an empty value selects everything
    struct Pick { std::size_t visual = 0; std::string feature; std::vector<std::string> values; };
    std::optional<Pick> pick{};           // the cross-filter selection; see Project::pick
    struct Drill { std::size_t visual = 0; std::vector<std::string> path; };
    std::optional<Drill> drill{};         // where a plot has been drilled to: the values chosen at each level above it
    // A saved view of the page: its filter, slicers, selection and drill position, to come back to by name.
    struct Bookmark { std::string name; std::optional<ProjectStep> filter{}; std::vector<ProjectStep> slicers{};
                      std::optional<Pick> pick{}; std::optional<Drill> drill{}; };
    std::vector<Bookmark> bookmarks{};
    std::map<std::string, std::string> defaults{};   // this page's own defaults, between the project's and each visual's
    // The page filter and every slicer, in the order they apply.
    [[nodiscard]] std::vector<ProjectStep> filters() const {
      std::vector<ProjectStep> all;
      if (filter) all.push_back(*filter);
      all.insert(all.end(), slicers.begin(), slicers.end());
      return all;
    }
  };
  std::map<std::string, std::string> defaults_{};
  // Columns of a table linked to the page's table are named table.column in a plot. The page sees the table with those
  // columns joined on along the link; no table of the project changes.
  // A column that is not text but is used as a category (a year, a code, a flag, a date) is read as text there, so every
  // number or date can be a category; "categories" adds columns of a plot that is being bound.
  [[nodiscard]] pluss::bundle::Nexus page_tables(const ReportPage& page, const std::vector<std::string>& extra = {},
                                                 const std::vector<std::string>& categories = {}) const;
  // Joins onto a table, along the links of the project, the columns it is asked for from linked tables (each named
  // table.column). A page and a formula both read linked columns through it.
  using LinkedColumns = std::map<std::string, std::vector<std::string>>;
  [[nodiscard]] pluss::table::DataFrame link_columns(pluss::table::DataFrame frame, const std::string& table, const LinkedColumns& wanted) const;
  [[nodiscard]] std::function<pluss::table::DataFrame(const pluss::table::DataFrame&, const std::string&, const LinkedColumns&)> linker() const;
  [[nodiscard]] pluss::bundle::Nexus linked_nexus(const std::map<std::string, pluss::table::DataFrame>& replaced) const;
  [[nodiscard]] double linked_statistic(const ReportPage& page, const std::string& name, std::string_view aggregate, const std::vector<ProjectStep>& filters) const;
  [[nodiscard]] std::vector<std::string> tables_names() const { std::vector<std::string> names; for (const auto& [name, work] : tables_) names.push_back(name); return names; }
  mutable std::set<std::string> linking_{};   // the tables being linked now, so two tables cannot wait on each other
  [[nodiscard]] std::string linked_columns_json(std::string_view table) const;
  // True when the value of a card is a column of a table that cannot be joined on without repeating rows (a table that links to this one).
  [[nodiscard]] bool reads_apart(const ReportPage& page, const Visual& visual) const;
  [[nodiscard]] static std::string shown_group(const ReportPage& page, std::size_t visual);
  [[nodiscard]] static std::vector<ProjectStep> drill_steps(const ReportPage& page, std::size_t visual);
  std::vector<ReportPage> pages_{{"Page 1", {}}};
  std::size_t active_page_ = 0;
  // The pages of the report. With active_only, only the page in view carries its definition; each other page carries what the tab strip and the
  // page lists read (name, table, tab colour, hidden, locked), so an answer stays the size of one page however many the project holds.
  [[nodiscard]] std::string pages_json(bool project_selected = false, bool active_only = false) const;

  [[nodiscard]] std::string relations_brief_json() const;
  void persist(const std::filesystem::path& destination, bool portable, bool unpack = false) const;
  // Text copies this project made of its tables become parquet; the text files to remove once the project is written.
  [[nodiscard]] std::vector<std::filesystem::path> migrate_stored();
  std::filesystem::path assets() const;
  std::filesystem::path checked_source(std::string_view name, const std::filesystem::path& relative) const;
  std::filesystem::path file_;
  bool recovering_;
  std::set<std::filesystem::path> approved_;
  bool portable_;
  std::vector<Relation> relations_;
  std::map<std::string, Origin> origins_;           // table name -> the file or address it was read from
  std::map<std::string, std::string> titles_;      // table name -> title shown instead of the name
  std::map<std::string, std::string> parameters_;   // name -> value, see parameter()
  struct ParameterSpec { std::string kind{"text"}; std::vector<std::string> options{}; double low = 0, high = 100, step = 1; };
  std::map<std::string, ParameterSpec> parameter_specs_;   // how a parameter is moved; absent for plain text values
  void apply_bindings(const std::string& name);
  std::map<std::string, std::string> report_settings_;   // only the values that differ from the defaults
  std::map<std::string, std::string> themes_;   // name -> the defaults of the theme, as JSON
  struct ColumnDefault { std::string aggregate, order; };
  std::map<std::string, ColumnDefault> column_defaults_;
  [[nodiscard]] std::map<std::string, std::string> plot_settings(const ReportPage& page, const Visual& visual, bool resolved = true) const;
  [[nodiscard]] std::string report_settings_json() const;
  [[nodiscard]] std::string resolve(std::string value) const;   // @name becomes the parameter's value
  // A table's source never changes once it is in the workspace, so what is learned about its columns is kept.
  mutable std::map<std::pair<std::string, std::string>, bool> unique_cache_;
  [[nodiscard]] const std::string& relation_audit_fields(const Relation& relation) const;
  mutable std::map<std::string, std::string> audit_cache_;   // a relation's audit, as the JSON it is shown in
  bool edited_ = false;
  // A page drawn once: what comes before its plots, the drawing of each plot, and what comes after (the drill path and the picked values).
  struct PageView {
    std::string key, head, tail;
    std::vector<std::string> parts;
    unsigned long long used = 0;   // when it was last looked at, counted in looks
    [[nodiscard]] std::size_t bytes() const { std::size_t total = key.size() + head.size() + tail.size(); for (const auto& part : parts) total += part.size(); return total; }
  };
  [[nodiscard]] PageView draw_page_view(std::size_t page) const;
  // The page as the report lists it; without its selection, so that choosing a card does not make it look changed.
  [[nodiscard]] std::string page_spec_json(const ReportPage& page, bool project_selected, bool with_selection) const;
  // What a drawn page depends on: the data as it stands, the settings of the project, and the page itself.
  [[nodiscard]] std::string page_key(const ReportPage& page) const;
  mutable unsigned long long data_generation_ = 0;
  void reset_view() const { cached_view_.reset(); ++data_generation_; }
  mutable std::map<std::size_t, PageView> kept_views_;
  mutable std::size_t pages_drawn_ = 0;
  mutable std::size_t kept_bytes_ = 0;
  mutable unsigned long long kept_tick_ = 0;
  std::string workspace_;
  std::filesystem::path source_;
  std::string table_name_;
  std::map<std::string, TableWorkspace> tables_;
  std::vector<ProjectStep> steps_;
  std::vector<std::vector<ProjectStep>> undo_;
  std::vector<std::vector<ProjectStep>> redo_;
  // Report history: each entry is the report as it was, and how many data steps were behind it, which says where it falls among them.
  struct ReportChange { std::string state; std::size_t data; };
  std::vector<ReportChange> report_undo_, report_redo_;
  void clear_redo() { redo_.clear(); report_redo_.clear(); }
  void read_report(const Json& root, bool legacy_page, std::size_t file_canvas);
  std::uint64_t next_id_ = 1;
  std::uint64_t preview_id_ = 0;
  NumberFormat table_format_;
  std::map<std::string, NumberFormat> column_formats_;
  pluss::bundle::Nexus nexus_;
  mutable bool drawing_ = false;   // a page is being drawn: its plots share what is learned about the tables
  mutable std::map<std::string, pluss::bundle::Nexus> replayed_;
  mutable std::map<std::string, std::shared_ptr<pluss::table::Shelf>> cast_texts_;   // columns turned into text during one drawing
  mutable std::optional<EvaluatedView> cached_view_;
  mutable std::uint64_t cached_through_id_ = 0;
};

} // namespace pluss::bi::editor
