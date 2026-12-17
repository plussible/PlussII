#include <BI_tools/EditorProject.h>
#include <BI_tools/Json.h>

#include <algorithm>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace pluss::bi::editor {
namespace {

std::string read_file(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) throw pluss::Error("Cannot read " + path.string());
  return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

std::string html_escape(std::string_view value) {
  std::string out;
  for (char c : value) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

std::string quoted(std::string_view value) {
  return '"' + detail::json_escape(value) + '"';
}

const Json& required(const Json& object, std::string_view key, Json::Kind kind) {
  const auto* value = object.get(key);
  if (!value || value->kind != kind) throw pluss::Error("Invalid PlussBI project: expected " + std::string(key));
  return *value;
}

std::string required_text(const Json& object, std::string_view key) {
  return required(object, key, Json::Kind::String).scalar;
}

double numeric(std::string_view text) {
  std::size_t used = 0;
  const double value = std::stod(std::string(text), &used);
  if (used != text.size()) throw pluss::Error("Filter value must be a number");
  return value;
}

} // namespace

Project::Project(fs::path file)
    : file_(fs::absolute(std::move(file))),
      nexus_(std::vector<std::pair<std::string, pluss::table::DataFrame>>{}) {
  if (fs::exists(file_)) load();
}

void Project::import_csv(std::string_view filename, std::string_view bytes) {
  if (bytes.empty()) throw pluss::Error("Choose a nonempty CSV file");
  if (bytes.size() > 32 * 1024 * 1024) throw pluss::Error("CSV exceeds the 32 MiB import limit");
  const std::string safe_name = fs::path(filename).filename().string();
  if (safe_name.empty() || fs::path(safe_name).extension() != ".csv")
    throw pluss::Error("Choose a .csv file");

  fs::path assets = file_;
  assets += ".assets";
  fs::create_directories(assets);
  const fs::path path = assets / "source.csv";
  const fs::path pending = assets / "source.pending.csv";
  {
    std::ofstream out(pending, std::ios::binary | std::ios::trunc);
    if (!out) throw pluss::Error("Cannot write imported CSV");
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!out) throw pluss::Error("Cannot write imported CSV");
  }
  auto frame = pluss::table::DataFrame::load_csv(pending.string());
  fs::rename(pending, path);
  source_ = path;
  table_name_ = fs::path(safe_name).stem().string();
  steps_.clear();
  nexus_ = pluss::bundle::Nexus({{table_name_, std::move(frame)}});
}

pluss::table::DataFrame Project::evaluate() const {
  if (!has_source()) throw pluss::Error("Import a CSV first");
  auto frame = nexus_.frame(table_name_);
  for (const auto& step : steps_) {
    if (std::find(frame.features().begin(), frame.features().end(), step.feature) == frame.features().end())
      throw pluss::Error("Unknown column: " + step.feature);
    const auto column = frame.features(step.feature);
    if (step.relation == "text_eq") frame = frame.filter(column.eq(step.value));
    else if (step.relation == "text_ne") frame = frame.filter(column.ne(step.value));
    else if (step.relation == "number_eq") frame = frame.filter(column.eq(numeric(step.value)));
    else if (step.relation == "number_ne") frame = frame.filter(column.ne(numeric(step.value)));
    else if (step.relation == "gt") frame = frame.filter(column.gt(numeric(step.value)));
    else if (step.relation == "ge") frame = frame.filter(column.ge(numeric(step.value)));
    else if (step.relation == "lt") frame = frame.filter(column.lt(numeric(step.value)));
    else if (step.relation == "le") frame = frame.filter(column.le(numeric(step.value)));
    else throw pluss::Error("Unknown filter operation");
  }
  return frame;
}

void Project::filter(std::string feature, std::string relation, std::string value) {
  if (feature.empty() || value.empty()) throw pluss::Error("Choose a column and value");
  if (steps_.size() >= 128) throw pluss::Error("This project has reached the 128 filter step limit");
  steps_.push_back({std::move(feature), std::move(relation), std::move(value)});
  try { (void)evaluate(); }
  catch (...) { steps_.pop_back(); throw; }
}

void Project::undo() {
  if (!steps_.empty()) steps_.pop_back();
}

