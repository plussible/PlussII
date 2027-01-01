#pragma once
#include <BI_tools/Canvas.h>
#include <BI_tools/Style.h>
#include <string>

// A section of a canvas page: a plain block of the stage that holds cards. Sections never overlap and none holds another. A section has a
// name, a box on the stage in thousandths, and its own style; its cards take the section's text settings unless they set their own.
namespace pluss::bi::editor::section {

struct Section {
  std::string name;
  canvas::Rect box{};
  style::Settings style{};
};

}  // namespace pluss::bi::editor::section
