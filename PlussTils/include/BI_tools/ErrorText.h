#pragma once

#include <pluss/error.h>

#include <exception>
#include <string>

namespace pluss::bi::editor {

// The words a person should read. A pluss::Error's what() is a full traceback, which is slow to build and
// belongs in a log, not in the browser. Every error the editor reports goes through here.
inline std::string error_text(const std::exception& error) {
  if (const auto* known = dynamic_cast<const pluss::Error*>(&error)) return known->message();
  return error.what();
}

} // namespace pluss::bi::editor
