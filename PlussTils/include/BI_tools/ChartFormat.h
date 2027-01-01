#pragma once
#include <BI_tools/EditorPolicy.h>
#include <BI_tools/Json.h>
#include <BI_tools/PictureFile.h>
#include <pluss/pl/flash.h>
#include <pluss/pl/style.h>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace pluss::bi::editor::charts {

using Settings = std::map<std::string, std::string>;

// Picker values are RGB. The editor stores opacity independently.
inline pluss::pl::Rgba parse_colour(std::string_view hex) {
  if (hex.size() != std::string_view("#RRGGBB").size())
    throw pluss::Error("Choose a colour in #RRGGBB format");
  return pluss::pl::Rgba::from_hex(hex);
}

inline std::string hex_colour(pluss::pl::Rgba colour) {
  constexpr auto digits = "0123456789abcdef";
  constexpr int channel_max = 0xff;
  std::string text = "#";
  for (double channel : {colour.red, colour.green, colour.blue}) {
    const auto n = std::lround(channel * channel_max);
    text += digits[n >> 4];
    text += digits[n & 15];
  }
  return text;
}

using Tick = pluss::pl::TickFormat;
inline const std::map<std::string, Tick> tick_formats{
  {"auto", Tick::Auto}, {"integer", Tick::Integer}, {"plain", Tick::Plain},
  {"percent", Tick::Percent}, {"scientific", Tick::Scientific}, {"engineering", Tick::Engineering},
  {"grouped", Tick::Grouped}, {"compact", Tick::Compact}
};

struct Field {
  std::string key, label, control, initial;
  int min = 0, max = 0;
  std::vector<std::string> choices{};
  std::string visible_if{}, mark{};
  std::vector<std::pair<std::string, std::string>> swatches{};
};
enum class Dimensions { Planar = 2, Spatial = 3 };
// Common applies to every visual; Plotted to visuals drawn on axes; Card to a KPI card only; Marked to bars, bins and areas that can carry a value label.
// Still marks a visual drawn as one picture (not animated); Animated adds the playback section to a plot the browser draws.
enum class Requirement { Common, Plotted, Still, Card, Marked, Animated, Table, Matrix, Cells, Spatial, Lighting, Aggregated, Tree, Influence, Ring, Bubble, Words, Waterfall, Citation, Listing, Picture, Choices };
struct Capabilities {
  Dimensions dimensions = Dimensions::Planar;
  bool lighting = false;
  bool card = false;
  bool marks = false;
  bool animated = false;
  bool table = false;
  bool matrix = false;
  bool aggregated = false;   // draws one statistic of a number for each category
  bool tree = false;         // a number opened into its parts, level by level, drawn by the browser
  bool influence = false;    // the column values that move a number most, drawn by the browser
  bool ring = false;         // slices that can leave the middle empty: a pie
  bool bubble = false;       // discs whose area follows a third column
  bool words = false;        // a card of written text, bound to no column
  bool picture = false;      // a card that shows a picture or an animated image
  bool citation = false;     // a card that names one source
  bool listing = false;      // a card that lists the sources of the project
  bool waterfall = false;    // bars that float from a running total, coloured by direction
  bool choices = false;      // a card of choice parameters, drawn by the browser as buttons to press
  constexpr bool supports(Requirement requirement) const {
    if (requirement == Requirement::Common) return true;
    if (requirement == Requirement::Plotted) return !card && !table && !matrix && !tree && !influence && !choices;
    if (requirement == Requirement::Still) return !card && !animated && !table && !matrix && !tree && !influence && !choices;
    if (requirement == Requirement::Card) return card && !words && !citation && !listing && !picture;
    if (requirement == Requirement::Words) return words;
    if (requirement == Requirement::Marked) return marks && !card;
    if (requirement == Requirement::Animated) return animated;
    if (requirement == Requirement::Table) return table;
    if (requirement == Requirement::Matrix) return matrix;
    if (requirement == Requirement::Cells) return table || matrix;
    if (requirement == Requirement::Aggregated) return aggregated;
    if (requirement == Requirement::Tree) return tree;
    if (requirement == Requirement::Influence) return influence;
    if (requirement == Requirement::Ring) return ring;
    if (requirement == Requirement::Bubble) return bubble;
    if (requirement == Requirement::Waterfall) return waterfall;
    if (requirement == Requirement::Picture) return picture;
    if (requirement == Requirement::Citation) return citation;
    if (requirement == Requirement::Listing) return listing;
    if (requirement == Requirement::Choices) return choices;
    return dimensions == Dimensions::Spatial && (requirement == Requirement::Spatial || lighting);
  }
};

struct Section {
  std::string id, title;
  std::vector<Field> fields;
  Requirement requirement = Requirement::Common;
  std::string parent{}; // Parent sections precede their children in display order.
};
inline constexpr char axes_section[] = "axes";

// What kind of visual a section belongs to, in the words the Settings pages use; empty means every plot.
inline std::string applies(Requirement requirement) {
  switch (requirement) {
    case Requirement::Card: return "KPI cards";
    case Requirement::Words: return "text cards";
    case Requirement::Marked: return "bars and bins";
    case Requirement::Animated: return "animated bars";
    case Requirement::Table: return "tables";
    case Requirement::Matrix: return "matrices";
    case Requirement::Cells: return "tables and matrices";
    case Requirement::Aggregated: return "plots of a number by category";
    case Requirement::Tree: return "decomposition trees";
    case Requirement::Influence: return "key influencers";
    case Requirement::Ring: return "pie charts";
    case Requirement::Bubble: return "bubble charts";
    case Requirement::Waterfall: return "waterfall charts";
    case Requirement::Picture: return "pictures";
    case Requirement::Citation: return "citations";
    case Requirement::Listing: return "bibliographies";
    case Requirement::Choices: return "parameter choices";
    case Requirement::Spatial: case Requirement::Lighting: return "3D plots";
    case Requirement::Plotted: return "plots";
    case Requirement::Still: return "still plots";
    default: return "";
  }
}
inline constexpr int half_turn = 180;
inline constexpr int percent = 100;
inline constexpr int min_scale = percent / 2, max_scale = percent * 2;
inline constexpr std::size_t max_text_bytes = 256;
// A text box holds several lines, such as the lines of a statement, so it may be longer than a title.
inline constexpr std::size_t max_lines_bytes = 8192;
inline constexpr std::size_t max_picture_bytes = 8u * 1024u * 1024u;   // the data address of a picture or animated image

