#pragma once
#include "ask_terms.h"
#include "cmake_file_api.h"
#include <pluss/detail/inflate.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pluss_cli::ask {
namespace fs = std::filesystem;

inline std::string lower(std::string_view value) {
  std::string out;
  out.reserve(value.size());
  for (unsigned char ch : value) out += static_cast<char>(std::tolower(ch));
  return out;
}

inline std::vector<std::string> words(std::string_view value) {
  std::vector<std::string> out;
  std::string word;
  for (unsigned char ch : value) {
    if (std::isalnum(ch) || ch == '_') word += static_cast<char>(std::tolower(ch));
    else if (!word.empty()) { if (word.size() >= 2 && std::isalpha(static_cast<unsigned char>(word[0]))) out.push_back(std::move(word)); word.clear(); }
  }
  if (word.size() >= 2 && std::isalpha(static_cast<unsigned char>(word[0]))) out.push_back(std::move(word));
  return out;
}

inline const std::unordered_set<std::string>& stop_words() {
  static const std::unordered_set<std::string> stop = {
      "a", "an", "and", "are", "as", "at", "be", "by", "can", "do", "does", "for", "from", "how", "in", "into", "is", "it", "of", "on", "or", "the", "to", "use", "using", "what", "when", "where", "which", "with", "work", "you", "your", "pluss", "plussii"};
  return stop;
}

inline std::vector<std::string> query_words(std::string_view value) {
  std::set<std::string> unique;
  for (auto& word : words(value)) if (!stop_words().count(word)) unique.insert(std::move(word));
  return {unique.begin(), unique.end()};
}

struct Page {
  std::string slug, source, title, facts, signatures;
  std::string title_lower, slug_lower;
};

class BinaryReader {
 public:
  explicit BinaryReader(std::string_view bytes) : bytes_(bytes) {}
  std::optional<std::uint16_t> u16() {
    if (position_ + 2 > bytes_.size()) return std::nullopt;
    const auto* p = reinterpret_cast<const unsigned char*>(bytes_.data() + position_);
    position_ += 2;
    return static_cast<std::uint16_t>(p[0] | p[1] << 8);
  }
  std::optional<std::uint32_t> u32() {
    if (position_ + 4 > bytes_.size()) return std::nullopt;
    const auto* p = reinterpret_cast<const unsigned char*>(bytes_.data() + position_);
    position_ += 4;
    return std::uint32_t(p[0]) | std::uint32_t(p[1]) << 8 | std::uint32_t(p[2]) << 16 | std::uint32_t(p[3]) << 24;
  }
  std::optional<std::string_view> bytes(std::size_t count) {
    if (count > bytes_.size() - position_) return std::nullopt;
    const auto result = bytes_.substr(position_, count);
    position_ += count;
    return result;
  }
  std::optional<std::string_view> field() {
    const auto length = u16();
    return length ? bytes(*length) : std::nullopt;
  }
  std::size_t position() const { return position_; }
  std::size_t size() const { return bytes_.size(); }
 private:
  std::string_view bytes_;
  std::size_t position_{0};
};

struct PostingList { std::size_t offset; std::uint32_t count; };

inline std::optional<std::string> bundled_page(const fs::path& prefix, std::string_view source) {
  std::ifstream input(prefix / "share/pluss/docs/docs.pack", std::ios::binary);
  if (!input) return std::nullopt;
  char magic[8]{};
  std::uint32_t count = 0;
  if (!input.read(magic, 8) || std::string_view(magic, 8) != "PLDOCPK1" ||
      !input.read(reinterpret_cast<char*>(&count), 4) || count > 100000) return std::nullopt;
  for (std::uint32_t i = 0; i < count; ++i) {
    std::uint16_t length = 0;
    std::uint64_t offset = 0;
    std::uint32_t packed = 0, size = 0;
    if (!input.read(reinterpret_cast<char*>(&length), 2) || length > 4096) return std::nullopt;
    std::string name(length, '\0');
    if (!input.read(name.data(), length) || !input.read(reinterpret_cast<char*>(&offset), 8) ||
        !input.read(reinterpret_cast<char*>(&packed), 4) || !input.read(reinterpret_cast<char*>(&size), 4)) return std::nullopt;
    if (name != source) continue;
    if (packed > 16'000'000 || size > 32'000'000) return std::nullopt;
    input.seekg(static_cast<std::streamoff>(offset));
    std::string compressed(packed, '\0');
    if (!input.read(compressed.data(), static_cast<std::streamsize>(packed))) return std::nullopt;
    try { return pluss::detail::Inflater(compressed, size).run(); }
    catch (const std::exception&) { return std::nullopt; }
  }
  return std::nullopt;
}

