#pragma once
#include <map>
#include <string>
#include <vector>

// The icons a page button can wear. Each is the path of a 24 by 24 outline drawing; the shared page draws it inside a button
// named by the label, so the icon is only the picture and the label stays the accessible name.
namespace pluss::bi::editor {

inline const std::map<std::string, std::string>& page_icons() {
  static const std::map<std::string, std::string> icons{
    {"home", "M3 11 12 3l9 8M5 10v10h5v-6h4v6h5V10"},
    {"chart", "M4 20V4M4 20h16M8 16v-5M12 16V7M16 16v-8"},
    {"globe", "M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18M3 12h18M12 3c3 3 3 15 0 18M12 3c-3 3-3 15 0 18"},
    {"box", "M12 3 4 7v10l8 4 8-4V7zM4 7l8 4 8-4M12 11v10"},
    {"people", "M9 11a3 3 0 1 0 0-6 3 3 0 0 0 0 6M3 20c0-3 3-5 6-5s6 2 6 5M16 11a3 3 0 1 0 0-6M17 15c2 0 4 2 4 5"},
    {"table", "M4 5h16v14H4zM4 10h16M4 15h16M10 5v14"},
    {"filter", "M4 5h16l-6 8v6l-4-2v-4z"},
    {"info", "M12 3a9 9 0 1 0 0 18 9 9 0 0 0 0-18M12 11v6M12 7.5v.5"},
    {"back", "M10 6 4 12l6 6M4 12h16"}
  };
  return icons;
}

inline std::vector<std::string> page_icon_names() {
  std::vector<std::string> names;
  for (const auto& [name, path] : page_icons()) names.push_back(name);
  return names;
}

} // namespace pluss::bi::editor