using Place = pluss::pl::KeyPlace;
inline const std::map<std::string, Place> legend_positions{
  {"auto", Place::Auto}, {"top left", Place::NorthWest}, {"top right", Place::NorthEast},
  {"bottom left", Place::SouthWest}, {"bottom right", Place::SouthEast}, {"outside right", Place::OutsideEast}
};

// The places a legend can stand: inside the plot, beside it, or below it (a row across the foot of the picture).
inline std::vector<std::string> legend_choices() {
  std::vector<std::string> names;
  for (const auto& [name, place] : legend_positions) names.push_back(name);
  names.push_back("below");
  return names;
}

// The aggregates a KPI card can show; the card code maps each name to the engine call.
inline const std::vector<std::string> kpi_aggregates{"sum", "mean", "median", "min", "max", "count", "distinct"};

// Where a bar or bin writes its value; "none" is the stored default, so it is never kept as an override.
inline const std::vector<std::string> mark_positions{"none", "outside", "inside"};

// The statistics a table's totals row and a matrix's cells can show (a matrix uses the same ones as the Pivot step).
inline const std::vector<std::string> table_totals{"none", "sum", "mean", "min", "max"};
inline const std::vector<std::string> matrix_aggregates{"sum", "mean", "median"};
inline const std::vector<std::string> tree_statistics{"sum", "mean", "median", "min", "max", "count"};
inline const std::vector<std::string> cell_rules{"none", "colour scale", "data bar", "bar beside value", "up and down arrows", "greater than", "less than"};
// A rule that reads each cell against the range of its column needs no threshold; the others compare with one.
inline bool rule_has_threshold(std::string_view rule) { return rule == "greater than" || rule == "less than"; }

inline std::vector<std::string> choices(const auto& options) {
  std::vector<std::string> names;
  for (const auto& [name, _] : options) names.push_back(name);
  return names;
}

inline Field size_control(std::string key, std::string label, std::string toggle = {}, std::string mark = {}) {
  return {key, label + " (%)", "Slider", std::to_string(percent), min_scale, max_scale, {}, toggle, mark};
}

using Camera = pluss::pl::flash::CameraPreset3D;
inline const std::map<std::string, Camera> camera_views{
  {"auto", Camera::Spatial}, {"front", Camera::Front}, {"side", Camera::Side},
  {"top", Camera::TopDown}, {"isometric", Camera::Isometric}
};
using Lighting = pluss::pl::LightingMode;
inline const std::map<std::string, Lighting> lighting_modes{
  {"auto", Lighting::None}, {"off", Lighting::None}, {"flat", Lighting::Flat}, {"smooth", Lighting::Gouraud}
};

inline Section axis(std::string id, std::string title, Requirement requirement = Requirement::Plotted) {
  return {id, title, {
    {id+"Label", "Axis label", "TextInput", ""},
    {id+"LabelAngle", "Label rotation (°)", "NumericStepper", "", -half_turn, half_turn},
    {id+"Ticks", "Tick labels", "Toggle", "true"},
    {id+"TickAngle", "Tick rotation (°)", "NumericStepper", "", -half_turn, half_turn}
  }, requirement, axes_section};
}

// One schema drives the editor, request validation, project loading and resets.
// Empty angle values preserve Flash's automatic layout for dense categories.
inline std::vector<std::string> text_marker_names() {
  std::vector<std::string> names;
  for (const auto& marker : EditorPolicy::text_markers) names.emplace_back(marker.name);
  return names;
}