class SearchIndex {
 public:
  bool load(const fs::path& file) {
    corpus_.reset();
    std::ifstream input(file, std::ios::binary);
    if (!input) return false;
    bytes_.assign(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    if (bytes_.size() < 13 || std::string_view(bytes_).substr(0, 9) != "PLASKIDX1") return false;
    BinaryReader reader(bytes_);
    if (!reader.bytes(9)) return false;
    const auto count = reader.u32();
    if (!count || *count > 100000) return false;
    pages_.reserve(*count);
    for (std::uint32_t i = 0; i < *count; ++i) {
      const auto slug = reader.field(), source = reader.field(), title = reader.field();
      const auto fact_size = reader.u32();
      if (!slug || !source || !title || !fact_size || *fact_size > 8192) return false;
      const auto facts = reader.bytes(*fact_size);
      const auto signature_size = reader.u32();
      if (!facts || !signature_size || *signature_size > 65536) return false;
      const auto signatures = reader.bytes(*signature_size);
      if (!signatures) return false;
      Page page{std::string(*slug), std::string(*source), std::string(*title), std::string(*facts), std::string(*signatures)};
      page.title_lower = lower(page.title); page.slug_lower = lower(page.slug);
      by_slug_.emplace(page.slug, pages_.size());
      pages_.push_back(std::move(page));
    }
    const auto terms = reader.u32();
    if (!terms || *terms > 1000000) return false;
    postings_.reserve(*terms);
    for (std::uint32_t i = 0; i < *terms; ++i) {
      const auto term = reader.field();
      const auto amount = reader.u32();
      if (!term || !amount || *amount > pages_.size() || *amount > (reader.size() - reader.position()) / 6) return false;
      postings_.emplace(std::string(*term), PostingList{reader.position(), *amount});
      if (!reader.bytes(std::size_t(*amount) * 6)) return false;
    }
    return reader.position() == reader.size();
  }

  bool load_published(std::string_view manifest_text, std::string_view index_text) {
    const auto manifest = JsonReader(manifest_text).parse(), index = JsonReader(index_text).parse();
    if (!manifest || manifest->kind != Json::Kind::Array || !index) return false;
    const Json* entries = index->get("entries");
    if (!entries || entries->kind != Json::Kind::Array || entries->array.size() > 100000) return false;
    std::unordered_map<std::string, const Json*> metadata;
    for (const Json& item : manifest->array) {
      const Json* slug = item.get("slug");
      if (slug && slug->kind == Json::Kind::String) metadata.emplace(slug->text(), &item);
    }
    std::vector<Page> updated;
    std::unordered_map<std::string, std::vector<std::pair<std::uint32_t, std::uint16_t>>> lists;
    for (const Json& item : entries->array) {
      const Json* slug = item.get("slug"), *terms = item.get("terms");
      if (!slug || !terms || slug->kind != Json::Kind::String || terms->kind != Json::Kind::String) return false;
      const auto record = metadata.find(slug->text());
      if (record == metadata.end()) continue;
      const Json* source = record->second->get("source"), *title = record->second->get("title");
      if (!source || !title || source->kind != Json::Kind::String || title->kind != Json::Kind::String) return false;
      const Page* bundled = page(slug->text());
      Page row{slug->text(), source->text(), title->text(), bundled ? bundled->facts : "", bundled ? bundled->signatures : ""};
      row.title_lower = lower(row.title); row.slug_lower = lower(row.slug);
      const auto id = static_cast<std::uint32_t>(updated.size());
      updated.push_back(std::move(row));
      std::set<std::string> unique;
      for (const auto& term : words(terms->text())) if (unique.insert(term).second)
        lists[term].push_back({id, 1});
    }
    if (updated.empty()) return false;
    corpus_.reset();
    corpus_.reset();
    pages_ = std::move(updated);
    by_slug_.clear();
    for (std::size_t id = 0; id < pages_.size(); ++id) by_slug_.emplace(pages_[id].slug, id);
    runtime_postings_ = std::move(lists);
    return true;
  }

  bool load_manifest_only(std::string_view manifest_text) {
    const auto manifest = JsonReader(manifest_text).parse();
    if (!manifest || manifest->kind != Json::Kind::Array || manifest->array.size() > 100000) return false;
    std::vector<Page> updated;
    std::unordered_map<std::string, std::vector<std::pair<std::uint32_t, std::uint16_t>>> lists;
    for (const Json& item : manifest->array) {
      const Json* slug = item.get("slug"), *source = item.get("source"), *title = item.get("title");
      if (!slug || !source || !title || slug->kind != Json::Kind::String ||
          source->kind != Json::Kind::String || title->kind != Json::Kind::String) return false;
      const Page* bundled = page(slug->text());
      Page row{slug->text(), source->text(), title->text(), bundled ? bundled->facts : "", bundled ? bundled->signatures : ""};
      row.title_lower = lower(row.title); row.slug_lower = lower(row.slug);
      const auto id = static_cast<std::uint32_t>(updated.size());
      updated.push_back(std::move(row));
      if (!bundled) {
        std::set<std::string> unique;
        for (const auto& term : words(title->text() + " " + slug->text())) if (unique.insert(term).second)
          lists[term].push_back({id, 1});
      }
    }
    if (updated.empty()) return false;
    std::unordered_map<std::string, std::uint32_t> new_ids;
    for (std::uint32_t id = 0; id < updated.size(); ++id) new_ids.emplace(updated[id].slug, id);
    for (const auto& [term, posting] : postings_) {
      BinaryReader reader(std::string_view(bytes_).substr(posting.offset));
      for (std::uint32_t i = 0; i < posting.count; ++i) {
        const auto old_id = reader.u32();
        const auto frequency = reader.u16();
        if (!old_id || !frequency || *old_id >= pages_.size()) return false;
        const auto current = new_ids.find(pages_[*old_id].slug);
        if (current != new_ids.end()) lists[term].push_back({current->second, *frequency});
      }
    }
    corpus_.reset();
    pages_ = std::move(updated);
    by_slug_.clear();
    for (std::size_t id = 0; id < pages_.size(); ++id) by_slug_.emplace(pages_[id].slug, id);
    runtime_postings_ = std::move(lists);
    return true;
  }

  bool save_binary(const fs::path& file) const {
    if (runtime_postings_.empty() || pages_.size() > 100000) return false;
    std::string output = "PLASKIDX1";
    auto u16 = [&](std::uint16_t n) { output += static_cast<char>(n & 255); output += static_cast<char>((n >> 8) & 255); };
    auto u32 = [&](std::uint32_t n) { for (int shift = 0; shift < 32; shift += 8) output += static_cast<char>((n >> shift) & 255); };
    auto field = [&](const std::string& value) {
      if (value.size() > 65535) return false;
      u16(static_cast<std::uint16_t>(value.size())); output += value; return true;
    };
    u32(static_cast<std::uint32_t>(pages_.size()));
    for (const auto& page : pages_) {
      if (!field(page.slug) || !field(page.source) || !field(page.title) ||
          page.facts.size() > 8192 || page.signatures.size() > 65536) return false;
      u32(static_cast<std::uint32_t>(page.facts.size())); output += page.facts;
      u32(static_cast<std::uint32_t>(page.signatures.size())); output += page.signatures;
    }
    std::vector<std::string> terms;
    terms.reserve(runtime_postings_.size());
    for (const auto& [term, _] : runtime_postings_) terms.push_back(term);
    std::sort(terms.begin(), terms.end());
    u32(static_cast<std::uint32_t>(terms.size()));
    for (const auto& term : terms) {
      const auto& items = runtime_postings_.at(term);
      if (!field(term) || items.size() > pages_.size()) return false;
      u32(static_cast<std::uint32_t>(items.size()));
      for (const auto& [id, frequency] : items) { u32(id); u16(frequency); }
    }
    std::ofstream saved(file, std::ios::binary | std::ios::trunc);
    saved.write(output.data(), static_cast<std::streamsize>(output.size()));
    return bool(saved);
  }

  const Page* page(std::string_view slug) const {
    const auto found = by_slug_.find(std::string(slug));
    return found == by_slug_.end() ? nullptr : &pages_[found->second];
  }

  // Pages for a question, best first. The classic retrieval methods, in order: the question's words are stemmed,
  // spelling is corrected for words the documentation never uses, and other words for the same idea are added; each page
  // is scored field by field (BM25F: its name counts most, then where it lives, its summary, signatures and body), then
  // for how much of the question its name explains and how much of the question it covers at all.
  std::vector<const Page*> rank(std::string_view question, std::size_t limit,
                                std::string_view slug_prefix = {}) const {
    const Corpus& corpus = analysed();
    const std::string phrase = lower(question);

    // The question's words in order, with a qualified or joined name also taken apart.
    std::vector<std::string> asked;
    for (const auto& word : words(phrase)) {
      for (const auto& part : identifier_parts(word, corpus.known_word())) {
        if (part.size() >= 2 && !filler(part)) asked.push_back(stem(part));
      }
    }
    if (asked.empty()) return {};

    struct Concept { std::vector<std::pair<std::string, double>> terms; double idf{0}; };
    std::vector<Concept> concepts;
    std::unordered_set<std::string> seen_words;
    const auto in_docs = [&](const std::string& term) { return corpus.variants.count(term) != 0; };
    for (const auto& word : asked) {
      if (!seen_words.insert(word).second) continue;
      Concept entry;
      std::string own = word;
      if (!in_docs(own) && !synonyms().count(own)) own = corpus.corrected(own);
      entry.terms.emplace_back(own, 1.0);
      if (const auto found = synonyms().find(own); found != synonyms().end()) {
        for (const auto& other : found->second) entry.terms.emplace_back(other, 0.8);
      }
      concepts.push_back(std::move(entry));
    }
    // Initials: "generalised linear model" also looks for "glm" for each of its words.
    {
      const auto spoken = words(phrase);
      for (std::size_t size = 3; size <= 4; ++size) {
        for (std::size_t i = 0; i + size <= spoken.size(); ++i) {
          std::string initials;
          bool real = true;
          for (std::size_t j = i; j < i + size; ++j) { initials += spoken[j][0]; real = real && !filler(spoken[j]); }
          if (!real || !corpus.raw.count(initials) || filler(initials)) continue;
          for (std::size_t j = i; j < i + size; ++j) {
            const std::string member = stem(spoken[j]);
            for (auto& entry : concepts)
              if (entry.terms.front().first == member) entry.terms.emplace_back(initials, 0.9);
          }
        }
      }
    }
    {
      const auto spoken = words(phrase);
      for (std::size_t i = 0; i + 1 < spoken.size(); ++i) {
        if (filler(spoken[i]) || filler(spoken[i + 1])) continue;
        const std::string joined = stem(spoken[i] + spoken[i + 1]);
        if (!corpus.variants.count(joined)) continue;
        for (auto& entry : concepts) {
          const std::string& own = entry.terms.front().first;
          if (own == stem(spoken[i]) || own == stem(spoken[i + 1])) entry.terms.emplace_back(joined, 0.9);
        }
      }
    }
    std::vector<std::string> wanted;
    for (const auto& entry : concepts)
      for (const auto& term : entry.terms) wanted.push_back(term.first);
    const auto found_in = gather(wanted);

    // How rare a word is, from the pages that hold it in any field.
    const double total = static_cast<double>(pages_.size());
    const auto pages_with = [&](const std::string& term) {
      std::unordered_set<std::uint32_t> ids;
      for (const auto& field : found_in.at(term))
        for (const auto& entry : field) ids.insert(entry.first);
      return static_cast<double>(ids.size());
    };
    for (auto& entry : concepts) {
      double df = pages_with(entry.terms.front().first);
      for (std::size_t i = 1; i < entry.terms.size() && df == 0; ++i) df = pages_with(entry.terms[i].first);
      entry.idf = std::min(7.0, std::log(1.0 + (total - df + 0.5) / (df + 0.5)));
    }

    const auto named_at = phrase.rfind("::");
    std::string named_method;
    if (named_at != std::string::npos) {
      auto end = phrase.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_", named_at + 2);
      named_method = phrase.substr(named_at + 2, end == std::string::npos ? end : end - named_at - 2);
    }
    const auto command_at = phrase.find("pluss ");
    std::string command;
    if (command_at != std::string::npos) {
      const auto start = command_at + 6, end = phrase.find_first_not_of("abcdefghijklmnopqrstuvwxyz-", start);
      command = phrase.substr(start, end == std::string::npos ? end : end - start);
    }

    // The type the question is about. "time series" names data, not the Series type, when another type is named.
    std::string owner, area;
    {
      static const std::unordered_set<std::string> types = {"series", "note", "timeline", "duration", "shelf", "dataframe",
          "atlas", "stream", "catalog", "archive", "slot", "registry", "axel", "studio", "pane", "trace", "flash"};
      const auto spoken = words(phrase);
      for (std::size_t i = 0; i < spoken.size(); ++i) {
        std::string name = spoken[i];
        if (!types.count(name) && name.size() > 1 && name.back() == 's') name.pop_back();
        if (!types.count(name)) continue;
        const bool data_kind = name == "series" && i > 0 && spoken[i - 1] == "time";
        if (owner.empty() || (owner == "series" && name != "series")) {
          owner = data_kind ? owner : name;
          area = !data_kind && i > 0 && spoken[i - 1] == "bi" ? "bi" : "";
        }
      }
    }
    const auto owned = [&](std::string_view slug) {
      if (owner.empty()) return false;
      if (!area.empty()) return slug.find("/" + area + "-" + owner) != std::string_view::npos;
      for (const char* after : {"/", "-", "_"})
        if (slug.find("/" + owner + after) != std::string_view::npos) return true;
      return slug.ends_with("/" + owner);
    };

    // BM25F: how often a term is in each field, each field weighted and measured against that field's usual length.
    std::vector<double> scores(pages_.size(), 0.0), covered(pages_.size(), 0.0);
    double asked_weight = 0.0;
    for (const auto& entry : concepts) asked_weight += entry.idf;
    for (const auto& entry : concepts) {
      std::unordered_map<std::uint32_t, double> best;  // over the word and its synonyms
      for (const auto& [term, weight] : entry.terms) {
        std::unordered_map<std::uint32_t, double> frequency;
        for (std::size_t field = 0; field < kFields; ++field) {
          for (const auto& [id, count] : found_in.at(term)[field]) {
            const double length = corpus.lengths[field][id] / std::max(1.0, corpus.average[field]);
            frequency[id] += kWeight[field] * count / (1.0 - kLength[field] + kLength[field] * length);
          }
        }
        for (const auto& [id, amount] : frequency) {
          const double value = weight * entry.idf * amount / (kSaturation + amount);
          auto& kept = best[id];
          kept = std::max(kept, value);
        }
      }
      for (const auto& [id, value] : best) {
        scores[id] += 2.0 * value;
        covered[id] += entry.idf / std::max(1e-9, asked_weight);
      }
    }

    const bool wants_guide = phrase.find("guide") != std::string::npos || phrase.find("tutorial") != std::string::npos ||
                             phrase.find("manual") != std::string::npos;
    // "which values are missing" asks for a test (isnull); "as JSON", "to a list" ask for a conversion (to_json).
    const bool asks_which = phrase.starts_with("which ") || phrase.find(" which ") != std::string::npos ||
                            phrase.starts_with("check ") || phrase.find("whether ") != std::string::npos;
    std::vector<std::string> targets;
    {
      const auto spoken = words(phrase);
      for (std::size_t i = 0; i + 1 < spoken.size(); ++i) {
        if (spoken[i] != "as" && spoken[i] != "to") continue;
        std::size_t next = i + 1;  // past "a", "an", "the"
        while (next + 1 < spoken.size() && (spoken[next] == "an" || spoken[next] == "the")) ++next;
        targets.push_back("to_" + spoken[next]);
      }
    }
    bool asks_top = false;
    {
      std::vector<std::string> spoken;  // every word, single letters and numbers included
      std::string word;
      for (const char ch : phrase + " ") {
        if (std::isalnum(static_cast<unsigned char>(ch))) word += ch;
        else if (!word.empty()) { spoken.push_back(std::move(word)); word.clear(); }
      }
      const auto amount = [](const std::string& text) {
        return text == "k" || text == "n" || std::all_of(text.begin(), text.end(), [](unsigned char c) { return std::isdigit(c) != 0; });
      };
      for (std::size_t i = 0; i + 1 < spoken.size(); ++i) {
        const bool extreme = spoken[i + 1] == "largest" || spoken[i + 1] == "smallest" || spoken[i + 1] == "biggest" ||
                             spoken[i + 1] == "highest" || spoken[i + 1] == "lowest";
        if ((extreme && amount(spoken[i])) || (spoken[i] == "top" && amount(spoken[i + 1]))) asks_top = true;
      }
    }
    std::vector<std::string> idioms;  // operations the question names by an everyday phrase
    {
      std::vector<std::string> spoken;
      std::string word;
      for (const char ch : phrase + " ") {
        if (std::isalnum(static_cast<unsigned char>(ch))) word += ch;
        else if (!word.empty()) { spoken.push_back(std::move(word)); word.clear(); }
      }
      for (const auto& idiom : kIdioms)
        if (says(spoken, idiom.said)) idioms.emplace_back(idiom.means);
    }
    std::vector<std::uint32_t> candidates;
    candidates.reserve(512);
    for (std::uint32_t id = 0; id < pages_.size(); ++id) {
      const Page& page = pages_[id];
      const bool exact = page.title_lower == phrase || page.slug_lower == phrase;
      const bool named = !named_method.empty() && page.slug_lower.ends_with("/" + named_method);
      const bool commanded = !command.empty() && page.slug_lower == "tils/api/cli-" + command;
      const auto last = std::string_view(page.slug_lower).substr(page.slug_lower.rfind('/') + 1);
      const bool meant = std::find(idioms.begin(), idioms.end(), last) != idioms.end();
      if (covered[id] == 0.0 && !exact && !named && !commanded && !meant) continue;
      if (!slug_prefix.empty() && !page.slug_lower.starts_with(slug_prefix)) continue;
      if (!command.empty() && !commanded && page.slug_lower != "tils/manual/tils-cli" &&
          !page.slug_lower.starts_with("tils/api/cli-")) continue;

      // How much of the question the name (with where it lives) explains, and how much of the name the question asks for.
      double explained = 0.0, direct = 0.0;
      std::unordered_set<std::string> used;
      for (const auto& entry : concepts) {
        double found = 0.0;
        for (const auto& [term, weight] : entry.terms) {
          if (found_in.at(term)[0].count(id)) { found = std::max(found, weight); used.insert(term); direct = std::max(direct, weight); }
          else if (found_in.at(term)[1].count(id)) found = std::max(found, 0.6 * weight);
        }
        if (!owner.empty() && entry.terms.front().first == stem(owner) && owned(page.slug_lower)) found = 1.0;
        explained += found * entry.idf;
      }
      double value = scores[id];
      if (direct > 0.0 && !corpus.name_terms[id].empty()) {
        const double precision = std::min(1.0, double(used.size()) / double(corpus.name_words[id]));
        value += 14.0 * (explained / std::max(1e-9, asked_weight)) * precision;
      }
      value *= 0.35 + 0.65 * std::min(1.0, covered[id]);
      if (asks_which && direct > 0.0 && last.starts_with("is")) value += 5.0;
      if (std::find(targets.begin(), targets.end(), last) != targets.end()) value += 5.0;
      if (asks_top && (last == "topk" || last == "top")) value += 8.0;
      if (meant) value += 12.0;
      // A type's own method comes before the same answer on one of its sub-objects.
      if (!owner.empty() && (page.slug_lower.find("/api/" + owner + "/") != std::string::npos ||
                             page.slug_lower.find("/api/" + owner + "_factory/") != std::string::npos)) value += 1.0;
      if (owned(page.slug_lower)) value += 6.0;
      if (page.slug_lower.find("/manual/") != std::string::npos && !wants_guide) value *= 0.85;
      if (page.slug_lower.ends_with("/introduction")) value -= 1.0;
      if (exact) value += 100;
      if (named) value += 150;
      if (commanded) value += 200;
      scores[id] = value;
      candidates.push_back(id);
    }
    const auto better = [&](std::uint32_t left, std::uint32_t right) {
      if (scores[left] != scores[right]) return scores[left] > scores[right];
      if (pages_[left].slug.size() != pages_[right].slug.size()) return pages_[left].slug.size() < pages_[right].slug.size();
      return pages_[left].slug < pages_[right].slug;
    };
    std::sort(candidates.begin(), candidates.end(), better);

    // Phrases: among the leaders, words asked next to each other that also stand next to each other in the summary.
    const std::size_t leaders = std::min<std::size_t>(candidates.size(), 100);
    for (std::size_t i = 0; i < leaders; ++i) {
      const std::uint32_t id = candidates[i];
      std::vector<std::string> summary;
      for (const auto& word : words(pages_[id].facts))
        if (!filler(word)) summary.push_back(stem(word));
      double together = 0;
      for (std::size_t j = 0; j + 1 < asked.size(); ++j) {
        for (std::size_t k = 0; k + 1 < summary.size(); ++k) {
          if (summary[k] == asked[j] && summary[k + 1] == asked[j + 1]) { together += 1; break; }
        }
      }
      scores[id] += std::min(3.0, 1.5 * together);
    }
    std::sort(candidates.begin(), candidates.begin() + static_cast<std::ptrdiff_t>(leaders), better);
    // A named type keeps the answer to its own pages when it has enough of them.
    if (!owner.empty()) {
      std::vector<std::uint32_t> within;
      for (auto id : candidates) if (owned(pages_[id].slug_lower)) within.push_back(id);
      if (within.size() >= limit) candidates = std::move(within);
    }

    std::vector<const Page*> selected;
    for (auto id : candidates) {
      if (selected.size() >= limit) break;
      selected.push_back(&pages_[id]);
    }
    return selected;
  }

  const Page* suggest(std::string_view question) const {
    const std::string text = lower(question);
    const auto separator = text.rfind("::");
    if (separator == std::string::npos || separator == 0) return nullptr;
    const auto owner_begin = text.find_last_not_of("abcdefghijklmnopqrstuvwxyz0123456789_", separator - 1);
    const std::string owner = text.substr(owner_begin == std::string::npos ? 0 : owner_begin + 1,
                                          separator - (owner_begin == std::string::npos ? 0 : owner_begin + 1));
    const auto end = text.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_", separator + 2);
    const std::string method = text.substr(separator + 2, end == std::string::npos ? end : end - separator - 2);
    if (owner.empty() || method.size() < 3) return nullptr;
    const Page* best = nullptr;
    double similarity = 0.68;
    for (const auto& page : pages_) {
      if (page.slug_lower.find("/" + owner + "/") == std::string::npos &&
          page.slug_lower.find("/" + owner + "-") == std::string::npos) continue;
      const auto slash = page.slug_lower.rfind('/');
      const std::string candidate = page.slug_lower.substr(slash + 1);
      if (candidate == method) return nullptr;
      if (candidate.size() > 64) continue;
      const int limit = static_cast<int>(std::max(method.size(), candidate.size()));
      const double fit = 1.0 - double(edit_distance(method, candidate, limit)) / limit;
      if (fit > similarity) { similarity = fit; best = &page; }
    }
    return best;
  }

 private:
  static constexpr std::size_t kFields = 5;  // name, place, signatures, summary, body
  static constexpr double kWeight[kFields] = {6.0, 2.0, 1.0, 2.0, 1.0};
  static constexpr double kLength[kFields] = {0.3, 0.3, 0.6, 0.6, 0.75};
  static constexpr double kSaturation = 1.2;
  using Postings = std::unordered_map<std::string, std::vector<std::pair<std::uint32_t, double>>>;

  struct Corpus {
    using List = std::vector<std::pair<std::uint32_t, double>>;
    std::vector<double> lengths[kFields];
    double average[kFields]{};
    std::vector<std::vector<std::string>> name_terms, place_terms;  // stems of each page's name, and of where it lives
    std::vector<std::size_t> name_words;                              // how many words the name is made of
    std::vector<std::string> signatures, summaries;                  // lower case, joined names taken apart later
    std::unordered_set<std::string> raw;                              // whole words the body text uses
    std::unordered_map<std::string, std::vector<std::string>> variants;  // stem -> the body words it stands for

    struct Known {
      const std::unordered_set<std::string>* raw;
      bool operator()(const std::string& word) const { return raw->count(word) != 0; }
    };
    Known known_word() const { return {&raw}; }

    // The documentation's closest word to one it never uses; the word itself when nothing is close.
    std::string corrected(const std::string& word) const {
      if (word.size() < 4) return word;
      const int limit = word.size() >= 8 ? 2 : 1;
      std::string best = word;
      int distance = limit + 1;
      for (const auto& [term, forms] : variants) {
        const int found = edit_distance(word, term, limit);
        if (found < distance || (found == distance && term < best)) { best = term; distance = found; }
      }
      return distance <= limit ? best : word;
    }
  };

  // Every identifier in a text, taken apart and stemmed; a joined name is also kept whole.
  static std::vector<std::string> terms_of(std::string_view text, const Corpus& corpus) {
    std::vector<std::string> out;
    std::string word;
    const auto flush = [&] {
      if (word.empty()) return;
      const auto parts = identifier_parts(word, corpus.known_word());
      for (const auto& part : parts)
        if (part.size() >= 2 && !filler(part)) out.push_back(stem(part));
      if (parts.size() > 1) out.push_back(stem(lower(word)));
      word.clear();
    };
    for (unsigned char ch : text) {
      if (std::isalnum(ch) || ch == '_') word += static_cast<char>(ch);
      else flush();
    }
    flush();
    return out;
  }

  const Corpus& analysed() const {
    if (corpus_) return *corpus_;
    corpus_.emplace();
    Corpus& corpus = *corpus_;
    const auto count = pages_.size();
    for (auto& lengths : corpus.lengths) lengths.assign(count, 0.0);
    corpus.name_terms.resize(count);
    corpus.name_words.resize(count, 1);
    corpus.place_terms.resize(count);
    corpus.signatures.resize(count);
    corpus.summaries.resize(count);
    const auto add_word = [&](const std::string& term) {
      if (corpus.raw.insert(term).second && !filler(term)) corpus.variants[stem(term)].push_back(term);
    };
    if (!runtime_postings_.empty()) {
      for (const auto& [term, list] : runtime_postings_) {
        add_word(term);
        for (const auto& [id, times] : list) corpus.lengths[4][id] += times;
      }
    } else {
      for (const auto& [term, posting] : postings_) {
        add_word(term);
        BinaryReader reader(std::string_view(bytes_).substr(posting.offset));
        for (std::uint32_t i = 0; i < posting.count; ++i) {
          const auto id = reader.u32();
          const auto times = reader.u16();
          if (!id || !times || *id >= count) break;
          corpus.lengths[4][*id] += *times;
        }
      }
    }
    for (std::uint32_t id = 0; id < count; ++id) {
      const Page& page = pages_[id];
      const auto slash = page.slug.rfind('/');
      std::string name = slash == std::string::npos ? page.slug : page.slug.substr(slash + 1);
      std::string place = slash == std::string::npos ? std::string() : page.slug.substr(0, slash);
      for (const std::string_view area : {"core-", "bi-", "parallel-", "cli-"}) {
        if (name.size() > area.size() && name.starts_with(area)) {
          place += "/" + name.substr(0, area.size() - 1);
          name.erase(0, area.size());
          break;
        }
      }
      for (const auto& part : identifier_parts(name, corpus.known_word()))
        if (part.size() >= 2 && !filler(part)) corpus.name_terms[id].push_back(stem(part));
      // A method's page is often titled "Series::cumsum"; a guide's title is words.
      const auto qualifier = page.title.rfind("::");
      const auto title = terms_of(qualifier == std::string::npos ? page.title : page.title.substr(qualifier + 2), corpus);
      corpus.name_words[id] = std::max<std::size_t>(1, std::unordered_set<std::string>(corpus.name_terms[id].begin(), corpus.name_terms[id].end()).size());
      corpus.place_terms[id] = terms_of(place + " " + (qualifier == std::string::npos ? std::string() : page.title.substr(0, qualifier)), corpus);
      corpus.lengths[0][id] = static_cast<double>(corpus.name_terms[id].size() + title.size());
      corpus.lengths[1][id] = static_cast<double>(corpus.place_terms[id].size());
      corpus.name_terms[id].insert(corpus.name_terms[id].end(), title.begin(), title.end());
      corpus.signatures[id] = lower(page.signatures);
      corpus.summaries[id] = lower(page.facts);
      corpus.lengths[2][id] = static_cast<double>(page.signatures.size()) / 8.0;  // about eight bytes a word
      corpus.lengths[3][id] = static_cast<double>(page.facts.size()) / 8.0;
    }
    for (std::size_t field = 0; field < kFields; ++field) {
      double sum = 0;
      for (const double length : corpus.lengths[field]) sum += length;
      corpus.average[field] = count ? sum / static_cast<double>(count) : 0.0;
    }
    return corpus;
  }

  // For each term asked about: how often it stands in each field of each page.
  std::unordered_map<std::string, std::array<std::unordered_map<std::uint32_t, double>, kFields>> gather(
      const std::vector<std::string>& terms) const {
    const Corpus& corpus = analysed();
    std::unordered_map<std::string, std::array<std::unordered_map<std::uint32_t, double>, kFields>> out;
    for (const auto& term : terms) out[term];
    for (auto& [term, fields] : out) {
      const auto found = corpus.variants.find(term);
      if (found == corpus.variants.end()) continue;
      for (const auto& word : found->second) {
        if (!runtime_postings_.empty()) {
          if (const auto list = runtime_postings_.find(word); list != runtime_postings_.end())
            for (const auto& [id, times] : list->second) fields[4][id] += times;
        } else if (const auto posting = postings_.find(word); posting != postings_.end()) {
          BinaryReader reader(std::string_view(bytes_).substr(posting->second.offset));
          for (std::uint32_t i = 0; i < posting->second.count; ++i) {
            const auto id = reader.u32();
            const auto times = reader.u16();
            if (!id || !times || *id >= pages_.size()) break;
            fields[4][*id] += *times;
          }
        }
      }
    }
    // Signatures and summaries are only taken apart where a term can occur at all.
    std::vector<std::string> probes;
    for (const auto& entry : out) {
      std::string probe = entry.first;
      if (probe.size() > 3 && probe.back() == 'y') probe.pop_back();  // "entry" also stands in "entries"
      probes.push_back(std::move(probe));
    }
    const auto may_hold = [&](const std::string& text) {
      return std::any_of(probes.begin(), probes.end(), [&](const std::string& probe) { return text.find(probe) != std::string::npos; });
    };
    const auto count_in = [&](std::size_t field, std::uint32_t id, const std::vector<std::string>& words_there) {
      for (const auto& word : words_there)
        if (const auto found = out.find(word); found != out.end()) found->second[field][id] += 1;
    };
    for (std::uint32_t id = 0; id < pages_.size(); ++id) {
      count_in(0, id, corpus.name_terms[id]);
      count_in(1, id, corpus.place_terms[id]);
      if (may_hold(corpus.signatures[id])) count_in(2, id, terms_of(pages_[id].signatures, corpus));
      if (may_hold(corpus.summaries[id])) count_in(3, id, terms_of(pages_[id].facts, corpus));
    }
    return out;
  }

  mutable std::optional<Corpus> corpus_;
  std::string bytes_;
  std::vector<Page> pages_;
  std::unordered_map<std::string, PostingList> postings_;
  std::unordered_map<std::string, std::vector<std::pair<std::uint32_t, std::uint16_t>>> runtime_postings_;
  std::unordered_map<std::string, std::size_t> by_slug_;
};

}  // namespace pluss_cli::ask
