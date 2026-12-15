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

// The words of a text, as views into `lower`, which holds the text in lower case.
std::vector<std::string_view> terms(const std::string& lower) {
  const auto spans = ::pluss::coden::native::cpu::split_word_spans(lower);
  std::vector<std::string_view> out;
  out.reserve(spans.size());
  const std::string_view whole(lower);
  for (const auto& [start, length] : spans) out.push_back(whole.substr(start, length));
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
  dictionary_.clear();
  names_.clear();
  postings_.clear();
  doc_terms_.clear();
  lengths_.clear();
  total_terms_ = 0;
}

std::int32_t Chord::term_id_(std::string_view word) {
  const auto found = dictionary_.find(word);
  if (found != dictionary_.end()) return found->second;
  const auto id = static_cast<std::int32_t>(names_.size());
  dictionary_.emplace(std::string(word), id);
  names_.emplace_back(word);
  postings_.emplace_back();
  return id;
}

void Chord::index_document_(std::int64_t index) {
  if (index >= std::numeric_limits<std::int32_t>::max()) detail::fail("Chord: too many documents for the search index.");
  const std::string lower = ::pluss::coden::native::cpu::lower_ascii(docs_[static_cast<std::size_t>(index)].text);
  const auto tokens = terms(lower);
  std::vector<std::int32_t> ids;
  ids.reserve(tokens.size());
  for (const auto token : tokens) ids.push_back(term_id_(token));
  std::sort(ids.begin(), ids.end());
  std::vector<Entry> entries;
  for (std::size_t i = 0; i < ids.size();) {
    std::size_t j = i;
    while (j < ids.size() && ids[j] == ids[i]) ++j;
    entries.push_back({ids[i], static_cast<std::int32_t>(j - i)});
    postings_[static_cast<std::size_t>(ids[i])].push_back({static_cast<std::int32_t>(index), static_cast<std::int32_t>(j - i)});
    i = j;
  }
  doc_terms_.push_back(std::move(entries));
  lengths_.push_back(static_cast<std::int64_t>(tokens.size()));
  total_terms_ += static_cast<std::int64_t>(tokens.size());
}

void Chord::rebuild_index_() {
  dictionary_.clear();
  names_.clear();
  postings_.clear();
  doc_terms_.clear();
  doc_terms_.reserve(docs_.size());
  lengths_.clear();
  lengths_.reserve(docs_.size());
  total_terms_ = 0;
  for (std::int64_t i = 0; i < size(); ++i) index_document_(i);
}

// The chosen documents (positions in increasing order) as a Chord of their own, built from the word counts already
// held, so no text is read again.
Chord Chord::subset_(const std::vector<std::int64_t>& positions) const {
  Chord out;
  out.docs_.reserve(positions.size());
  out.doc_terms_.reserve(positions.size());
  out.lengths_.reserve(positions.size());
  std::vector<std::int32_t> renumbered(names_.size(), -1);
  for (const auto position : positions) {
    const auto p = static_cast<std::size_t>(position);
    const auto at = static_cast<std::int32_t>(out.docs_.size());
    out.docs_.push_back(docs_[p]);
    std::vector<Entry> entries;
    entries.reserve(doc_terms_[p].size());
    for (const Entry& entry : doc_terms_[p]) {
      auto& id = renumbered[static_cast<std::size_t>(entry.term)];
      if (id < 0) id = out.term_id_(names_[static_cast<std::size_t>(entry.term)]);
      entries.push_back({id, entry.frequency});
      out.postings_[static_cast<std::size_t>(id)].push_back({at, entry.frequency});
    }
    out.doc_terms_.push_back(std::move(entries));
    out.lengths_.push_back(lengths_[p]);
    out.total_terms_ += lengths_[p];
  }
  return out;
}