inline const std::vector<Section>& sections() {
  static const auto specs = [] {
    const auto base = pluss::pl::Theme::paper();
    const pluss::pl::StyleOptions style{};
    constexpr int minimum_divisions = 2; // One interior line.

    return std::vector<Section>{
      {"chart", "Title", {
        {"showTitle", "Show title", "Toggle", "true"},
        {"title", "Title", "TextInput", "", 0, 0, {}, "showTitle"},
        {"subtitle", "Subtitle", "TextInput", "", 0, 0, {}, "showTitle"},
        {"titleAlign", "Alignment", "Dropdown", "left", 0, 0, {"left", "center", "right"}, "showTitle"},
        size_control("titleSize", "Text size", "showTitle"),
        {"aspect", "Height (% of width)", "NumericStepper", "", 20, 300}
      }},
      {"series", "Series", {
        {"seriesOpacity", "Opacity (%)", "Slider", std::to_string(percent), 0, percent},
        size_control("lineWidth", "Line width", {}, "Lines"),
        {"trendline", "Trend line", "Toggle", "false", 0, 0, {}, {}, "Lines"},
        {"dateLabels", "Date labels", "Dropdown", "stored", 0, 0, {"stored", "month and short year", "month and year", "month"}, {}, "Area"},
        {"areaSteps", "Draw as steps", "Toggle", "false", 0, 0, {}, {}, "Area"},
        {"areaDots", "Dot on each point", "Toggle", "false", 0, 0, {}, {}, "Area"},
        {"areaKeyLine", "Legend sample as a line", "Toggle", "false", 0, 0, {}, "showLegend", "Area"},
        {"compareWith", "Compare with", "ColumnChoice", "", 0, 0, {}, {}, "Lines"},
        {"lineMeasures", "More lines", "ColumnChecklist", "", 0, 0, {}, {}, "Lines"},
        {"oneBar", "One bar of all categories", "Toggle", "false", 0, 0, {}, {}, "Bars"},
        {"lineBy", "Divide every line by the total of", "ColumnChoice", "", 0, 0, {}, {}, "Lines"},
        {"smooth", "Smooth curves", "Toggle", "false", 0, 0, {}, {}, "Lines,Area"},
        {"endTags", "Name each line at its end", "Toggle", "false", 0, 0, {}, {}, "Lines"},
        {"lineTint", "Tint under each line", "Toggle", "false", 0, 0, {}, {}, "Lines"},
        {"comparePeriod", "Compare with the period before in", "ColumnChoice", "", 0, 0, {}, {}, "Lines,Area"},
        {"compareName", "Name of the period before", "TextInput", "Previous", 0, 0, {}, "comparePeriod", "Lines,Area"},
        {"compareColour", "Colour of the period before", "ColourPicker", "", 0, 0, {}, "comparePeriod", "Lines,Area"},
        {"bandLow", "Band from", "ColumnChoice", "", 0, 0, {}, {}, "Lines"},
        {"bandHigh", "Band to", "ColumnChoice", "", 0, 0, {}, {}, "Lines"},
        size_control("barOutline", "Outline", {}, "Bars"),
        size_control("areaOutline", "Outline", {}, "Area"),
        size_control("markerSize", "Marker size", {}, "Markers"),
        size_control("boxOutline", "Outline", {}, "Boxes"),
        size_control("capSize", "Whisker caps", {}, "Boxes")
      }, Requirement::Plotted},
      {"legend", "Legend", {
        {"showLegend", "Show legend", "Toggle", "false"},
        {"legendName", "Label", "TextInput", "", 0, 0, {}, "showLegend"},
        {"legendPosition", "Position", "Dropdown", "auto", 0, 0, legend_choices(), "showLegend"},
        {"legendMarker", "Mark beside each name", "Dropdown", "box", 0, 0, {"box", "dot"}, "showLegend"},
        size_control("legendSize", "Text size", "showLegend"),
        {"legendFrame", "Frame", "Toggle", "true", 0, 0, {}, "showLegend"}
      }, Requirement::Still},
      {axes_section, "Axes", {}, Requirement::Plotted},
      axis("x", "X axis"), axis("y", "Y axis"),
      axis("z", "Z axis", Requirement::Spatial),
      {"grid", "Grid", {
        {"yGrid", "Horizontal", "Toggle", "false"},
        {"xGrid", "Vertical", "Toggle", "false"},
        {"gridColour", "Line colour", "ColourPicker", hex_colour(style.major_grid_light)},
        size_control("gridWidth", "Thickness"),
        {"gridOpacity", "Opacity (%)", "Slider", std::to_string(percent), 0, percent},
        {"minorGrid", "Minor lines", "Toggle", "false"},
        {"gridDivisions", "Divisions", "NumericStepper", std::to_string(style.minor_tick_divisions),
          minimum_divisions, style.minor_tick_limit_total + 1, {}, "minorGrid"},
        {"minorColour", "Minor colour", "ColourPicker", hex_colour(style.minor_grid_light), 0, 0, {}, "minorGrid"}
      }, Requirement::Plotted},
      {"style", "Appearance", {
        {"axes", "Axis lines", "Toggle", "true"},
        {"axisTitles", "Axis titles", "Toggle", "true"},
        {"ink", "Axis colour", "ColourPicker", hex_colour(base.foreground())},
        size_control("axisWidth", "Line width", "axes"),
        size_control("tickLength", "Tick length", "axes"),
        size_control("labelSize", "Axis labels"),
        size_control("tickSize", "Tick labels"),
        {"numbers", "Value ticks", "Dropdown", "auto", 0, 0, choices(tick_formats)}
      }, Requirement::Plotted, axes_section},
      {"labels", "Mark labels", {
        {"markLabels", "Show values", "Dropdown", "none", 0, 0, mark_positions},
        size_control("markSize", "Text size", {}, {})
      }, Requirement::Marked},
      {"rules", "Reference lines", {
        {"ruleLines", "Reference lines", "ReferenceLines", ""},
        {"ruleStyled", "Choose the look of the lines", "Toggle", "false"},
        {"ruleColour", "Line colour", "ColourPicker", "#b55036", 0, 0, {}, "ruleStyled"},
        {"ruleWidth", "Line width (points)", "Slider", "1", 1, 8, {}, "ruleStyled"},
        {"ruleDash", "Dash length (points, 0 is solid)", "Slider", "0", 0, 20, {}, "ruleStyled"}
      }, Requirement::Plotted},
      {"bubbles", "Bubbles", {
        {"bubbleSize", "Largest bubble radius (%)", "Slider", "8", 1, 50},
        {"pointGroup", "One bubble for each", "ColumnChoice", ""},
        {"pointXBy", "Divide the X totals by the totals of", "ColumnChoice", ""},
        {"pointYBy", "Divide the Y totals by the totals of", "ColumnChoice", ""}
      }, Requirement::Bubble},
      {"ring", "Ring", {
        {"pieHole", "Hole in the middle (%)", "Slider", "0", 0, 90},
        {"sliceColours", "Slice colours (#RRGGBB, separated by commas)", "TextInput", ""},
        {"sliceColumns", "Slices from the totals of these columns", "ColumnChecklist", ""}
      }, Requirement::Ring},
      {"waterfall", "Waterfall", {
        {"stepColumns", "Steps from the totals of these columns", "ColumnChecklist", ""},
        {"stepFalls", "Columns that fall (their totals are taken away)", "ColumnChecklist", ""},
        {"waterfallTotals", "Bars that stand on zero (names, or last, or none)", "TextInput", "last"},
        {"barWidth", "Bar width (% of the room each bar has)", "Slider", "80", 10, 100},
        {"riseColour", "Rise colour", "ColourPicker", "#1faa42"},
        {"fallColour", "Fall colour", "ColourPicker", "#d64550"}
      }, Requirement::Waterfall},
      {"animation", "Animate", {
        {"raceTop", "Bars shown", "NumericStepper", std::to_string(EditorPolicy::race_default_top), 2, int(EditorPolicy::race_max_names)},
        size_control("raceSpeed", "Speed"),
        {"raceLoop", "Loop", "Toggle", "false"}
      }, Requirement::Animated},
      {"animate", "Animate", {
        {"animateBy", "Animate by", "ColumnChoice", ""},
        size_control("animateSpeed", "Speed"),
        {"animateLoop", "Loop", "Toggle", "false"}
      }, Requirement::Still},
      {"table", "Table", {
        {"tableGroup", "One row for each", "LinkedColumnChoice", ""},
        {"tableGroup2", "Then open each row by", "LinkedColumnChoice", ""},
        {"tableColumns", "Columns shown", "ColumnChecklist", ""},
        {"tableLabels", "Column names", "ColumnNames", ""},
        {"tableOrder", "Show only these columns, in this order (separated by commas)", "TextInput", ""},
        {"tableCalcs", "Calculated columns", "CalculatedColumns", ""},
        {"tableRatioPlaces", "Decimals of calculated columns", "NumericStepper", "", 0, 6},
        {"tableLines", "Statement lines", "StatementLines", ""},
        {"tableChange", "Add change columns", "Toggle", "false"},
        {"tableCompare", "Compare periods", "Dropdown", "off", 0, 0, {"off", "previous"}},
        {"tableBenchmark", "Name of the earlier period", "TextInput", "Previous", 0, 0, {}, "tableCompare"},
        {"tablePeriod", "Period column for the changes", "ColumnChoice", ""},
        {"tableDelta", "Add the change of each ratio since the earlier period", "Toggle", "false"},
        {"tablePercent", "Add the percent change of each value since the earlier period", "Toggle", "false"},
        {"tableUnit", "Show amounts in", "Dropdown", "none", 0, 0, {"none", "thousands", "millions", "billions"}},
        {"tableChangeStyle", "Show statement percents as", "Dropdown", "percent", 0, 0, {"percent", "number"}},
        {"tableSort", "Sort by", "ShownColumnChoice", ""},
        {"tableDescending", "Largest first", "Toggle", "false"},
        {"tableLimit", "Rows shown", "NumericStepper", std::to_string(EditorPolicy::table_default_rows), 1, int(EditorPolicy::table_max_rows)},
        {"tableVisible", "Rows visible (0 shows all)", "NumericStepper", std::to_string(EditorPolicy::table_visible_rows), 0, int(EditorPolicy::table_max_rows)},
        {"tableTotals", "Totals row", "Dropdown", "none", 0, 0, table_totals},
        {"tableTotalShown", "Total only the rows shown", "Toggle", "false"},
        {"tableFill", "Fill the card height", "Toggle", "false"},
        size_control("tableTextSize", "Table text size")
      }, Requirement::Table},
      {"matrix", "Matrix", {
        {"matrixAggregate", "Value", "Dropdown", "sum", 0, 0, matrix_aggregates},
        {"matrixRowTotals", "Row totals", "Toggle", "false"},
        {"matrixColumnTotals", "Column totals", "Toggle", "false"},
        {"matrixScale", "Colour scale", "Toggle", "false"}
      }, Requirement::Matrix},
      {"tree", "Decomposition tree", {
        {"treeStatistic", "Value", "Dropdown", "sum", 0, 0, tree_statistics},
        {"treeBranches", "Branches shown under each part", "NumericStepper", std::to_string(EditorPolicy::tree_branches), 1, int(EditorPolicy::tree_branches_max)},
        {"treeDepth", "Levels shown", "NumericStepper", std::to_string(EditorPolicy::tree_depth), 1, int(EditorPolicy::tree_depth)}
      }, Requirement::Tree},
      {"influence", "Key influencers", {
        {"influenceListed", "Influencers listed", "NumericStepper", std::to_string(EditorPolicy::influencer_listed), 1, int(EditorPolicy::influencer_listed_max)},
        {"influenceMinRows", "Fewest rows a value needs", "NumericStepper", std::to_string(EditorPolicy::influencer_min_rows), 2, int(EditorPolicy::influencer_min_rows_max)}
      }, Requirement::Influence},
      {"aggregate", "Value", {
        {"aggregate", "Statistic", "Dropdown", "sum", 0, 0, {"sum", "mean", "median", "min", "max", "count", "distinct"}},
        {"order", "Category order", "Dropdown", "data", 0, 0, {"data", "name", "largest", "smallest"}},
        {"limit", "Categories shown", "NumericStepper", "", 1, int(EditorPolicy::plot_rows)},
        {"scale", "Multiply by", "TextInput", ""},
        {"divideBy", "Divide by the same statistic of", "ColumnChoice", ""}
      }, Requirement::Aggregated},
      {"cells", "Cells", {
        {"cfRule", "Rule", "Dropdown", "none", 0, 0, cell_rules},
        {"cfValue", "Than", "TextInput", "", 0, 0, {}},
        {"cfColour", "Colour", "ColourPicker", "#2f7de1", 0, 0, {}, {},
          {}, {{"Blue", "#2f7de1"}, {"Green", "#2e9e6b"}, {"Orange", "#e8913a"}, {"Red", "#d64545"}}},
        {"cfColumn", "Only in column", "ShownColumnChoice", ""},
        {"cfRule2", "Second rule", "Dropdown", "none", 0, 0, cell_rules},
        {"cfValue2", "Than", "TextInput", "", 0, 0, {}},
        {"cfColour2", "Colour", "ColourPicker", "#2e9e6b", 0, 0, {}, {},
          {}, {{"Blue", "#2f7de1"}, {"Green", "#2e9e6b"}, {"Orange", "#e8913a"}, {"Red", "#d64545"}}},
        {"cfColumn2", "Only in column", "ShownColumnChoice", ""},
        {"cfRule3", "Third rule", "Dropdown", "none", 0, 0, cell_rules},
        {"cfValue3", "Than", "TextInput", "", 0, 0, {}},
        {"cfColour3", "Colour", "ColourPicker", "#2e9e6b", 0, 0, {}, {},
          {}, {{"Blue", "#2f7de1"}, {"Green", "#2e9e6b"}, {"Orange", "#e8913a"}, {"Red", "#d64545"}}},
        {"cfColumn3", "Only in column", "ShownColumnChoice", ""},
        {"cfRule4", "Fourth rule", "Dropdown", "none", 0, 0, cell_rules},
        {"cfValue4", "Than", "TextInput", "", 0, 0, {}},
        {"cfColour4", "Colour", "ColourPicker", "#2e9e6b", 0, 0, {}, {},
          {}, {{"Blue", "#2f7de1"}, {"Green", "#2e9e6b"}, {"Orange", "#e8913a"}, {"Red", "#d64545"}}},
        {"cfColumn4", "Only in column", "ShownColumnChoice", ""},
        {"cfBarSide", "Bars start at", "Segmented", "left", 0, 0, {"left", "right"}},
        {"missingText", "Show missing values as", "TextInput", "\u2014"}
      }, Requirement::Cells},
      {"camera", "Camera", {
        {"cameraView", "View", "Dropdown", "auto", 0, 0, choices(camera_views)}
      }, Requirement::Spatial},
      {"lighting", "Lighting", {
        {"lightingMode", "Shading", "Dropdown", "auto", 0, 0, choices(lighting_modes)}
      }, Requirement::Lighting},
      {"canvas", "Background", {
        {"background", "Background", "ColourPicker", EditorPolicy::default_plot_background, 0, 0, {}, {}, {},
          {{"Ice", EditorPolicy::default_plot_background}, {"White", "#ffffff"},
           {"Mist", "#edf4fa"}, {"Sky", "#deefff"}}},
        {"cardEdge", "Coloured edge", "Toggle", "false"},
        {"cardEdgeColour", "Edge colour", "ColourPicker", "#2f7de1", 0, 0, {}, "cardEdge"},
        {"cardEdgeSide", "Edge on", "Segmented", "top", 0, 0, {"top", "left", "right", "bottom"}, "cardEdge"},
        {"cardMargin", "Card margin (px)", "Slider", "4", 0, 24},
        {"cardRule", "Line above the content", "Toggle", "true"},
        {"cardSolo", "Own card inside a card", "Toggle", "false"},
        {"cardFold", "Folded corner", "Toggle", "false"},
        {"cardFoldColour", "Corner colour", "ColourPicker", "#1d3f73", 0, 0, {}, "cardFold"},
        {"cardBorder", "Border", "Dropdown", "thin", 0, 0, {"none", "thin", "bold", "dashed"}},
        {"cardBorderColour", "Border colour", "ColourPicker", "#c9d6e4", 0, 0, {}, "cardBorder"},
        {"cardAlign", "Alignment of the content", "Dropdown", "centre", 0, 0, {"left", "centre", "right"}},
        {"cardInk", "Text colour", "ColourPicker", ""},
        {"cardFont", "Font", "Dropdown", "default", 0, 0, {"default", "serif", "monospace", "rounded"}}
      }},
      {"cards", "Summary cards", {
        {"showCards", "Show cards", "Toggle", "true"},
        {"showTotal", "Total", "Toggle", "true", 0, 0, {}, "showCards"},
        {"showAverage", "Average", "Toggle", "true", 0, 0, {}, "showCards"},
        {"showRows", "Row count", "Toggle", "true", 0, 0, {}, "showCards"}
      }, Requirement::Still},
      {"kpi", "KPI", {
        {"kpiAggregate", "Value", "Dropdown", "sum", 0, 0, kpi_aggregates},
        {"kpiStyle", "Format", "Segmented", "column", 0, 0, {"column", "decimal", "percent", "currency"}},
        {"kpiPlaces", "Decimals", "NumericStepper", "", 0, 6},
        {"kpiLabel", "Name", "TextInput", ""},
        {"kpiNameSize", "Name size (% of card height, 0 is automatic)", "NumericStepper", "", 0, 100},
        {"kpiAlign", "Align", "Segmented", "centre", 0, 0, {"centre", "left"}}
      }, Requirement::Card},
      {"kpinumber", "Number", {
        {"kpiFormula", "Formula", "FormulaText", ""},
        {"kpiScale", "Multiply by", "TextInput", "", 0, 0, {}, "="},           // kept for projects that set them; a formula replaces both
        {"kpiDivideBy", "Divide by", "LinkedNumberChoice", "", 0, 0, {}, "="},
        {"kpiPrefix", "Prefix", "TextInput", ""},
        {"kpiUnit", "Suffix", "TextInput", ""},
        {"kpiInk", "Number colour", "ColourPicker", EditorPolicy::kpi_ink}
      }, Requirement::Card, "kpi"},
      {"kpicompare", "Comparison", {
        {"kpiCompare", "Compare with", "Dropdown", "target", 0, 0, {"target", "previous", "column"}},
        {"kpiBenchmark", "Comparison label", "TextInput", ""},
        {"kpiTarget", "Target", "TextInput", ""},
        {"kpiBetter", "Better when", "Segmented", "higher", 0, 0, {"higher", "lower"}},
        {"kpiBenchmarkFormula", "Benchmark formula", "FormulaText", "", 0, 0, {}, "kpiCompare"},
        {"kpiBenchmarkColumn", "Benchmark", "ColumnChoice", "", 0, 0, {}, "="},
        {"kpiBenchmarkDivideBy", "Divide benchmark by", "ColumnChoice", "", 0, 0, {}, "="},
        {"kpiPeriod", "Period", "ColumnChoice", "", 0, 0, {}, "kpiCompare"},
        {"kpiTrend", "Trend line", "Toggle", "false", 0, 0, {}, "kpiPeriod"},
        {"kpiTrendStyle", "Trend as", "Segmented", "line", 0, 0, {"line", "bars"}, "kpiTrend"},
        {"kpiTrendBox", "Trend box (left, top, width, height)", "TextInput", "", 0, 0, {}, "kpiTrend"}
      }, Requirement::Card, "kpi"},
      {"kpimore", "More", {
        {"kpiIcon", "Badge", "Dropdown", "none", 0, 0, {"none", "currency", "percent", "trend", "count"}},
        {"kpiParts", "Standard lines", "Toggle", "true"},
        {"kpiTexts", "Text boxes", "TextInput", ""},
        {"kpiTop", "Leader among", "LinkedColumnChoice", ""},
        {"kpiDisplay", "Show as", "Segmented", "number", 0, 0, {"number", "gauge"}},
        {"gaugeMin", "Gauge from", "TextInput", "0", 0, 0, {}, "kpiDisplay"},
        {"gaugeMax", "Gauge to", "TextInput", "", 0, 0, {}, "kpiDisplay"}
      }, Requirement::Card, "kpi"},
      {"words", "Text", {
        {"textBody", "Text", "TextBox", ""},
        {"textSize", "Text size", "NumericStepper", "16", 10, 48},
        {"textAlign", "Align", "Dropdown", "left", 0, 0, {"left", "centre"}},
        {"bulletMarker", "Bullet marker", "Dropdown", "bullet", 0, 0, text_marker_names()},
        {"bulletSize", "Bullet size (%)", "NumericStepper", "100", 50, 300},
        {"bulletColour", "Bullet colour", "ColourPicker", EditorPolicy::text_ink},
        {"subMarker", "Sub bullet marker", "Dropdown", "ring", 0, 0, text_marker_names()},
        {"subSize", "Sub bullet size (%)", "NumericStepper", "100", 50, 300},
        {"subColour", "Sub bullet colour", "ColourPicker", EditorPolicy::text_ink}
      }, Requirement::Words},
      {"picture", "Picture", {
        {"pictureData", "Picture", "PictureFile", ""},
        {"pictureFit", "Fit", "Dropdown", "whole picture", 0, 0, {"whole picture", "fill the card"}},
        {"pictureWidth", "Width on the page (%)", "NumericStepper", "100", 5, 100},
        {"pictureDescription", "Description for screen readers", "TextInput", ""}
      }, Requirement::Picture},
      {"citation", "Citation", {
        {"citeAuthor", "Author", "TextInput", ""},
        {"citeYear", "Year", "TextInput", ""},
        {"citeTitle", "Title", "TextInput", ""},
        {"citePublisher", "Publisher or journal", "TextInput", ""},
        {"citeAddress", "Address", "TextInput", ""},
        {"citeShow", "Show as", "Dropdown", "author and year", 0, 0, {"author and year", "number", "full"}},
        {"citeSize", "Text size", "NumericStepper", "14", 10, 48}
      }, Requirement::Citation},
      {"listing", "Bibliography", {
        {"listTitle", "Heading", "TextInput", "Sources"},
        {"listOrder", "Order", "Dropdown", "as cited", 0, 0, {"as cited", "by author"}},
        {"listSize", "Text size", "NumericStepper", "14", 10, 48}
      }, Requirement::Listing},
      {"choices", "Parameter choices", {
        {"choiceNames", "Parameters to show", "TextInput", ""},
        {"choiceSize", "Text size", "NumericStepper", "14", 10, 48}
      }, Requirement::Choices}
    };
  }();
  return specs;
}

