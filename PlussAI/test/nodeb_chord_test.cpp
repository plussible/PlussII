#include <pluss/nlp.h>

#include <cmath>
#include <iostream>
#include <vector>

#ifdef PLUSS_AI_HAS_CATCH2
#include <catch2/catch_test_macros.hpp>
#endif

namespace {

bool run_chord_checks(std::ostream& err) {
  using namespace pluss::ai::nodeb;

  const Workflow workflow{.lang = Language::English, .stages = {stage::tokenize(), stage::sentencize()}};
  auto chord = Chord::from_texts({"Options traders hedge risk daily.",
                                  "Risk models price options and futures.",
                                  "Botanists study flowers."}, workflow);
  if (chord.size() != 3 || chord.at(0).tokens.empty()) {
    err << "Chord should retain a processed document batch\n";
    return false;
  }

  const auto hits = chord.search("options risk");
  if (hits.size() != 2 || hits[0].index != 0 || hits[1].index != 1 ||
      !(hits[0].score > 0.0) || !(hits[1].score > 0.0)) {
    err << "Chord should rank only matching documents in corpus order on ties\n";
    return false;
  }
  if (!chord.search("unseen").empty() || !chord.search("risk", {.top = 0}).empty()) {
    err << "Chord should return no hits for absent terms or zero top\n";
    return false;
  }
  chord.append("Options options options have risk.");
  if (chord.search("options", {.top = 1}).at(0).index != 3) {
    err << "Chord should index appended documents without stale search results\n";
    return false;
  }

  auto labels = chord.docs();
  labels[0].doc_label = "finance";
  labels[1].doc_labels = {{"finance", 0.9}};
  labels[2].entities = {{0, 1, "PLANT"}};
  Chord annotated(std::move(labels));
  if (annotated.where_label("finance").size() != 2 ||
      annotated.where_entity("PLANT").size() != 1 ||
      !annotated.where_label("absent").empty()) {
    err << "Chord filters should preserve existing document annotations\n";
    return false;
  }
  if (annotated.describe().doc_count != 4 || annotated.tfidf_sparse().rows != 4) {
    err << "Chord should coordinate NodeB corpus statistics and vectorization\n";
    return false;
  }

  bool invalid_index = false;
  bool invalid_search = false;
  bool invalid_model = false;
  try { (void)chord.at(-1); } catch (const pluss::Error&) { invalid_index = true; }
  try { (void)chord.search("risk", {.b = 2.0}); } catch (const pluss::Error&) { invalid_search = true; }
  try { (void)chord.embed(embed::Embedder{}); } catch (const pluss::Error&) { invalid_model = true; }
  if (!invalid_index || !invalid_search || !invalid_model) {
    err << "Chord failures should raise pluss::Error\n";
    return false;
  }

  chord.process(workflow);
  if (chord.at(3).tokens.empty() || chord.search("options", {.top = 1}).at(0).index != 3) {
    err << "Chord should retain search and annotations after processing\n";
    return false;
  }
  // A filtered Chord searches exactly like one built from the same documents.
  {
    Chord kept = chord.where_label("");
    kept = Chord(chord.docs());
    std::vector<Doc> half;
    for (std::int64_t i = 0; i < chord.size(); i += 2) half.push_back(chord.at(i));
    Chord fresh(half);
    for (auto& d : half) d.doc_label = "k";
    Chord labelled(half);
    const auto a1 = fresh.search("options risk");
    const auto a2 = labelled.where_label("k").search("options risk");
    bool same = a1.size() == a2.size();
    for (std::size_t i = 0; same && i < a1.size(); ++i) same = a1[i].index == a2[i].index && a1[i].score == a2[i].score;
    if (!same) {
      err << "a filtered Chord should search like a fresh one\n";
      return false;
    }
  }
  // Looping over the documents of a temporary Chord must not dangle.
  std::int64_t seen = 0;
  for (const auto& doc : Chord(chord.docs()).docs()) seen += doc.text.empty() ? 0 : 1;
  if (seen != chord.size() || Chord(chord.docs()).at(0).text != chord.at(0).text) {
    err << "Chord::docs and at on a temporary should return values\n";
    return false;
  }
  chord.clear();
  if (!chord.empty() || !chord.search("options").empty()) {
    err << "Chord::clear should clear documents and the search index\n";
    return false;
  }
  return true;
}

} // namespace

#ifdef PLUSS_AI_HAS_CATCH2
TEST_CASE("nodeb chord corpus", "[nodeb][chord]") {
  if (!run_chord_checks(std::cerr)) FAIL("nodeb chord checks failed");
}
#else
int main() {
  if (!run_chord_checks(std::cerr)) return 1;
  std::cout << "nodeb chord checks passed\n";
  return 0;
}
#endif
