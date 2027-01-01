#pragma once
#include <BI_tools/ChartFormat.h>
#include <set>
#include <string>
#include <vector>

// The style every box of a canvas page shares: a section, a card and a pocket each carry one set of these settings, declared once here.
// A box that sets nothing takes the text settings of the box around it (a pocket from its card, a card from its section), the way a
// page's text follows its outer elements; the box settings (margin, padding, border, background) belong to the one box.
namespace pluss::bi::editor::style {

using Settings = charts::Settings;

// The declared fields, shown by the editor as one Style panel for whichever box is in focus.
inline const std::vector<charts::Field>& fields() {
  static const std::vector<charts::Field> declared{
    {"margin", "Margin (per mille of the box around it)", "NumericStepper", "0", 0, 200},
    {"padding", "Padding (per mille of the box)", "NumericStepper", "0", 0, 200},
    {"border", "Border", "Dropdown", "none", 0, 0, {"none", "thin", "bold", "dashed"}},
    {"borderColour", "Border colour", "ColourPicker", "#c9d6e4", 0, 0, {}, "border"},
    {"background", "Background", "ColourPicker", ""},
    {"align", "Alignment", "Dropdown", "left", 0, 0, {"left", "centre", "right"}},
    {"ink", "Text colour", "ColourPicker", ""},
    {"font", "Font", "Dropdown", "default", 0, 0, {"default", "serif", "monospace", "rounded"}},
    {"size", "Text size (%)", "Slider", "100", charts::min_scale, charts::max_scale}
  };
  return declared;
}

// The settings a box passes down to what it holds.
inline const std::set<std::string>& inherited_keys() {
  static const std::set<std::string> keys{"align", "ink", "font", "size"};
  return keys;
}

// A box's own style from the editor, checked against the fields; a value equal to the field's initial one is not kept.
inline Settings validate(const Json& json) {
  if (json.kind != Json::Kind::Object) throw pluss::Error("Invalid style");
  Settings result;
  for (const auto& field : fields()) {
    const auto* node = json.get(field.key);
    if (!node) continue;
    charts::check_value(field, node->scalar);
    if (node->scalar != field.initial) result.emplace(field.key, node->scalar);
  }
  for (const auto& [key, value] : json.object) {
    (void)value;
    const bool known = std::any_of(fields().begin(), fields().end(), [&](const auto& field) { return field.key == key; });
    if (!known) throw pluss::Error("Unknown style setting " + key);
  }
  return result;
}

// What a box wears: its own settings over the text settings of the box around it.
inline Settings resolve(const Settings& outer, const Settings& own) {
  Settings merged;
  for (const auto& [key, value] : outer) if (inherited_keys().contains(key)) merged.emplace(key, value);
  for (const auto& [key, value] : own) merged.insert_or_assign(key, value);
  return merged;
}

}  // namespace pluss::bi::editor::style