inline void retain_supported(Settings& settings, Capabilities capabilities) {
  for (const auto& section : sections())
    if (!capabilities.supports(section.requirement))
      for (const auto& field : section.fields) settings.erase(field.key);
}

// Settings a single visual owns; they describe its data or its words, so a project default would make no sense.
inline const std::set<std::string>& visual_only() {
  static const std::set<std::string> keys{"oneBar", "lineMeasures", "lineBy", "smooth", "endTags", "lineTint", "dateLabels", "areaKeyLine", "areaSteps", "areaDots", "compareColour", "compareName", "comparePeriod", "title", "subtitle", "legendName", "xLabel", "yLabel", "zLabel", "animateBy", "ruleY", "ruleYLabel", "ruleX", "ruleXLabel", "ruleSlope", "ruleIntercept", "ruleSlopeLabel",
                                          "tableTextSize", "tableFill", "tableColumns", "tableCalcs", "tableLabels", "tableOrder", "tablePercent", "tableUnit", "tableChangeStyle", "tableSort", "tableDescending", "kpiLabel", "kpiNameSize", "kpiIcon", "kpiAlign", "kpiTrendBox", "kpiParts", "kpiTexts", "kpiBenchmark", "kpiTarget", "kpiStyle", "kpiPlaces", "tableGroup", "tableGroup2", "tableLines", "tableChange", "tableCompare", "tableBenchmark", "tablePeriod", "tableDelta", "kpiTop", "kpiPeriod", "kpiBenchmarkColumn", "kpiBenchmarkDivideBy", "kpiFormula", "kpiBenchmarkFormula", "kpiTrend", "kpiTrendStyle", "kpiPrefix", "treeStatistic", "influenceMinRows", "tableRatioPlaces", "tableTotalShown", "tableRatioPercent6",
                                          "pointGroup", "pointXBy", "pointYBy", "stepColumns", "stepFalls", "sliceColumns", "aspect"};
  return keys;
}

