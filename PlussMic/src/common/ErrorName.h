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
  if (owner == "Catalog" || owner == "Registry" || owner == "Archive" || owner == "Axel" || owner == "Atlas")
    renamed = replace_word(std::move(renamed), "DataFrame", owner);
  // An archive hands each of its catalogs the work; the caller used the archive's own method.
  if (owner == "Archive") {
    for (const auto* accessor : {"CatalogTimelineAccessor", "CatalogTimeSeriesAccessor", "CatalogCastAccessor", "CatalogKeyAxisAccessor", "CatalogPlotAccessor"})
      renamed = replace_word(std::move(renamed), accessor, std::string("Archive") + (accessor + 7));
    renamed = replace_word(std::move(renamed), "Catalog", owner);
    renamed = replace_word(std::move(renamed), "Atlas", owner);
    // A time-series or time-feature call is made through the archive's accessors; the value types and frame accessors name themselves.
    const auto swap = [&](std::string_view from, std::string_view to) {
      for (std::size_t at = renamed.find(from); at != std::string::npos; at = renamed.find(from, at + to.size())) renamed.replace(at, from.size(), to);
    };
    swap("DataFrameTsAccessor::", "Archive::ts().");
    swap("DataFrameTimelineAccessor::", "Archive::tl().");
    swap("Use df.labels().set(\"date\") first", "Set a timeline as the labels first (label().set)");
    swap("tz_localize:", "Archive::tl().localize:");
    swap("Archive::moving:", "Archive::ts().rolling:");
    swap("subsp::stats::ts::fill_gaps:", "Archive::ts().fill_gaps:");
    swap("stream lengths differ; use inner/outer/left/right", "the keys have different record counts; pass a TabelizePolicy with align Inner, Outer, Left or Right");
    swap("Timeline::", "Archive::tl().");
    swap("TimeSeriesAccessor::", "Archive::ts().");
    swap("TimelineAccessor::", "Archive::tl().");
    if (renamed.rfind("Timeline: ", 0) == 0) renamed.replace(0, 10, "Archive::tl(): ");
  }
  // An axel hands each of its registries the work; the caller used the axel's own method.
  if (owner == "Axel") {
    for (const auto* accessor : {"RegistryTimelineAccessor", "RegistryCastAccessor", "RegistryFieldAxisAccessor", "RegistryNoteAccessor"})
      renamed = replace_word(std::move(renamed), accessor, std::string("Axel") + (accessor + 8));
    renamed = replace_word(std::move(renamed), "Registry", owner);
    renamed = replace_word(std::move(renamed), "Slot", owner);
    renamed = replace_word(std::move(renamed), "Catalog", owner);
    renamed = replace_word(std::move(renamed), "Atlas", owner);
    const auto swap_axel = [&](std::string_view from, std::string_view to) {
      for (std::size_t at = renamed.find(from); at != std::string::npos; at = renamed.find(from, at + to.size())) renamed.replace(at, from.size(), to);
    };
    swap_axel("DataFrameTimelineAccessor::", "Axel::tl().");
    swap_axel("tz_localize:", "Axel::tl().localize:");
    swap_axel("stream lengths differ; use inner/outer/left/right", "the tracks have different state counts; pass a TabelizePolicy with align Inner, Outer, Left or Right");
    swap_axel("Timeline::", "Axel::tl().");
    swap_axel("TimelineAccessor::", "Axel::tl().");
    if (renamed.rfind("Timeline: ", 0) == 0) renamed.replace(0, 10, "Axel::tl(): ");
  }
  // An atlas hands each of its frames the work; the caller used the atlas's own method.
  if (owner == "Atlas") {
    const auto swap_atlas = [&](std::string_view from, std::string_view to) {
      for (std::size_t at = renamed.find(from); at != std::string::npos; at = renamed.find(from, at + to.size())) renamed.replace(at, from.size(), to);
    };
    for (const auto* accessor : {"DataFrameTimelineAccessor", "DataFrameTsAccessor", "DataFrameLabelAccessor", "DataFramePlotAccessor"})
      renamed = replace_word(std::move(renamed), accessor, std::string("Atlas") + (accessor + 9));
    swap_atlas("tz_localize:", "Atlas::tl().localize:");
    swap_atlas("Atlas::moving:", "Atlas::ts().rolling:");
    swap_atlas("subsp::stats::ts::fill_gaps:", "Atlas::ts().fill_gaps:");
    swap_atlas("DataFrame::", "Atlas::");
    swap_atlas("DataFrame:", "Atlas:");
    swap_atlas("Shelf::", "Atlas::");
    swap_atlas("AtlasTsAccessor::", "Atlas::ts().");
    swap_atlas("Atlas::decay:", "Atlas::ts().ewm:");
    swap_atlas("df.features(", "atlas.features(");
    swap_atlas("Use df.labels().set(\"date\") first", "Set the case labels of each frame to a timeline first, with frame.label().set(\"date\")");
    swap_atlas("Timeline::", "Atlas::tl().");
    swap_atlas("TimeSeriesAccessor::", "Atlas::ts().");
    swap_atlas("TimelineAccessor::", "Atlas::tl().");
    if (renamed.rfind("Timeline: ", 0) == 0) renamed.replace(0, 10, "Atlas::tl(): ");
  }
  // A time-zone name that is not known is reported by the time-zone database with no owner at the front.
  if (renamed.rfind("Unknown timezone", 0) == 0) renamed = std::string(owner) + "::tl().tz: " + renamed;
  if (renamed == message) throw;
  PLUSS_FAIL(renamed);
}

