// A browser has no stack to read, so the traceback of an error carries only the place it was raised. This replaces
// CodeM/core/StackTrace.cpp in the WebAssembly plot engine.
#include "CodeM/core/StackTrace.h"

namespace pluss::codem {
thread_local std::vector<Frame> StackTrace::frames_;
void StackTrace::push(const std::source_location& place) { frames_.push_back({place.function_name(), place.file_name(), place.line()}); }
void StackTrace::pop() { if (!frames_.empty()) frames_.pop_back(); }
std::string StackTrace::format(std::size_t) { return {}; }
std::string StackTrace::format_native(std::size_t) { return {}; }
std::string StackTrace::format_traceback(const void* const*, std::size_t, const char* file, std::uint32_t line, const char* function, const char*) {
  return std::string("  ") + (file ? file : "") + ":" + std::to_string(line) + " in " + (function ? function : "");
}
std::size_t StackTrace::capture_addresses(void**, std::size_t) { return 0; }
}  // namespace pluss::codem