// The value a field has when nothing overrides it.
inline const std::map<std::string, std::string>& initial_values() {
  static const auto initials = [] {
    std::map<std::string, std::string> table;
    for (const auto& section : sections()) for (const auto& field : section.fields) table.emplace(field.key, field.initial);
    return table;
  }();
  return initials;
}

// The text a field holds: a string no longer than its control allows. Every place a value enters calls this one check.
inline void check_text(const Field& field, const Json& node) {
  if (node.kind != Json::Kind::String) throw pluss::Error("Invalid " + field.label);
  const auto limit = field.control == "PictureFile" ? max_picture_bytes : (field.control == "TextBox" || field.control == "ColumnNames" || field.control == "StatementLines" || field.control == "CalculatedColumns" || field.control == "ReferenceLines") ? max_lines_bytes : max_text_bytes;
  if (node.scalar.size() > limit)
    throw pluss::Error(field.label + " may hold at most " + std::to_string(limit) + " characters");
}

// One check for every place a value enters: a visual's overrides and the project defaults.
inline void check_value(const Field& field, const std::string& value) {
  if (field.control == "NumericStepper" || field.control == "Slider") {
    int n = 0;
    const auto end = value.data() + value.size();
    const auto [pos, error] = std::from_chars(value.data(), end, n);
    if (pos != end || error != std::errc{} || n < field.min || n > field.max)
      throw pluss::Error("Invalid " + field.label);
  } else if (field.control == "ColourPicker") (void)parse_colour(value);
  else if (field.control == "PictureFile") { if (!value.empty()) (void)picture_file::read(value); }
  else if (field.control == "Toggle" && value != "true" && value != "false")
    throw pluss::Error("Invalid switch value");
  else if (field.control == "Dropdown" && value.size() > 1 && value.front() == '@') return;   // a parameter picks the choice
  else if (!field.choices.empty() && std::find(field.choices.begin(), field.choices.end(), value) == field.choices.end())
    throw pluss::Error("Invalid " + field.label);
}