std::vector<Chord::Hit> Chord::search(std::string_view query,
                                      SearchOptions options) const {
  PLUSS_CALL_GUARD();
  validate_search_options(options);
  if (options.top == 0 || docs_.empty()) return {};

  const std::string lower = ::pluss::coden::native::cpu::lower_ascii(query);
  const auto words = terms(lower);
  std::vector<const std::vector<Posting>*> lists;  // one per distinct query word that is indexed, in query order
  std::vector<std::int32_t> seen;
  std::size_t work = 0;
  for (const auto word : words) {
    const auto found = dictionary_.find(word);
    if (found == dictionary_.end()) continue;
    if (std::find(seen.begin(), seen.end(), found->second) != seen.end()) continue;
    seen.push_back(found->second);
    lists.push_back(&postings_[static_cast<std::size_t>(found->second)]);
    work += lists.back()->size();
  }

  const double n = static_cast<double>(size());
  const double average_length = static_cast<double>(total_terms_) / n;
  // The contribution of every (document, word) pair, in query-word order.
  const auto contribution = [&](const Posting& item, double idf) {
    const double length = static_cast<double>(lengths_[static_cast<std::size_t>(item.document)]);
    const double normalized_length = average_length > 0.0 ? length / average_length : 0.0;
    const double tf = static_cast<double>(item.frequency);
    return idf * tf * (options.k1 + 1.0) / (tf + options.k1 * (1.0 - options.b + options.b * normalized_length));
  };
  const auto idf_of = [&](const std::vector<Posting>& list) {
    const double df = static_cast<double>(list.size());
    return std::log1p((n - df + 0.5) / (df + 0.5));
  };

  std::vector<Hit> hits;
  if (work * 4 >= docs_.size()) {
    // Many documents are touched: one slot each.
    std::vector<double> scores(docs_.size(), 0.0);
    std::vector<char> touched(docs_.size(), 0);
    for (const auto* list : lists) {
      const double idf = idf_of(*list);
      for (const Posting& item : *list) {
        scores[static_cast<std::size_t>(item.document)] += contribution(item, idf);
        touched[static_cast<std::size_t>(item.document)] = 1;
      }
    }
    for (std::size_t i = 0; i < scores.size(); ++i) {
      if (touched[i] && scores[i] > options.min_score) hits.push_back(Hit{static_cast<std::int64_t>(i), scores[i]});
    }
  } else {
    // Few are: gather the pairs and add up those of each document, so the cost follows what matched.
    std::vector<std::pair<std::int32_t, double>> pairs;
    pairs.reserve(work);
    for (const auto* list : lists) {
      const double idf = idf_of(*list);
      for (const Posting& item : *list) pairs.emplace_back(item.document, contribution(item, idf));
    }
    std::stable_sort(pairs.begin(), pairs.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (std::size_t i = 0; i < pairs.size();) {
      double score = 0.0;
      std::size_t j = i;
      for (; j < pairs.size() && pairs[j].first == pairs[i].first; ++j) score += pairs[j].second;
      if (score > options.min_score) hits.push_back(Hit{pairs[i].first, score});
      i = j;
    }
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
  std::vector<std::int64_t> chosen;
  for (std::int64_t i = 0; i < size(); ++i) {
    const auto& doc = docs_[static_cast<std::size_t>(i)];
    const bool multi_label = std::any_of(doc.doc_labels.begin(), doc.doc_labels.end(),
        [&](const auto& item) { return item.first == label; });
    if (doc.doc_label == label || multi_label) chosen.push_back(i);
  }
  return subset_(chosen);
}

Chord Chord::where_entity(std::string_view label) const {
  PLUSS_CALL_GUARD();
  std::vector<std::int64_t> chosen;
  for (std::int64_t i = 0; i < size(); ++i) {
    const auto& doc = docs_[static_cast<std::size_t>(i)];
    if (std::any_of(doc.entities.begin(), doc.entities.end(),
        [&](const Span& entity) { return entity.label == label; })) chosen.push_back(i);
  }
  return subset_(chosen);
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