// Called from a catch block of a Catalog (or other owner) call that reads or writes a file. The loader layer names itself in its
// errors ("loader::read_json_raw_batch: ...", "load_csv: ..."); the caller used `owner`::`method`, so the error is raised again
// under that name. A message that already begins with `owner::` is passed through rethrow_as.
[[noreturn]] inline void rethrow_io(const pluss::Error& error, std::string_view owner, std::string_view method) {
  const std::string message = error.message();
  const std::string own = std::string(owner) + "::";
  if (message.rfind(own, 0) == 0) rethrow_as(error, owner);
  const auto is_name = [](std::string_view token) {
    if (token.empty()) return false;
    for (const char c : token)
      if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == ':')) return false;
    return true;
  };
  std::size_t pos = 0;
  while (true) {
    const auto stop = message.find(": ", pos);
    if (stop == std::string::npos || !is_name(std::string_view(message).substr(pos, stop - pos))) break;
    pos = stop + 2;
  }
  PLUSS_FAIL(own + std::string(method) + ": " + message.substr(pos));
}

// Called from a catch block of `owner`'s call that hands its work to another call of the same owner: the error is raised again with
// that call's name (`inner`, such as "Catalog::join") replaced by the call that was made (`outer`, such as "Catalog::merge").
[[noreturn]] inline void rethrow_calling(const pluss::Error& error, std::string_view owner, std::string_view inner, std::string_view outer) {
  const std::string message = error.message();
  const std::string renamed = replace_word(message, inner, outer);
  if (renamed != message) PLUSS_FAIL(renamed);
  rethrow_as(error, owner);
}

// Called from a catch block of a Locus call that handed its work to the Nexus it is aligned into, to a Catalog, or to the SQL
// accessors: the error is raised again in the Locus family's words. The leading `Owner::call:` of the message is replaced by `outer`
// (the call the user made, such as "Locus::summary"), `Nexus...` becomes `Locus...`, and a feature of a table is a key of a catalog.
[[noreturn]] inline void rethrow_locus(const pluss::Error& error, std::string_view outer) {
  const std::string message = error.message();
  std::string out = message;
  const auto stop = out.find(": ");
  if (stop != std::string::npos) {
    const std::string lead = out.substr(0, stop);
    const auto sep = lead.find("::");
    const bool qualified = sep != std::string::npos && lead.find(' ') == std::string::npos;
    const std::string owner = qualified ? lead.substr(0, sep) : std::string();
    if (qualified && (owner.rfind("Nexus", 0) == 0 || owner == "Catalog" || owner == "Archive" || owner == "DataFrame" || lead == "Locus::nexus"))
      out = std::string(outer) + out.substr(stop);
  }
  for (const auto* name : {"NexusQueryPrepared", "NexusQuery", "NexusTraverse", "NexusPull", "Nexus"}) {
    const std::string from = name;
    out = replace_word(std::move(out), from, "Locus" + from.substr(5));
  }
  out = replace_word(std::move(out), "features", "keys");
  out = replace_word(std::move(out), "feature", "key");
  if (out == message) throw;
  PLUSS_FAIL(out);
}

// Runs work of a Locus call that goes through the Nexus or Catalog layers and raises its errors in the Locus family's words.
template <typename Fn>
auto for_locus(std::string_view outer, Fn&& fn) -> decltype(fn()) {
  try {
    return fn();
  } catch (const pluss::Error& e) {
    rethrow_locus(e, outer);
  }
}

// Called from a catch block of a Registry call that ran its work on a Catalog: the error is raised again in the registry's words
// (a field is a key, a state is a row or an entry, a Slot is a Stream).
[[noreturn]] inline void rethrow_for_registry(const pluss::Error& error) {
  const std::string message = error.message();
  std::string out = message;
  for (const auto& [from, to] : {std::pair<std::string_view, std::string_view>{"Catalog", "Registry"}, {"DataFrame", "Registry"}, {"Stream", "Slot"},
                                  {"catalogs", "registries"}, {"catalog", "registry"}, {"streams", "slots"}, {"stream", "slot"}, {"keys", "tracks"}, {"key", "track"}, {"columns", "tracks"}, {"column", "track"}, {"features", "tracks"}, {"feature", "track"},
                                  {"entries", "states"}, {"entry", "state"}, {"rows", "states"}, {"row", "state"}})
    out = replace_word(std::move(out), from, to);
  if (out == message) throw;
  PLUSS_FAIL(out);
}

// Runs work that goes through Catalog and raises its errors in the registry's words.
template <typename Fn>
auto for_registry(Fn&& fn) -> decltype(fn()) {
  try {
    return fn();
  } catch (const pluss::Error& e) {
    rethrow_for_registry(e);
  }
}

}  // namespace pluss::mic