// The ratio settings an earlier editor wrote (one numerator, divisor, name, percent and share switch for each of up to six columns) read as
// one calculated column each, so a saved project opens as it was. Returns the lines and how many old keys they used.
inline std::pair<std::string, std::size_t> migrated_ratios(const Json& json) {
  std::string lines;
  std::size_t used = 0;
  const auto text = [&](const std::string& key) -> std::string {
    const auto* node = json.get(key);
    if (!node) return {};
    ++used;
    return node->scalar;
  };
  for (const std::string suffix : {"", "2", "3", "4", "5", "6"}) {
    const auto of = text("tableRatioOf" + suffix), by = text("tableRatioBy" + suffix);
    auto name = text("tableRatioName" + suffix);
    const bool percent = text("tableRatioPercent" + suffix) == "true", share = text("tableRatioShare" + suffix) == "true";
    if (of.empty() && by.empty() && !share) continue;
    if (of.empty() && !share) continue;   // a divisor alone is half a ratio: the formula below stays incomplete and the table says so
    if (name.empty()) name = share ? of + " share" : (of.empty() ? "ratio" : of + " \xC3\xB7 " + by);
    lines += (lines.empty() ? "" : "\n") + name + " = " + (share ? "data[" + of + "] / SUM(data[" + of + "])" : "data[" + of + "] / data[" + by + "]") + (percent ? " : percent" : "");
  }
  return {lines, used};
}

// The three reference lines an earlier editor held as separate boxes (a horizontal line, a vertical line, an inclined line, each with a label)
// read as one line each of the list. Returns the lines and how many old keys they used.
inline std::pair<std::string, std::size_t> migrated_rules(const Json& json) {
  std::string lines;
  std::size_t used = 0;
  const auto text = [&](const char* key) -> std::string {
    const auto* node = json.get(key);
    if (!node) return {};
    ++used;
    return node->scalar;
  };
  const auto add = [&](const std::string& kind, const std::string& value, const std::string& label) {
    lines += (lines.empty() ? "" : "\n") + kind + " = " + value + (label.empty() ? "" : " : " + label);
  };
  const auto y = text("ruleY"), y_label = text("ruleYLabel"), x = text("ruleX"), x_label = text("ruleXLabel");
  const auto slope = text("ruleSlope"), intercept = text("ruleIntercept"), slope_label = text("ruleSlopeLabel");
  if (!y.empty()) add("horizontal", y, y_label);
  if (!x.empty()) add("vertical", x, x_label);
  if (!slope.empty() || !intercept.empty()) add("inclined", (slope.empty() ? "0" : slope) + ", " + (intercept.empty() ? "0" : intercept), slope_label);
  return {lines, used};
}

