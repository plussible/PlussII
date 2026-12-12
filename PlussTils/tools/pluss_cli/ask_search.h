#pragma once
#include "cmake_file_api.h"
#include <pluss/detail/inflate.h>

#include <algorithm>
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

  std::vector<const Page*> rank(std::string_view question, std::size_t limit,
                                std::string_view slug_prefix = {}) const {
    const auto query = query_words(question);
    if (query.empty()) return {};
    struct Score { double value{0}; int hits{0}; };
    std::unordered_map<std::uint32_t, Score> scores;
    scores.reserve(512);
    const std::string phrase = lower(question);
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
    std::string owner;
    for (const char* candidate : {"series", "dataframe", "catalog", "registry", "slot", "stream"})
      if (std::find(query.begin(), query.end(), candidate) != query.end()) { owner = candidate; break; }
    const auto owned = [&](std::string_view slug) {
      return !owner.empty() && (slug.find("/" + owner + "/") != std::string::npos ||
                                slug.find("/" + owner + "-") != std::string::npos);
    };
    for (const auto& term : query) {
      if (!runtime_postings_.empty()) {
        const auto found = runtime_postings_.find(term);
        if (found == runtime_postings_.end()) continue;
        const double rarity = std::log1p(double(pages_.size()) / (1 + found->second.size()));
        for (const auto& [id, frequency] : found->second) {
          auto& score = scores[id];
          score.value += std::min(12.0, 2.0 + rarity * std::log1p(double(frequency)));
          ++score.hits;
        }
        continue;
      }
      const auto found = postings_.find(term);
      if (found == postings_.end()) continue;
      BinaryReader reader(std::string_view(bytes_).substr(found->second.offset));
      const double rarity = std::log1p(double(pages_.size()) / (1 + found->second.count));
      for (std::uint32_t j = 0; j < found->second.count; ++j) {
        const auto id = reader.u32();
        const auto frequency = reader.u16();
        if (!id || !frequency || *id >= pages_.size()) break;
        auto& score = scores[*id];
        score.value += std::min(12.0, 2.0 + rarity * std::log1p(double(*frequency)));
        ++score.hits;
      }
    }
    // Titles and paths are short; checking them also catches exact methods that
    // fell outside a page's 160 most common body terms.
    for (std::uint32_t id = 0; id < pages_.size(); ++id) {
      const Page& page = pages_[id];
      auto& score = scores[id];
      for (const auto& term : query) {
        if (page.title_lower.find(term) != std::string::npos) score.value += 16;
        else if (page.slug_lower.find(term) != std::string::npos) score.value += 11;
      }
      if (page.title_lower == phrase || page.slug_lower == phrase) score.value += 100;
      if (!named_method.empty() && page.slug_lower.size() >= named_method.size() + 1 &&
          page.slug_lower.ends_with("/" + named_method)) score.value += 150;
      if (!command.empty() && page.slug_lower == "tils/api/cli-" + command) score.value += 200;
      if (owned(page.slug_lower)) score.value += 25;
      if (page.slug_lower.find("/api/") != std::string::npos) score.value += 1;
    }
    std::vector<std::uint32_t> candidates;
    candidates.reserve(scores.size());
    for (auto& [id, score] : scores) {
      const Page& page = pages_[id];
      if (!slug_prefix.empty() && !page.slug_lower.starts_with(slug_prefix)) continue;
      for (const auto& term : query) {
        if (page.title_lower.find(term) != std::string::npos || page.slug_lower.find(term) != std::string::npos)
          score.hits = std::max(score.hits, 1);
      }
      if (score.hits == 0) continue;
      if (score.hits == static_cast<int>(query.size())) score.value += 12;
      if (!command.empty() && page.slug_lower != "tils/api/cli-" + command &&
          page.slug_lower != "tils/manual/tils-cli" && !page.slug_lower.starts_with("tils/api/cli-")) continue;
      candidates.push_back(id);
    }
    std::sort(candidates.begin(), candidates.end(), [&](auto left, auto right) {
      const auto& a = scores[left], &b = scores[right];
      if (a.value != b.value) return a.value > b.value;
      if (a.hits != b.hits) return a.hits > b.hits;
      return pages_[left].slug < pages_[right].slug;
    });
    if (!owner.empty()) {
      std::vector<std::uint32_t> within_owner;
      for (auto id : candidates) if (owned(pages_[id].slug_lower)) within_owner.push_back(id);
      if (within_owner.size() >= limit) candidates = std::move(within_owner);
    }
    std::vector<const Page*> selected;
    std::unordered_set<std::uint32_t> seen;
    auto add = [&](std::uint32_t id) { if (selected.size() < limit && seen.insert(id).second) selected.push_back(&pages_[id]); };
    for (auto id : candidates) if (pages_[id].title_lower == phrase || pages_[id].slug_lower == phrase) { add(id); break; }
    for (const auto& word : query) {
      if (word == owner || word == command) continue;
      for (auto id : candidates) if (pages_[id].slug_lower.ends_with("/" + word)) { add(id); break; }
    }
    for (auto id : candidates) add(id);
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
      std::vector<int> previous(candidate.size() + 1), current(candidate.size() + 1);
      for (std::size_t j = 0; j <= candidate.size(); ++j) previous[j] = static_cast<int>(j);
      for (std::size_t i = 1; i <= method.size(); ++i) {
        current[0] = static_cast<int>(i);
        for (std::size_t j = 1; j <= candidate.size(); ++j)
          current[j] = std::min({current[j - 1] + 1, previous[j] + 1,
                                  previous[j - 1] + (method[i - 1] == candidate[j - 1] ? 0 : 1)});
        previous.swap(current);
      }
      const double fit = 1.0 - double(previous.back()) / std::max(method.size(), candidate.size());
      if (fit > similarity) { similarity = fit; best = &page; }
    }
    return best;
  }

 private:
  std::string bytes_;
  std::vector<Page> pages_;
  std::unordered_map<std::string, PostingList> postings_;
  std::unordered_map<std::string, std::vector<std::pair<std::uint32_t, std::uint16_t>>> runtime_postings_;
  std::unordered_map<std::string, std::size_t> by_slug_;
};

}  // namespace pluss_cli::ask
