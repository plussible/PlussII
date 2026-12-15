#include <pluss/ml.h>
#include <pluss/nlp.h>
#include <pluss/tils.h>

#include <iostream>
#include <string>
#include <vector>

namespace nlp = pluss::ai::nlp;

// Splits text into words and sentences.
nlp::Workflow tokenizer() {
  return {.stages = {nlp::stage::tokenize(), nlp::stage::sentencize()}};
}

template <class T>
std::string join(const std::vector<T>& values) { return pluss::tils::OutputEngine::join(values, " "); }

// The values of a Series as doubles.
std::vector<double> reals(const pluss::Series& x) { return x.to(pluss::ScalarType::Float64).items<double>(); }

int main() {
  const auto chord = nlp::Chord::from_texts({"risk risk risk desk", "desk"}, tokenizer());
  const auto weights = [&](const pluss::ai::classic::LexiconMapOptions& map,
                           const pluss::ai::classic::TfIdfMapOptions& tfidf) {
    std::cout << "  " << join(reals(chord.tfidf_sparse(map, {}, tfidf).values)) << "\n";
  };
  std::cout << "default\n";
  weights({}, {});
  std::cout << "not normalised\n";
  weights({}, {.l2_normalize = false});
  std::cout << "not smoothed\n";
  weights({}, {.smooth_idf = false, .l2_normalize = false});
  std::cout << "sublinear\n";
  weights({}, {.sublinear_tf = true, .l2_normalize = false});
  std::cout << "binary\n";
  weights({.binary = true}, {.l2_normalize = false});
}