// A visual keeps only what differs from what it would inherit: the project default, or the field's own initial value.
inline Settings validate(const Json& json, Capabilities capabilities, const Settings* inherited = nullptr, bool keep = false) {
  if (json.kind != Json::Kind::Object) throw pluss::Error("Invalid chart settings");
  Settings result;
  std::size_t found = 0;
  for (const auto& section : sections()) for (const auto& field : section.fields) {
    auto* node = json.get(field.key);
    if (!node) continue;
    if (!capabilities.supports(section.requirement)) throw pluss::Error(section.title + " is unavailable for this plot");
    ++found;
    const auto& value = node->scalar;
    check_text(field, *node);
    const auto base = inherited ? inherited->find(field.key) : Settings::const_iterator{};
    if (!keep && value == (inherited && base != inherited->end() ? base->second : field.initial)) continue;
    check_value(field, value);
    result.emplace(field.key, value);
  }
  const auto [calcs, old_keys] = migrated_ratios(json);
  if (old_keys && !calcs.empty() && !json.get("tableCalcs")) {
    if (!capabilities.supports(Requirement::Table)) throw pluss::Error("Table is unavailable for this plot");
    found += old_keys;
    result.emplace("tableCalcs", calcs);
  } else found += old_keys;
  const auto [rules, old_rules] = migrated_rules(json);
  if (old_rules && !rules.empty() && !json.get("ruleLines")) {
    if (!capabilities.supports(Requirement::Plotted)) throw pluss::Error("Reference lines is unavailable for this plot");
    result.emplace("ruleLines", rules);
  }
  found += old_rules;
  if (found != json.object.size()) throw pluss::Error("Unknown chart setting");
  return result;
}

// Project defaults: any shared field, whatever the visual, with values that equal the initial one dropped.
inline Settings validate_defaults(const Json& json) {
  if (json.kind != Json::Kind::Object) throw pluss::Error("Invalid project defaults");
  Settings result;
  std::size_t found = 0;
  for (const auto& section : sections()) for (const auto& field : section.fields) {
    auto* node = json.get(field.key);
    if (!node) continue;
    if (visual_only().contains(field.key)) throw pluss::Error(field.label + " belongs to one visual");
    ++found;
    const auto& value = node->scalar;
    check_text(field, *node);
    if (value == field.initial) continue;
    check_value(field, value);
    result.emplace(field.key, value);
  }
  if (found != json.object.size()) throw pluss::Error("Unknown project default");
  return result;
}

// What a renderer reads: the defaults under the visual's overrides. A value equal to the field's initial one is dropped,
// because the renderers treat a present key as "changed".
inline Settings inherit(const Settings& outer, const Settings& inner) {
  Settings merged = outer;
  for (const auto& [key, value] : inner) merged.insert_or_assign(key, value);
  return merged;
}
// A dark background reads with light ink unless the visual names its own ink; a light one keeps the standard ink.
inline void readable_ink(Settings& settings) {
  const auto background = settings.find("background");
  if (background == settings.end() || settings.contains("ink")) return;
  const auto colour = parse_colour(background->second);
  const double luma = 0.299 * colour.red + 0.587 * colour.green + 0.114 * colour.blue;
  if (luma < EditorPolicy::dark_background_luma) settings["ink"] = EditorPolicy::light_ink;
}

inline Settings effective(const Settings& defaults, const Settings& page, const Settings& overrides) {
  Settings merged = inherit(inherit(defaults, page), overrides);
  readable_ink(merged);
  std::erase_if(merged, [](const auto& entry) {
    const auto at = initial_values().find(entry.first);
    return at != initial_values().end() && at->second == entry.second;
  });
  return merged;
}

inline void apply_grid(pluss::pl::Pane& pane, const Settings& settings) {
  using pluss::pl::GridStyle;
  // The schema stores only overrides. Keep the existing axis keys for saved pages.
  const bool vertical = settings.contains("xGrid");
  const bool horizontal = settings.contains("yGrid");
  const bool minor = settings.contains("minorGrid");
  const auto preset = minor ? GridStyle::MajorMinor : GridStyle::Major;
  pluss::pl::flash::set_style(pane, vertical || horizontal ? preset : GridStyle::None);
  // Flash presets cover both axes. Suppress only the directions the user turned off.
  if (!vertical) pane.x_major_grid(false).x_minor_grid(false);
  if (!horizontal) pane.y_major_grid(false).y_minor_grid(false);
}

// The reference lines, one `kind = numbers : label` per line: `horizontal = 50 : Target`, `vertical = 3`, `inclined = 0.5, 2 : Trend` (a slope and an
// intercept). A line is drawn where its numbers say, with its label beside it; no lines draws nothing.
inline void apply_rules(pluss::pl::Pane& pane, const Settings& settings) {
  const auto trim = [](std::string value) {
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos) return std::string();
    return value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
  };
  const auto number = [&](const std::string& text) {
    double value = 0.0;
    std::size_t used = 0;
    const auto word = trim(text);
    try { value = std::stod(word, &used); }
    catch (const std::exception&) { used = 0; }
    if (word.empty() || used != word.size() || !std::isfinite(value)) throw pluss::Error("A reference line must be at a number");
    return value;
  };
  // The look the user chose (colour, width, dashes); without the toggle the theme draws the lines.
  pluss::pl::RuleStyle look;
  if (const auto on = settings.find("ruleStyled"); on != settings.end() && on->second == "true") {
    if (const auto at = settings.find("ruleColour"); at != settings.end()) look.color = parse_colour(at->second);
    if (const auto at = settings.find("ruleWidth"); at != settings.end()) look.width = std::stod(at->second);
    if (const auto at = settings.find("ruleDash"); at != settings.end()) look.dash = std::stod(at->second);
  }
  const auto lines = settings.find("ruleLines");
  if (lines == settings.end()) return;
  const auto& text = lines->second;
  for (std::size_t start = 0; start <= text.size();) {
    auto end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    const auto line = text.substr(start, end - start);
    start = end + 1;
    if (trim(line).empty()) continue;
    const auto equals = line.find('=');
    if (equals == std::string::npos) throw pluss::Error("A reference line reads: horizontal = 50 : label");
    const auto kind = trim(line.substr(0, equals));
    auto rest = line.substr(equals + 1);
    std::string label;
    if (const auto colon = rest.find(':'); colon != std::string::npos) {
      label = trim(rest.substr(colon + 1));
      rest = rest.substr(0, colon);
    }
    if (kind == "horizontal") pane.rule_y(number(rest), label, look);
    else if (kind == "vertical") pane.rule_x(number(rest), label, look);
    else if (kind == "inclined") {
      const auto comma = rest.find(',');
      const double slope = number(rest.substr(0, comma));
      const double intercept = comma == std::string::npos ? 0.0 : number(rest.substr(comma + 1));
      pane.rule_slope(slope, intercept, label, look);
    } else throw pluss::Error("A reference line is horizontal, vertical or inclined");
  }
}

