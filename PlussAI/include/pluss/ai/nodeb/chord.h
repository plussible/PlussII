#pragma once

#include "pluss/ai/nodeb/embed.h"
#include "pluss/ai/nodeb/vectorize.h"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace pluss::ai::nodeb {

// A document collection with an incremental lexical search index. A Chord
// retains the Doc objects (including their annotations) and delegates NLP,
// feature extraction, and embedding to the existing NodeB engines.
class Chord {
public:
  struct SearchOptions {
    std::int64_t top = 10;
    double k1 = 1.2;
    double b = 0.75;
    double min_score = 0.0;
  };

  struct Hit {
    std::int64_t index = 0;
    double score = 0.0;
  };

  Chord() = default;
  explicit Chord(std::vector<Doc> docs);

  [[nodiscard]] static Chord from_texts(const std::vector<std::string>& texts,
                                        const Workflow& workflow);

  [[nodiscard]] std::int64_t size() const noexcept;
  [[nodiscard]] bool empty() const noexcept;
  // The && forms return by value, so that `chord.where_label(x).docs()` can be
  // looped over: a reference into a temporary Chord would dangle.
  [[nodiscard]] const Doc& at(std::int64_t index) const&;
  [[nodiscard]] Doc at(std::int64_t index) &&;
  [[nodiscard]] const std::vector<Doc>& docs() const& noexcept;
  [[nodiscard]] std::vector<Doc> docs() && noexcept;

  // Appending updates the inverted index for just the new document. Process
  // computes the replacement batch first, then rebuilds the index once.
  Chord& append(Doc doc);
  Chord& append(std::string_view text);
  Chord& process(const Workflow& workflow);
  void clear() noexcept;

  // BM25 search over the original document text. Ties keep corpus order.
  // Queries and indexed text use the same CodeN word splitting and ASCII
  // case folding as NodeB's existing lexical vectorizer.
  [[nodiscard]] std::vector<Hit> search(std::string_view query,
                                        SearchOptions options) const;
  [[nodiscard]] std::vector<Hit> search(std::string_view query) const {
    return search(query, SearchOptions{});
  }

  [[nodiscard]] Chord where_label(std::string_view label) const;
  [[nodiscard]] Chord where_entity(std::string_view label) const;
  [[nodiscard]] vectorize::CorpusStats describe(vectorize::DocMapOptions options = {}) const;
  [[nodiscard]] nodej::SparseTripletMatrix tfidf_sparse(
      nodej::LexiconMapOptions map_options = {},
      vectorize::DocMapOptions doc_options = {},
      const nodej::TfIdfMapOptions& tfidf_options = {}) const;
  [[nodiscard]] std::vector<std::vector<double>> embed(
      const embed::Embedder& model) const;

private:
  struct Posting {
    std::int32_t document = 0;
    std::int32_t frequency = 0;
  };
  struct Entry {  // one distinct word of one document
    std::int32_t term = 0;
    std::int32_t frequency = 0;
  };
  struct TermHash {
    using is_transparent = void;
    std::size_t operator()(std::string_view text) const noexcept { return std::hash<std::string_view>{}(text); }
  };

  std::vector<Doc> docs_{};
  std::unordered_map<std::string, std::int32_t, TermHash, std::equal_to<>> dictionary_{};
  std::vector<std::string> names_{};                // word of each term id
  std::vector<std::vector<Posting>> postings_{};    // by term id
  std::vector<std::vector<Entry>> doc_terms_{};     // by document: lets a filter reuse the index work
  std::vector<std::int64_t> lengths_{};
  std::int64_t total_terms_ = 0;

  std::int32_t term_id_(std::string_view word);
  void index_document_(std::int64_t index);
  void rebuild_index_();
  [[nodiscard]] Chord subset_(const std::vector<std::int64_t>& positions) const;
};

} // namespace pluss::ai::nodeb