std::string Project::preview_html() const {
  if (!has_source()) return "<p class=\"empty\">Import a CSV to start exploring your data.</p>";
  const auto frame = evaluate();
  const auto shown = frame.head(20, false);
  return "<p class=\"count\">" + std::to_string(frame.ncases()) + " rows · " +
      std::to_string(frame.nfeatures()) + " columns · showing up to 20 rows</p><pre>" +
      html_escape(shown.to_string()) + "</pre>";
}

std::string Project::state_json() const {
  std::string columns = "[";
  if (has_source()) {
    for (const auto& name : nexus_.frame(table_name_).features()) {
      if (columns.size() > 1) columns += ',';
      columns += quoted(name);
    }
  }
  columns += ']';
  std::string steps = "[";
  for (const auto& step : steps_) {
    if (steps.size() > 1) steps += ',';
    steps += "{\"feature\":" + quoted(step.feature) + ",\"relation\":" + quoted(step.relation) +
             ",\"value\":" + quoted(step.value) + '}';
  }
  steps += ']';
  return "{\"file\":" + quoted(file_.string()) + ",\"table\":" + quoted(table_name_) +
         ",\"columns\":" + columns + ",\"steps\":" + steps +
         ",\"preview\":" + quoted(preview_html()) + '}';
}

void Project::save() const {
  std::string source;
  if (has_source()) source = fs::relative(source_, file_.parent_path()).generic_string();
  std::string json = "{\n  \"version\": 1,\n  \"source\": " + quoted(source) +
                     ",\n  \"table\": " + quoted(table_name_) + ",\n  \"steps\": [";
  for (std::size_t i = 0; i < steps_.size(); ++i) {
    const auto& step = steps_[i];
    if (i) json += ',';
    json += "\n    {\"feature\": " + quoted(step.feature) + ", \"relation\": " + quoted(step.relation) +
            ", \"value\": " + quoted(step.value) + '}';
  }
  json += "\n  ]\n}\n";
  fs::create_directories(file_.parent_path());
  fs::path pending = file_; pending += ".tmp";
  {
    std::ofstream out(pending, std::ios::binary | std::ios::trunc);
    if (!out) throw pluss::Error("Cannot save " + file_.string());
    out << json;
    if (!out) throw pluss::Error("Cannot save " + file_.string());
  }
  fs::rename(pending, file_);
}

void Project::load() {
  const auto root = JsonReader(read_file(file_)).parse();
  if (!root || root->kind != Json::Kind::Object || !root->get("version") ||
      root->get("version")->scalar != "1")
    throw pluss::Error("Unsupported or invalid PlussBI project version");
  const std::string source = required_text(*root, "source");
  const std::string table = required_text(*root, "table");
  const auto& steps = required(*root, "steps", Json::Kind::Array);
  if (steps.array.size() > 128) throw pluss::Error("Too many project steps");
  std::vector<FilterStep> loaded;
  for (const auto& item : steps.array) {
    if (item.kind != Json::Kind::Object) throw pluss::Error("Invalid filter step");
    loaded.push_back({required_text(item, "feature"), required_text(item, "relation"),
                      required_text(item, "value")});
  }
  if (!source.empty()) {
    source_ = fs::weakly_canonical(file_.parent_path() / source);
    table_name_ = table;
    nexus_ = pluss::bundle::Nexus({{table_name_, pluss::table::DataFrame::load_csv(source_.string())}});
  }
  steps_ = std::move(loaded);
  if (has_source()) (void)evaluate();
}

void Project::export_html(const fs::path& destination) const {
  if (!has_source()) throw pluss::Error("Import a CSV before exporting");
  const auto frame = evaluate();
  std::ofstream out(destination, std::ios::binary | std::ios::trunc);
  if (!out) throw pluss::Error("Cannot write " + destination.string());
  out << "<!doctype html><html lang=\"en\"><meta charset=\"utf-8\"><title>" << html_escape(table_name_)
      << " · PlussBI</title><style>body{font:16px system-ui;background:#f7f9fc;color:#12213a;margin:4vw}"
         "pre{background:white;border:1px solid #dbe3ef;border-radius:12px;padding:24px;overflow:auto}"
         "</style><h1>" << html_escape(table_name_) << "</h1><p>" << frame.ncases()
      << " rows · " << frame.nfeatures() << " columns</p><pre>"
      << html_escape(frame.head(200, false).to_string()) << "</pre>";
  if (frame.ncases() > 200) out << "<p>Preview limited to 200 rows.</p>";
  out << "</html>";
  if (!out) throw pluss::Error("Cannot finish export");
}

} // namespace pluss::bi::editor