inline double factor(const Settings& settings, const char* key) {
  return settings.contains(key) ? std::stod(settings.at(key)) / percent : 1.0;
}

inline void style(pluss::pl::Studio& studio, const Settings& settings) {
  const auto scale = [&](const char* key) { return factor(settings, key); };
  pluss::pl::flash::set_context(studio, EditorPolicy::report_width, EditorPolicy::report_height,
                                scale("tickSize"), scale("labelSize"));
  auto options = studio.style_options();
  options.axis_line_stroke_pt *= scale("axisWidth");
  options.tick_length_em *= scale("tickLength");
  options.key_font_pt *= scale("legendSize");
  options.columns_outline_stroke_pt *= scale("barOutline");
  options.mark_label_font_pt *= scale("markSize");
  options.filled_outline_stroke_pt *= scale("areaOutline");
  options.marker_radius_per_sqrt_size *= scale("markerSize");
  options.marker3d_radius_per_sqrt_size *= scale("markerSize");
  options.quartet_box_stroke_pt *= scale("boxOutline");
  options.quartet_whisker_cap_share *= scale("capSize");
  if (settings.contains("seriesOpacity")) options.marker_min_fill_alpha = 0;
  if (settings.contains("xGrid") || settings.contains("yGrid")) {
    const auto width = scale("gridWidth");
    options.grid_major_stroke_pt *= width;
    options.grid_minor_stroke_pt *= width;
    const auto opacity = scale("gridOpacity");
    const auto colour = [&](const char* key, pluss::pl::Rgba& light, pluss::pl::Rgba& dark) {
      if (settings.contains(key)) light = dark = parse_colour(settings.at(key));
      light.alpha *= opacity;
      dark.alpha *= opacity;
    };
    colour("gridColour", options.major_grid_light, options.major_grid_dark_background);
    colour("minorColour", options.minor_grid_light, options.minor_grid_dark_background);
    if (settings.contains("gridDivisions")) options.minor_tick_divisions = std::stoi(settings.at("gridDivisions"));
  }
  studio.style(options);
  if (settings.contains("showLegend")) {
    if (settings.contains("legendPosition") && settings.at("legendPosition") == "below") studio.legend(pluss::pl::KeyDock::South).legend_shape(pluss::pl::KeyShape::Horizontal);
    if (settings.contains("legendMarker") && settings.at("legendMarker") == "dot") studio.legend_marker(pluss::pl::KeyMarker::Dot);
    if (settings.contains("legendFrame")) studio.legend_frame(pluss::pl::KeyFrame::None);
  }
  const auto& base = studio.theme_tokens();
  pluss::pl::flash::set_theme(studio, pluss::pl::Theme(base.name(), base.accents(),
    parse_colour(settings.contains("background") ? settings.at("background") : EditorPolicy::default_plot_background),
    settings.contains("ink") ? parse_colour(settings.at("ink")) : base.foreground(), base.surface_palette()));
}

inline void apply(pluss::pl::Pane& pane, pluss::pl::Trace& trace, const Settings& settings,
                  std::string_view colour, const std::string& measure, bool horizontal) {
  namespace flash = pluss::pl::flash;
  auto stroke = parse_colour(colour);
  stroke.alpha *= factor(settings, "seriesOpacity");
  trace.stroke(stroke);
  if (trace.kind() == pluss::pl::TraceKind::Quartet)
    trace.palette(pluss::pl::PaletteRamp("series", {stroke, stroke}));
  if (settings.contains("lineWidth") && (trace.kind() == pluss::pl::TraceKind::Trend || trace.kind() == pluss::pl::TraceKind::Path3))
    trace.width(static_cast<float>(trace.stroke_width() * factor(settings, "lineWidth")));
  if (settings.contains("showLegend")) {
    if (settings.contains("legendName") || trace.label_text().empty()) trace.label(settings.contains("legendName") ? settings.at("legendName") : measure);   // a layer already named keeps its name
    const bool below = settings.contains("legendPosition") && settings.at("legendPosition") == "below";
    if (!below) flash::legend(pane, settings.contains("legendPosition") ? legend_positions.at(settings.at("legendPosition")) : Place::Auto);
    if (settings.contains("legendFrame")) flash::legend_frame(pane, pluss::pl::KeyFrame::None);
    if (settings.contains("legendMarker") && settings.at("legendMarker") == "dot") pane.legend_marker(pluss::pl::KeyMarker::Dot);
  }
  if (settings.contains("axisTitles") && settings.at("axisTitles") == "false") pane.x_label("").y_label("").z_label("");   // a typed title below still wins
  if (settings.contains("axes")) flash::tickless(pane);
  apply_grid(pane, settings);
  apply_rules(pane, settings);
  for (const auto& [key, value] : settings) {
    if (key == "xLabel") pane.x_label(value);
    else if (key == "yLabel") pane.y_label(value).y_label_centered().y_label_full();
    else if (key == "xLabelAngle") pane.x_label_rotation(std::stoi(value));
    else if (key == "yLabelAngle") pane.y_label_rotation(std::stoi(value));
    else if (key == "xTickAngle") pane.x_tick_rotation(std::stoi(value));
    else if (key == "yTickAngle") pane.y_tick_rotation(std::stoi(value));
    else if (key == "xTicks") pane.x_tick_labels(value == "true");
    else if (key == "yTicks") pane.y_tick_labels(value == "true");
    else if (key == "zLabel") pane.z_label(value);
    else if (key == "zLabelAngle") pane.z_label_rotation(std::stoi(value));
    else if (key == "zTickAngle") pane.z_tick_rotation(std::stoi(value));
    else if (key == "zTicks") pane.z_tick_labels(value == "true");
    else if (key == "cameraView") flash::camera_preset3d(pane, camera_views.at(value));
    else if (key == "lightingMode") {
      flash::Trace3DOptions options;
      options.lighting = lighting_modes.at(value);
      flash::trace3d(trace, options);
      if (*options.lighting != Lighting::None) flash::lighting3d(pane, {});
    }
    else if (key == "numbers") {
      if (horizontal) pane.x_tick_format(tick_formats.at(value));
      else pane.y_tick_format(tick_formats.at(value));
    }
  }
}
} // namespace pluss::bi::editor::charts
