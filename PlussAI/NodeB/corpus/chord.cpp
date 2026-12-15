#include "pluss/ai/nodeb/chord.h"

#include "CodeN/native/cpu/TextKernels.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace pluss::ai::nodeb {
namespace {

std::vector<std::string> terms(std::string_view text) {
  const std::string lower = ::pluss::coden::native::cpu::lower_ascii(text);
  const auto spans = ::pluss::coden::native::cpu::split_word_spans(lower);
  std::vector<std::string> out;
  out.reserve(spans.size());
  for (const auto& [start, length] : spans) out.emplace_back(lower.substr(start, length));
  return out;
}

void validate_search_options(const Chord::SearchOptions& options) {
  if (options.top < 0 || !std::isfinite(options.k1) || options.k1 <= 0.0 ||
      !std::isfinite(options.b) || options.b < 0.0 || options.b > 1.0 ||
      !std::isfinite(options.min_score) || options.min_score < 0.0) {
    detail::fail("Chord::search: top must be nonnegative, k1 positive, b in [0, 1], and min_score nonnegative; all scores must be finite.");
  }
}

} // namespace

Chord::Chord(std::vector<Doc> docs) : docs_(std::move(docs)) {
  rebuild_index_();
}

Chord Chord::from_texts(const std::vector<std::string>& texts,
                        const Workflow& workflow) {
  PLUSS_CALL_GUARD();
  return Chord(workflow.infer(texts));
}

std::int64_t Chord::size() const noexcept {
  return static_cast<std::int64_t>(docs_.size());
}

bool Chord::empty() const noexcept {
  return docs_.empty();
}

const Doc& Chord::at(std::int64_t index) const& {
  PLUSS_CALL_GUARD();
  if (index < 0 || index >= size()) detail::fail("Chord::at: document index is out of range.");
  return docs_[static_cast<std::size_t>(index)];
}

Doc Chord::at(std::int64_t index) && {
  PLUSS_CALL_GUARD();
  // A copy: the index still holds this document's words.
  return std::as_const(*this).at(index);
}

const std::vector<Doc>& Chord::docs() const& noexcept {
  return docs_;
}

std::vector<Doc> Chord::docs() && noexcept {
  std::vector<Doc> out = std::move(docs_);
  clear();
  return out;
}

Chord& Chord::append(Doc doc) {
  PLUSS_CALL_GUARD();
  docs_.push_back(std::move(doc));
  index_document_(size() - 1);
  return *this;
}

Chord& Chord::append(std::string_view text) {
  PLUSS_CALL_GUARD();
  Doc doc;
  doc.text.assign(text);
  return append(std::move(doc));
}

Chord& Chord::process(const Workflow& workflow) {
  PLUSS_CALL_GUARD();
  std::vector<std::string> texts;
  texts.reserve(docs_.size());
  for (const auto& doc : docs_) texts.push_back(doc.text);
  Chord processed(workflow.infer(texts));
  *this = std::move(processed);
  return *this;
}

void Chord::clear() noexcept {
  docs_.clear();
  postings_.clear();
  lengths_.clear();
  total_terms_ = 0;
}

void Chord::index_document_(std::int64_t index) {
  const auto tokens = terms(docs_[static_cast<std::size_t>(index)].text);
  const auto length = static_cast<std::int64_t>(tokens.size());
  std::unordered_map<std::string, std::int64_t> frequencies;
  frequencies.reserve(tokens.size());
  for (const auto& token : tokens) ++frequencies[token];
  for (auto& [term, frequency] : frequencies) {
    postings_[term].push_back(Posting{index, frequency});
  }
  lengths_.push_back(length);
  total_terms_ += length;
}

void Chord::rebuild_index_() {
  postings_.clear();
  lengths_.clear();
  lengths_.reserve(docs_.size());
  total_terms_ = 0;
  for (std::int64_t i = 0; i < size(); ++i) index_document_(i);
}

