#pragma once

#include <string>
#include <string_view>

#include "CodeM/core/Errors.h"

namespace pluss::mic {

// Replaces every whole-word occurrence of `word` in `text` with `with`. A word is a run of letters, digits and underscores,
// so `Shelf::add` and `(Shelf)` match and `from_shelf` does not.
inline std::string replace_word(std::string text, std::string_view word, std::string_view with) {
  const auto is_word_char = [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; };
  std::string out;
  out.reserve(text.size());
  std::size_t i = 0;
  while (i < text.size()) {
    const bool here = text.compare(i, word.size(), word) == 0 && (i == 0 || !is_word_char(text[i - 1])) &&
                      (i + word.size() >= text.size() || !is_word_char(text[i + word.size()]));
    if (here) {
      out.append(with);
      i += word.size();
    } else {
      out.push_back(text[i++]);
    }
  }
  return out;
}

// Called from a catch block of a method of `owner` (Stream, Slot, ...). A method that hands its work to the table layer, or to
// the stream a slot wraps, raises errors in that layer's name ("Shelf::add(Shelf): ..."). The caller used `owner`'s method, so the
// error is raised again in `owner`'s name; an error that names neither layer is passed on unchanged.
[[noreturn]] inline void rethrow_as(const pluss::Error& error, std::string_view owner) {
  const std::string message = error.message();
  std::string renamed = replace_word(message, "Shelf", owner);
  if (owner != "Stream") renamed = replace_word(std::move(renamed), "Stream", owner);
  // A catalog or registry hands its rows to a DataFrame; the caller used the catalog's own method.
  if (owner == "Catalog" || owner == "Registry" || owner == "Archive" || owner == "Axel")
    renamed = replace_word(std::move(renamed), "DataFrame", owner);
  if (renamed == message) throw;
  PLUSS_FAIL(renamed);
}

}  // namespace pluss::mic
