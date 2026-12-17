#pragma once

#include <pluss/bi/detail/json_lite.h>
#include <bundle/Nexus.h>

#include <filesystem>
#include <string>
#include <vector>

namespace pluss::bi::editor {

// UI commands are stored as data and replayed against the source. The browser
// never performs a DataFrame operation or writes the project file itself.
struct FilterStep {
  std::string feature;
  std::string relation;
  std::string value;
};

class Project {
public:
  explicit Project(std::filesystem::path file);
  void import_csv(std::string_view filename, std::string_view bytes);
  void filter(std::string feature, std::string relation, std::string value);
  void undo();
  void save() const;
  void load();
  void export_html(const std::filesystem::path& destination) const;
  [[nodiscard]] std::string state_json() const;
  [[nodiscard]] bool has_source() const noexcept { return !source_.empty(); }

private:
  [[nodiscard]] pluss::table::DataFrame evaluate() const;
  [[nodiscard]] std::string preview_html() const;

  std::filesystem::path file_;
  std::filesystem::path source_;
  std::string table_name_;
  std::vector<FilterStep> steps_;
  pluss::bundle::Nexus nexus_;
};

} // namespace pluss::bi::editor