std::vector<Chord::Hit> Chord::search(std::string_view query,
                                      SearchOptions options) const {
  PLUSS_CALL_GUARD();
  validate_search_options(options);
  if (options.top == 0 || docs_.empty()) return {};

  const auto query_terms = terms(query);
  std::unordered_set<std::string> seen;
  seen.reserve(query_terms.size());
  std::unordered_map<std::int64_t, double> scores;
  const double n = static_cast<double>(size());
  const double average_length = n == 0.0 ? 0.0 : static_cast<double>(total_terms_) / n;

  for (const auto& term : query_terms) {
    if (!seen.insert(term).second) continue;
    const auto found = postings_.find(term);
    if (found == postings_.end()) continue;
    const auto& posting = found->second;
    const double df = static_cast<double>(posting.size());
    const double idf = std::log1p((n - df + 0.5) / (df + 0.5));
    for (const auto& item : posting) {
      const double length = static_cast<double>(lengths_[static_cast<std::size_t>(item.document)]);
      const double normalized_length = average_length > 0.0 ? length / average_length : 0.0;
      const double tf = static_cast<double>(item.frequency);
      const double denominator = tf + options.k1 * (1.0 - options.b + options.b * normalized_length);
      scores[item.document] += idf * tf * (options.k1 + 1.0) / denominator;
    }
  }

  std::vector<Hit> hits;
  hits.reserve(scores.size());
  for (const auto& [index, score] : scores) {
    if (score > options.min_score) hits.push_back(Hit{index, score});
  }
  const auto better = [](const Hit& lhs, const Hit& rhs) {
    if (lhs.score != rhs.score) return lhs.score > rhs.score;
    return lhs.index < rhs.index;
  };
  const auto keep = static_cast<std::size_t>(std::min<std::int64_t>(options.top, static_cast<std::int64_t>(hits.size())));
  std::partial_sort(hits.begin(), hits.begin() + keep, hits.end(), better);
  hits.resize(keep);
  return hits;
}

Chord Chord::where_label(std::string_view label) const {
  PLUSS_CALL_GUARD();
  Chord out;
  for (const auto& doc : docs_) {
    const bool multi_label = std::any_of(doc.doc_labels.begin(), doc.doc_labels.end(),
        [&](const auto& item) { return item.first == label; });
    if (doc.doc_label == label || multi_label) out.append(doc);
  }
  return out;
}

Chord Chord::where_entity(std::string_view label) const {
  PLUSS_CALL_GUARD();
  Chord out;
  for (const auto& doc : docs_) {
    if (std::any_of(doc.entities.begin(), doc.entities.end(),
        [&](const Span& entity) { return entity.label == label; })) out.append(doc);
  }
  return out;
}

vectorize::CorpusStats Chord::describe(vectorize::DocMapOptions options) const {
  PLUSS_CALL_GUARD();
  return vectorize::describe(docs_, options);
}

nodej::SparseTripletMatrix Chord::tfidf_sparse(
    nodej::LexiconMapOptions map_options,
    vectorize::DocMapOptions doc_options,
    const nodej::TfIdfMapOptions& tfidf_options) const {
  PLUSS_CALL_GUARD();
  vectorize::Mapper mapper(map_options, doc_options);
  const auto learned = mapper.learn(docs_);
  if (!learned.ok()) detail::fail("Chord::tfidf_sparse: " + learned.message);
  auto mapped = mapper.tfidf_sparse(docs_, tfidf_options);
  if (!mapped.ok()) detail::fail("Chord::tfidf_sparse: " + mapped.status().message);
  return mapped.move_value();
}

std::vector<std::vector<double>> Chord::embed(
    const embed::Embedder& model) const {
  PLUSS_CALL_GUARD();
  auto result = model.embed(docs_);
  if (!result.ok()) detail::fail("Chord::embed: " + result.status().message);
  return result.move_value();
}

} // namespace pluss::ai::nodeb
